# Test suite — HP-41CX 3.0.0

[Deutsch](README.md) · [Project documentation](../README.md)

v3.0.0 verified on 2026-12-09: Release build with GCC 16.2.1 and Qt 6.11.2;
all 16 CTest groups pass, including D-Bus and installation checks.
Doxygen documentation was generated without errors.

## Running the tests

Requirements: Linux, GCC with C++20, Qt 6.11 or newer including Qt Test,
CMake 3.21 or newer, Python 3, `dbus-run-session`, `gdbus`,
`desktop-file-validate` and `ldd`. No third-party Python packages are needed.

```sh
cmake -S . -B build-tests -DCMAKE_BUILD_TYPE=Debug
cmake --build build-tests --parallel
ctest --test-dir build-tests --output-on-failure
```

Also test a separate Release build with `-DCMAKE_BUILD_TYPE=Release` to check
behavior with assertions disabled. `-DBUILD_TESTING=OFF` excludes test targets
and their dependencies.

GUI tests use `QT_QPA_PLATFORM=offscreen`. Application tests create a private
D-Bus; local Unix sockets must be allowed. A failed D-Bus startup fails the
test instead of silently skipping it. Temporary home directories isolate
personal settings, calculator state and firmware overrides. Installation
checks use `DESTDIR` and never install into the real user or system prefix.

## Scope and expected values

| Suite | Behavior under test |
| --- | --- |
| `register_suite` | All field bounds, digits, masks, copying, streams, shifts, logic and exchange; base-10/16 addition and subtraction with both input carries. |
| `isa_suite` | All 1,024 opcode encodings; 32 arithmetic instructions × eight fields × two bases × four pointer configurations with eight operands each; branches, four-level stack, transfers, status, bus, ROM banks and disassembly. |
| `timer_suite` | BCD reference model, A/B commands, start/stop, alarms, overflow, interval timer, calibration access, state validation and thread lifetime. |
| `io_suite` | RAW import/export, preservation of programs and data, unchanged memory after rejected imports, printer protocol, characters, graphics and alignment. |
| `program_suite` | Text listings, line numbers, comments, numbers, alpha strings, branches, register arguments, XROM and export/import round trips. |
| `display_suite` | All 17 read/write addresses against a ring-buffer model, characters, punctuation, annunciators, on/off and invalid state. |
| `module_suite` | MOD1/MOD2, packed/unpacked ROMs, HEX, malformed metadata, placement, bank groups, configuration, startup and dialog validation using synthetic modules. |
| `state_suite` | Complete restoration, zeroing omitted RAM values, malformed/address-invalid firmware, file failures, rollback and running-CPU access guards. |
| `core_regressions` | Earlier failures in ROM pages, register width, status queries, pointers and timer restoration. |
| `gui_regressions` | Keyboard mappings, repeat handling, mouse release/dragging, overlays, context menu, display transfer and ten numerical calculator workflows. |
| `opcode_table`, `integration_cli` | Successful, complete output of all four opcode tables. |
| `integration_config_install` | Default/custom XDG config asset installation, repeated installation and preservation of personal files; CMake commands are stubbed for this isolated script test. |
| `integration_install` | Staged installation, execution, library resolution, menu entry and icon. |
| `integration_startup`, `app_lifecycle` | Bundled firmware fallback, single instance, missing D-Bus, invalid startup files and regular exit with saved state. |

Arithmetic expectations use whole-field integer calculations; production
arithmetic operates digit by digit. Display expectations use rotated arrays.
Random operands have fixed seeds. Time-dependent tests wait for a condition
with a timeout rather than requiring an exact scheduler instant.

Select individual groups or a data row:

```sh
ctest --test-dir build-tests -L unit --output-on-failure
ctest --test-dir build-tests -L dbus --output-on-failure
./build-tests/bin/isa_tests arithmetic:op09-field3-base10-pointer0
```

## Measured coverage

Install `gcovr` and use matching GCC/`gcov` versions:

```sh
cmake -S . -B build-coverage -DCMAKE_BUILD_TYPE=Debug -DHP41_ENABLE_COVERAGE=ON
cmake --build build-coverage --target coverage --parallel
```

The target first runs every test, then writes `coverage/index.html`,
`coverage/summary.json` and `coverage/summary.txt` in the build directory.
It measures production sources, excluding tests and generated Qt resources.
Less than 90% line coverage fails the target. For a fresh measurement, use a
new build directory: gcov otherwise merges counters from earlier executions.

Development baseline measured on 2026-12-08 with GCC 16.2.1 / Qt 6.11.2:
thirteen successful groups, more than 2,800 checks, 96.6% line coverage and
58.3% branch coverage. Remeasure after changes; these figures are not a proof
that every hardware function or exception path is correct.

## Limits

Executing every opcode encoding is not exhaustive semantic verification of
all machine states. WROM, CLRDATA, parts of peripheral support and the Halfnut
display still have unimplemented behavior; tests establish only the current
stub behavior there. Page-scoped switching and module bank groups do not demonstrate
every physical HP-ROM banking rule.

Long-term clock precision, physical timer hardware, every ROM program and
expansion module, all thread schedules, all display systems and a particular
desktop environment's menu ordering or launcher trust are not fully verified.
Coverage percentages do not replace those checks.
