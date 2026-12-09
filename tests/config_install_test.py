"""Check config asset installation in an isolated HOME, without rebuilding."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile

source = Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory(prefix="hp41-config-install-") as temporary:
	root = Path(temporary)
	bin_dir = root / "bin"
	bin_dir.mkdir()
	# Only the CMake build/install commands are replaced; execute the real copier.
	cmake = bin_dir / "cmake"
	cmake.write_text("#!/bin/sh\nexit 0\n")
	cmake.chmod(0o755)
	for custom_xdg in (False, True):
		home = root / ("custom-home" if custom_xdg else "default-home")
		home.mkdir()
		env = dict(os.environ, HOME=str(home), PATH=str(bin_dir) + os.pathsep + os.environ["PATH"])
		env.pop("XDG_CONFIG_HOME", None)
		config = home / ".config"
		if custom_xdg:
			config = root / "config with spaces"
			env["XDG_CONFIG_HOME"] = str(config)
		destination = config / "NadiSoft" / "qtnewt"
		modules = destination / "modules"
		modules.mkdir(parents=True)
		personal = modules / "GAMES.MOD"
		personal.write_bytes(b"personal module")
		for _ in range(2):
			subprocess.run([str(source / "install.sh")], env=env, cwd=root, check=True)
			assert personal.read_bytes() == b"personal module", "Existing module overwritten"
			for origin, collection in (("moduls", "modules"), ("roms", "roms"), ("overlays", "overlays")):
				files = [file for file in (source / origin).iterdir() if file.is_file()]
				assert files, f"Missing source collection: {origin}"
				for file in files:
					target = destination / collection / file.name
					if target != personal:
						assert target.read_bytes() == file.read_bytes(), str(target)
print("Config installation passed: default/custom XDG path, repeat install, personal file preservation")
