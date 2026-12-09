# Release notes / Versionsänderungen

## 2.1.1 — 2026-12-09

### English

- Added `install.sh` to configure and build Release and install into `~/.local`;
  additional arguments are passed to CMake configuration.
- Documented core, register, device, machine and file-format interfaces in
  Doxygen style, including ownership, thread access, errors and emulation limits.
- Enabled extraction of existing NUT opcode descriptions and corrected their
  parameter syntax.
- Added the optional CMake `docs` target with an architecture overview, HTML/XML
  output in the build directory and failure on documentation errors.
- Updated version information to 2.1.1; the NewT ABI remains at version 3.

### Deutsch

- `install.sh` zum Konfigurieren und Bauen von Release sowie zur Installation
  nach `~/.local` ergänzt; zusätzliche Argumente gehen an die CMake-Konfiguration.
- Schnittstellen von Kern, Registern, Geräten, Maschine und Dateiformaten im
  Doxygen-Stil dokumentiert, einschließlich Besitzverhältnissen, Thread-Zugriffen,
  Fehlerfällen und Grenzen der Emulation.
- Vorhandene NUT-Opcode-Beschreibungen für Doxygen aktiviert und deren
  Parametersyntax korrigiert.
- Optionales CMake-Ziel `docs` mit Architekturübersicht, HTML-/XML-Ausgabe im
  Build-Verzeichnis und Abbruch bei Dokumentationsfehlern ergänzt.
- Versionsangaben auf 2.1.1 aktualisiert; die NewT-ABI bleibt bei Version 3.

## 2.1.0 — 2026-12-08

### English

- Added a four-port module manager (F2/context menu) for personal MOD1/MOD2,
  ROM/41R and HEX files, with validation, persistent assignments and restart loading.
- Added page-scoped bank switching and isolated module bank groups. NewT now uses
  ABI 3 (`libNewT.so.3`); rebuild linked clients.
- Added synthetic module parser, placement, bank, configuration and GUI tests.
- Fixed ON wake-up after power-off, including previously saved off states.
- Added English/German module guides and the HP-41CX literature catalogue link.
- Fixed CLOCK and SHIFT–ON by correcting timer register selection, alarm flags
  and timer-driven CPU wake-up; host time now initializes the system clock.
- Added Print, Load, Export and About to the context menu. The emulated HP 82143A
  printer supports text/graphics output, MAN/NORM/TRACE, PRINT, paper advance
  and PNG export, with bundled printer firmware and character generator.
- Added program import/export for RAW and UTF-8 `.hptxt` listings, preserving
  existing programs and data. Step numbers are optional; comment lines,
  inline comments and aligned comment columns are ignored. Legacy `LBL'Fac`
  labels are supported. Invalid imports leave memory unchanged.
- Added German HP-41CX manuals and quick reference, plus printer, program-format
  and GUI regression tests. All fifteen test groups pass with GCC 16.2.1,
  Qt 6.11.2 and a Release build; the annotated factorial example computes 5! = 120.

### Deutsch

- Modulverwaltung für vier Steckplätze (F2/Kontextmenü) und eigene MOD1-/MOD2-,
  ROM-/41R- und HEX-Dateien mit Prüfung, gespeicherter Zuordnung und Neustartladen ergänzt.
- Seitenweise Bankumschaltung und getrennte Modul-Bankgruppen ergänzt. NewT verwendet
  jetzt ABI 3 (`libNewT.so.3`); verknüpfte Anwendungen neu kompilieren.
- Synthetische Tests für Modulformate, Platzierung, Bänke, Konfiguration und Dialog ergänzt.
- Aufwecken mit ON nach dem Ausschalten einschließlich gespeicherter Aus-Zustände korrigiert.
- Deutsche/englische Modulanleitungen und Link zum HP-41CX-Literaturkatalog ergänzt.
- CLOCK und SHIFT–ON durch korrigierte Timerregisterauswahl, Alarmflags und
  Aufwecken des Prozessors durch den Timer repariert; die Rechnerzeit wird
  jetzt in die Systemuhr übernommen.
- Print, Load, Export und About im Kontextmenü ergänzt. Der emulierte HP 82143A
  unterstützt Text/Grafik, MAN/NORM/TRACE, PRINT, Papiervorschub und PNG-Export;
  Drucker-Firmware und Zeichensatz sind eingebunden.
