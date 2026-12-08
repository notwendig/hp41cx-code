"""Integrationstests ohne externe Python-Pakete und ohne persoenliche Zustandsdateien."""
import argparse
import json
import os
from pathlib import Path
import re
import subprocess
import tempfile
import time
import unittest

parser = argparse.ArgumentParser()
parser.add_argument("mode", choices=("cli", "install", "startup"))
parser.add_argument("--build", type=Path, required=True)
parser.add_argument("--source", type=Path, required=True)
args = parser.parse_args()
BUILD = args.build.resolve()


def run(command, **kwargs):
    return subprocess.run(command, capture_output=True, text=True, timeout=15, **kwargs)


def cache_value(name):
    paths = json.loads((BUILD / "tests/install_paths.json").read_text())
    return paths[name]



class IntegrationTests(unittest.TestCase):
    def setUp(self):
        self.directory = tempfile.TemporaryDirectory(prefix="hp41-tests-")
        self.addCleanup(self.directory.cleanup)
        self.home = Path(self.directory.name)
        self.env = dict(os.environ, HOME=str(self.home), XDG_CONFIG_HOME=str(self.home),
                        XDG_DATA_HOME=str(self.home / "data"), QT_QPA_PLATFORM="offscreen")
        self.app = BUILD / "bin/qtnewt"

    @unittest.skipUnless(args.mode == "cli", "andere Testgruppe")
    def test_instruction_table(self):
        result = run([BUILD / "bin/mkopcmap"], env=self.env)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(re.findall(r"Set\s+([0-3])\s*h", result.stdout), ["0", "1", "2", "3"])
        rows = [line for line in result.stdout.splitlines() if re.match(r"^\s*[0-9a-f] ;", line)]
        self.assertEqual(len(rows), 64)
        self.assertTrue(all(line.count(";") == 16 for line in rows))
        for mnemonic in ("NOP", "LDI", "RTN", "POWOFF", "GONC", "C=DATA"):
            self.assertIn(mnemonic, re.sub(r"\s+", "", result.stdout))

    @unittest.skipUnless(args.mode == "install", "andere Testgruppe")
    def test_staged_installation(self):
        # DESTDIR preserves configured paths in the desktop file, while all writes stay temporary.
        stage = self.home / "stage"
        env = dict(self.env, DESTDIR=str(stage))
        result = run(["cmake", "--install", BUILD], env=env)
        self.assertEqual(result.returncode, 0, result.stderr)
        prefix = Path(cache_value("CMAKE_INSTALL_PREFIX"))
        installed = stage / prefix.relative_to("/")
        binary = installed / cache_value("CMAKE_INSTALL_BINDIR")
        library = installed / cache_value("CMAKE_INSTALL_LIBDIR")
        share = installed / cache_value("CMAKE_INSTALL_DATADIR")
        self.assertTrue((binary / "qtnewt").is_file())
        self.assertTrue(os.access(binary / "qtnewt", os.X_OK))
        self.assertTrue((library / "libNewT.so.2").exists())
        output = run([binary / "mkopcmap"], env=self.env)
        self.assertEqual(output.returncode, 0, output.stderr)
        dependencies = run(["ldd", binary / "qtnewt"], env=self.env)
        self.assertNotIn("not found", dependencies.stdout)
        self.assertIn(str(library), dependencies.stdout.replace("bin/../", ""))
        desktop = share / "applications/qtnewt.desktop"
        self.assertTrue(desktop.is_file())
        contents = desktop.read_text()
        self.assertIn(f'Exec="{prefix / cache_value("CMAKE_INSTALL_BINDIR") / "qtnewt"}"', contents)
        self.assertIn("Terminal=false", contents)
        self.assertTrue((share / "pixmaps/hp41cx.png").is_file())
        validate = run(["desktop-file-validate", desktop])
        self.assertEqual(validate.returncode, 0, validate.stderr)

    @unittest.skipUnless(args.mode == "startup", "andere Testgruppe")
    def test_missing_dbus(self):
        env = dict(self.env, DBUS_SESSION_BUS_ADDRESS=f"unix:path={self.home}/missing-bus")
        result = run([self.app], env=env)
        self.assertEqual(result.returncode, 1, result.stderr)
        self.assertIn("Cannot connect to the D-Bus session bus", result.stderr)

    @unittest.skipUnless(args.mode == "startup", "andere Testgruppe")
    def test_bad_firmware_and_state(self):
        for filename, data in ((".qtnewt_rom", "invalid ROM\n"), (".qtnewt_rom", ""),
                               (".qtnewt_ram", "BROKEN\n"), (".qtnewt_ram", "")):
            with self.subTest(filename=filename, data=data):
                path = self.home / filename
                path.write_text(data)
                try:
                    result = run([self.app], env=self.env)
                    self.assertEqual(result.returncode, 1, result.stderr)
                    self.assertIn("Start fehlgeschlagen", result.stderr)
                    self.assertEqual(path.read_text(), data)
                finally:
                    path.unlink()

    @unittest.skipUnless(args.mode == "startup", "andere Testgruppe")
    def test_firmware_fallback_and_single_instance(self):
        with tempfile.TemporaryFile(mode="w+") as stdout, tempfile.TemporaryFile(mode="w+") as stderr:
            first = subprocess.Popen([self.app], env=self.env, stdout=stdout, stderr=stderr)
            try:
                deadline = time.monotonic() + 8
                while True:
                    self.assertIsNone(first.poll(), "Erste Instanz wurde unerwartet beendet")
                    probe = run(["gdbus", "introspect", "--session", "--dest", "NadiSoft.QtDBus.QtNewT",
                                 "--object-path", "/"], env=self.env)
                    if probe.returncode == 0:
                        break
                    self.assertLess(time.monotonic(), deadline, probe.stderr)
                    time.sleep(0.05)
                second = run([self.app], env=self.env)
                self.assertEqual(second.returncode, 0, second.stderr)
                self.assertIn("qtnewt", second.stdout)
                self.assertIsNone(first.poll())
                self.assertFalse((self.home / ".qtnewt_rom").exists())
            finally:
                if first.poll() is None:
                    first.terminate()
                first.wait(timeout=5)


if __name__ == "__main__":
    # Select only the requested group: excluded groups should not inflate skipped counts.
    names = {"cli": ["test_instruction_table"], "install": ["test_staged_installation"],
             "startup": ["test_missing_dbus", "test_bad_firmware_and_state",
                         "test_firmware_fallback_and_single_instance"]}[args.mode]
    result = unittest.TextTestRunner(verbosity=2).run(unittest.TestSuite(IntegrationTests(name) for name in names))
    raise SystemExit(not result.wasSuccessful())
