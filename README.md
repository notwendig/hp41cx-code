# HP-41CX / QtNewT 3.0.0

[Deutsch](README.de.md) · [Test guide](tests/README.en.md) · [Release notes](CHANGELOG.md)

A Linux HP-41CX calculator emulator with a C++ NUT processor core, Phineas
timer, Qt interface, bundled firmware, and an opcode-table utility.

Manuals and further HP-41CX literature: [HP Calculator Literature](https://literature.hpcalc.org/#model:41CX).

## Requirements

- Linux, a C++20 compiler and CMake 3.21 or newer.
- Qt 6.11 or newer within Qt 6: Core, Gui, Widgets and DBus development components.
- Tests: Qt Test, Python 3, `dbus-run-session`, `gdbus`, `desktop-file-validate` and `ldd`.
- Coverage: GCC, matching `gcov`, and `gcovr`. Python tests need no extra packages.

Checked with GCC 16.2.1 and Qt 6.11.2. Qt 5 and qmake are no longer supported.
The timer uses Linux `timerfd` and POSIX interfaces.

## Build and run

```sh
git clone ssh://timetube@git.code.sf.net/p/hp41cx/code hp41cx-code
cd hp41cx-code
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release --parallel
ctest --test-dir build-release --output-on-failure
./build-release/bin/qtnewt
```

For development, use a separate directory and `-DCMAKE_BUILD_TYPE=Debug`.
Qt Creator opens the root `CMakeLists.txt`. Select a particular Qt installation
with `-DCMAKE_PREFIX_PATH=/path/to/Qt/6.11/gcc_64`. `-DBUILD_TESTING=OFF` builds
without test dependencies. Programs are written to `build-release/bin/`,
the library to `build-release/lib/`. The build does not write personal files.

The GUI needs a graphical session and a session D-Bus. If necessary, run
`dbus-run-session -- ./build-release/bin/qtnewt`. A second invocation activates
the existing instance. `mkopcmap` prints the four NUT instruction tables.

## API documentation

With Doxygen installed, the optional CMake target generates the documented
interfaces, architecture, file formats and threading notes:

```sh
cmake --build build-release --target docs
```

Open `build-release/docs/html/index.html`; XML is written to
`build-release/docs/xml/`. Documentation errors fail the target.

## Install in the user account

The script configures and builds Release, then installs into `~/.local`:

```sh
./install.sh
```

The script also installs the module collection, ROM files and 43 overlays into
`${XDG_CONFIG_HOME:-$HOME/.config}/NadiSoft/qtnewt/`, in `modules/`, `roms/`
and `overlays/`. Existing files are preserved. The module picker starts in
`modules/`; modules still need to be assigned to ports. System firmware remains
embedded; copied ROM files do not automatically replace it.

Click the overlay holder to select an overlay, including your own PNGs from
`overlays/`. The directory is rescanned each time and the selection is saved.
Overlays matching loaded modules or global program labels in RAM are shown in bold; pending module changes apply after restart.
Native 437×800 PNGs and i41CX Genuine 320×460/640×920 PNGs are supported;
the latter are adapted to the keyboard geometry with transparent key openings.
Overlays do not assign keys: use `ASN` in USER mode or the module's assignment
routine. Source URLs and checksums are recorded in `overlays/SOURCES.json`.

Additional arguments are passed to CMake configuration, for example
`./install.sh -DCMAKE_PREFIX_PATH=/path/to/Qt/6.11/gcc_64`.

Alternatively, run the steps individually:

```sh
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX="$HOME/.local" -DCMAKE_INSTALL_LIBDIR=lib
cmake --build build-release --parallel
cmake --install build-release
~/.local/bin/qtnewt
```

Installation includes `bin/qtnewt`, `bin/mkopcmap`, `lib/libNewT.so.3.0.0`
and ABI-3 symbolic links. Programs find the library through a relative runtime
search path; `LD_LIBRARY_PATH` is unnecessary. Version 2.1 changes the NewT ABI;
rebuild clients previously linked against `libNewT.so.1` or `libNewT.so.2`.

The **HP-41CX** menu entry and icon are installed under
`share/applications/qtnewt.desktop` and `share/pixmaps/hp41cx.png`.
Add `~/.local/bin` to `PATH` to use the short command `qtnewt`.
For an optional desktop shortcut, after installation:

```sh
install -m 755 "$HOME/.local/share/applications/qtnewt.desktop" \
  "$(xdg-user-dir DESKTOP)/qtnewt.desktop"
```

The desktop environment may require **Allow Launching** or an equivalent action.
The configured desktop directory can be a custom location. Configure CMake with
the intended prefix: the menu entry contains absolute executable and icon paths.

## Controls

Click the calculator keys. Drag an empty window area to move the calculator;
clicking the overlay holder opens the overlay picker. The context menu offers
**Set Clock from host**. Escape or the small **×** at the top right saves state and exits.
The adjacent **−** button minimizes the window.

The context menu also includes:

- **Print…** opens the emulated HP 82143A printer. Use `PRX`, `PRA` or `PRP`
  on the calculator. The printer window provides MAN/NORM/TRACE, PRINT,
  paper advance, clear paper and PNG export.
- **Load…** imports HP-41 `.raw` programs or UTF-8 `.hptxt` listings, preserving
  existing programs and data. Run an imported global label with `XEQ`.
  Stop running programs before importing.
- **Export…** saves all programs in main memory as `.hptxt` or `.raw`.
- **About HP-41CX…** displays the version, authors and license.

Text listings accept optional line numbers, blank lines, and comments starting
with `;`, `//`, `#` or `REM`. Inline comments use `;`, `//`, or a whitespace-
separated `#`. Quoted text preserves these characters. Syntax errors include
the source line number. Comments aligned in a second column, separated by at
least two spaces, and their indented continuation lines are also ignored.
Legacy labels such as `LBL'Fac` are read as `LBL "FAC"`. For example:

```text
001 LBL "SUM" ; program name
002 2
003 ENTER
004 3 // second operand
005 +
006 END
```

More importable examples: [factorial](listings/factorial.hptxt) and
[BLACKJAC](listings/blackjac.hptxt). BLACKJAC needs at least `SIZE 027`;
initialization and the `SH`, `DL`, `HT` and `S` entry points are explained in the listing.

Use quoted alpha strings, `APPEND "text"`, `\xHH` character escapes,
`\"` for quotes and `\\` for backslashes. Module functions without a known
name use `XROM mm,ff`. Synthetic instruction bytes can be retained as
`RAW HH HH …`.

| Host key | Calculator action |
| --- | --- |
| `0`–`9`, `+`, `-`, `*`, `/` | Numbers and arithmetic |
| Return / keypad Enter | ENTER |
| Period / comma | Decimal separator |
| Backspace / Delete | Back arrow |
| Shift | Calculator shift |
| Ctrl+O | ON |
| Ctrl+A / Ctrl+P / Ctrl+U | ALPHA / PRGM / USER |

Letter keys map to physical calculator keys. Examples: `B` reciprocal, `C` square
root, `D` logarithm, `F` swap X/Y, `H`/`I`/`J` sin/cos/tan, `N` ENTER,
`O` CHS, `P` EEX, `Q` minus and `U` plus. These are physical key mappings,
not direct commands in ALPHA mode. Example: `2`, Return, `3`, `+` calculates 5.

## Expansion modules

Open **Module verwalten…** from the context menu or press **F2**. Assign your
own MOD1/MOD2, ROM/41R or HEX files to the four ports, save and restart the
application. Larger modules use subsequent empty ports. Files remain at their
original locations. See the [module guide](doc/modules.en.md) for formats,
placement rules and hardware limitations.

## Firmware, state and recovery

The four files in `roms/` are embedded as Qt resources. A personal
`~/.qtnewt_rom` takes precedence; otherwise no external ROM is required.
Build and installation never assemble or overwrite a personal ROM file.
See [ROM format and concatenation order](roms/README.TXT).

Normal exit atomically saves CPU, display, timer and RAM to `~/.qtnewt_ram`.
Invalid files produce an error; a failed explicit state load restores the
previous calculator state. `QSettings` stores window position and overlay.
Renaming the executable changes the default ROM/state basename.

If startup fails because of a personal ROM or state file, close all instances,
back up and rename the reported file, then restart. For a memory reset, back
up and rename `~/.qtnewt_ram`. Programs and calculations from that state will
not appear in the fresh calculator; keep the backup to preserve them.

## Tests and coverage

```sh
ctest --test-dir build-release --output-on-failure
ctest --test-dir build-release -L unit --output-on-failure
cmake -S . -B build-coverage -DCMAKE_BUILD_TYPE=Debug -DHP41_ENABLE_COVERAGE=ON
cmake --build build-coverage --target coverage --parallel
```

Fifteen test groups cover registers, instructions, memory, timer, display,
state files, modules, input, arithmetic, startup, D-Bus and staged installation.
GUI tests use `offscreen`; tests use temporary homes and private D-Bus sessions.
Coverage reports are under `build-coverage/coverage/`; the target fails below
90% line coverage. The development baseline measured 96.6% line and 58.3% branch
coverage. See [test details and limits](tests/README.en.md).

Sanitizers: configure another debug build with `-DHP41_ENABLE_SANITIZERS=ON`.
Install the compiler's AddressSanitizer/UndefinedBehaviorSanitizer runtimes first.
Valgrind can also run the test binaries.

## Structure and limitations

`NewT/` contains the processor, registers, disassembler and timer. `Qtnewt/`
contains the threaded calculator and GUI; `resources/` contains images,
overlays and firmware; `tests/` contains the regression suite.

WROM, CLRDATA, parts of peripheral support and the Halfnut display still have
unimplemented behavior. Bank switching is page-scoped and supports module bank groups. Tests do not establish
all physical ROM-bank rules, long-term timer accuracy, expansion ROM behavior,
every thread schedule or operation on every desktop environment. Coverage is
not a proof of complete calculator correctness.

## History and notices

[Version 2.0.0 release notes](CHANGELOG.md) describe the modernization.
Original author and licensing notices remain in source headers and the
[historical README](doc/README.legacy.md); this release does not replace them.
Older PDFs in `doc/`, including `Bauanleitung.pdf`, describe the Qt 5/qmake era.