- Programmimport/-export für RAW und UTF-8-Listings `.hptxt` ergänzt, mit Erhalt
  vorhandener Programme und Daten. Schrittnummern sind optional; Kommentarzeilen,
  Endkommentare und ausgerichtete Kommentarspalten werden ignoriert. Auch
  `LBL'Fac` wird unterstützt. Fehlerhafte Importe verändern den Speicher nicht.
- Deutsche HP-41CX-Handbücher und Kurzanleitung sowie Drucker-, Programmformat-
  und GUI-Regressionstests ergänzt. Alle fünfzehn Testgruppen bestehen mit
  GCC 16.2.1, Qt 6.11.2 und einem Release-Build; das kommentierte Beispielprogramm
  berechnet 5! = 120.

## 2.0.0 — 2026-12-08

### English

- Migrated to C++20, Qt 6.11 and CMake; removed obsolete qmake projects.
- Updated application and NewT core version strings to 2.0.0. NewT uses ABI 2
  (`libNewT.so.2`); clients must be rebuilt.
- Added installation rules, a relocatable library search path, an application-menu
  launcher and its icon. Desktop shortcuts can be copied from the installed launcher.
- Embedded the four firmware files; personal ROM overrides remain supported.
- Fixed ROM page numbering, selected-pointer fields, peripheral status mapping,
  register-width enforcement and state serialization.
- Fixed timer accuracy configuration, time restoration, synchronization and shutdown.
- Fixed queued display snapshots, unsupported character bounds, mouse release,
  keyboard repeat handling and worker cleanup.
- Made state saves atomic and failed state loads reversible; reject malformed
  CPU, display, timer, Halfnut and RAM records without terminating the process.
- Added twelve test groups with more than 2,800 checks, real calculator workflows,
  isolated D-Bus tests and staged installation checks. The measured development
  baseline was 96.7% line / 57.5% branch coverage; coverage enforces 90% lines.
- Added English/German project and test documentation; preserved historical notices.

Qt 5 and qmake are no longer supported. Emulator stubs, simplified bank switching
and verification limits are described in the README and test guide.

### Deutsch

- Auf C++20, Qt 6.11 und CMake umgestellt; veraltete qmake-Projekte entfernt.
- Anwendung und NewT-Kern auf Version 2.0.0 gesetzt. NewT verwendet ABI 2
  (`libNewT.so.2`); verknüpfte Anwendungen müssen neu kompiliert werden.
- Installationsregeln, relativen Bibliothekssuchpfad, Menüeintrag und Symbol ergänzt.
  Desktop-Starter können aus dem installierten Menüeintrag kopiert werden.
- Vier Firmwaredateien eingebunden; persönliche ROM-Dateien bleiben möglich.
- ROM-Seitennummern, Zeigerfelder, Peripherie-Statuszuordnung, Registerbreite und
  Zustandsspeicherung korrigiert.
- Timer-Kalibrierung, Zeitwiederherstellung, Synchronisierung und Beenden korrigiert.
- Anzeigenpuffer bei Threadwechseln, Zeichengrenzen, Mausfreigabe,
  Tastaturwiederholungen und Thread-Freigabe korrigiert.
- Zustandsspeicherung atomar und fehlgeschlagene Ladevorgänge rücknehmbar gemacht;
  ungültige Prozessor-, Anzeigen-, Timer-, Halfnut- und RAM-Daten werden abgewiesen.
- Zwölf Testgruppen mit über 2.800 Prüfungen, realen Rechenabläufen, isolierten
  D-Bus-Tests und temporären Installationen ergänzt. Gemessener Entwicklungsstand:
  96,7 % Zeilen- / 57,5 % Zweigabdeckung; Mindestzeilenabdeckung ist 90 %.
- Englische und deutsche Projekt- und Testdokumentation ergänzt; historische
  Hinweise erhalten.

Qt 5 und qmake werden nicht mehr unterstützt. Nicht implementierte Funktionen,
vereinfachtes Bankumschalten und Prüfgrenzen stehen in README und Testbeschreibung.

## Earlier versions / Frühere Versionen

See / siehe [historical README / historische README](doc/README.legacy.md).
