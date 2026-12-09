# HP-41CX / QtNewT 3.0.0

[English](README.md) · [Testsuite](tests/README.md) · [Versionsänderungen](CHANGELOG.md)

Ein HP-41CX-Taschenrechner-Emulator für Linux mit C++-NUT-Prozessorkern,
Phineas-Timer, Qt-Oberfläche, eingebundener Firmware und Befehlstabellenprogramm.

Handbücher und weitere HP-41CX-Literatur: [HP Calculator Literature](https://literature.hpcalc.org/#model:41CX).

## Voraussetzungen

- Linux, ein C++20-Compiler und CMake ab 3.21.
- Qt ab 6.11 innerhalb von Qt 6: Entwicklungskomponenten Core, Gui, Widgets und DBus.
- Tests: Qt Test, Python 3, `dbus-run-session`, `gdbus`, `desktop-file-validate` und `ldd`.
- Coverage: GCC, ein passendes `gcov` sowie `gcovr`. Python benötigt keine Zusatzpakete.

Geprüft mit GCC 16.2.1 und Qt 6.11.2. Qt 5 und qmake werden nicht mehr unterstützt.
Der Timer verwendet Linux `timerfd` und POSIX-Schnittstellen.

## Kompilieren und starten

```sh
git clone ssh://timetube@git.code.sf.net/p/hp41cx/code hp41cx-code
cd hp41cx-code
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release --parallel
ctest --test-dir build-release --output-on-failure
./build-release/bin/qtnewt
```

Für die Entwicklung ein eigenes Verzeichnis und `-DCMAKE_BUILD_TYPE=Debug`
verwenden. Qt Creator öffnet die `CMakeLists.txt` im Projektstamm. Bei mehreren
Qt-Installationen `-DCMAKE_PREFIX_PATH=/pfad/zu/Qt/6.11/gcc_64` ergänzen.
`-DBUILD_TESTING=OFF` erstellt das Projekt ohne Testabhängigkeiten. Programme
entstehen unter `build-release/bin/`, die Bibliothek unter `build-release/lib/`.
Der Build schreibt keine persönlichen Dateien.

Die Oberfläche benötigt eine grafische Sitzung und einen Sitzungs-D-Bus.
Bei Bedarf `dbus-run-session -- ./build-release/bin/qtnewt` verwenden. Ein zweiter
Aufruf aktiviert die laufende Instanz. `mkopcmap` gibt vier NUT-Befehlstabellen aus.

## API-Dokumentation

Mit installiertem Doxygen erzeugt das optionale CMake-Ziel die kommentierten
Schnittstellen samt Architektur-, Format- und Thread-Hinweisen:

```sh
cmake --build build-release --target docs
```

Die Startseite liegt unter `build-release/docs/html/index.html`; XML entsteht
unter `build-release/docs/xml/`. Dokumentationsfehler lassen das Ziel fehlschlagen.

## Im Benutzerkonto installieren

Das Skript konfiguriert und baut Release und installiert nach `~/.local`:

```sh
./install.sh
```

Das Skript installiert außerdem die Modulsammlung, ROM-Dateien und 43
Schablonen in das Konfigurationsverzeichnis
`${XDG_CONFIG_HOME:-$HOME/.config}/NadiSoft/qtnewt/`, unter `modules/`, `roms/`
und `overlays/`. Vorhandene Dateien bleiben erhalten. Die Modulverwaltung
öffnet standardmäßig `modules/`; Module werden weiterhin ausdrücklich den
Steckplätzen zugeordnet. Die System-Firmware ist weiterhin eingebunden;
kopierte ROM-Dateien ersetzen sie nicht automatisch.

Ein Klick auf den Schablonenhalter öffnet die Auswahl einschließlich eigener
PNG-Dateien aus `overlays/`. Der Ordner wird bei jedem Öffnen neu eingelesen,
die Auswahl gespeichert. Schablonen für tatsächlich geladene Module oder
passende globale Programmlabels im RAM erscheinen fett; vorgemerkte Module
werden erst nach dem Neustart berücksichtigt. Unterstützt werden native 437×800-PNGs und die
320×460-/640×920-PNGs der i41CX-Genuine-Schablonen; deren Geometrie und
Tastenausschnitte werden beim Laden angepasst. Die Schablonen ändern keine
Tastenzuordnungen: Diese im USER-Modus mit `ASN` bzw. dem Modul einrichten.
Herkunft und Prüfsummen stehen in `overlays/SOURCES.json`.

Zusätzliche Argumente werden an die CMake-Konfiguration weitergegeben, etwa
`./install.sh -DCMAKE_PREFIX_PATH=/pfad/zu/Qt/6.11/gcc_64`.

Alternativ die Schritte einzeln ausführen:

```sh
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX="$HOME/.local" -DCMAKE_INSTALL_LIBDIR=lib
cmake --build build-release --parallel
cmake --install build-release
~/.local/bin/qtnewt
```

Installiert werden `bin/qtnewt`, `bin/mkopcmap`, `lib/libNewT.so.3.0.0` und
symbolische Links für ABI 3. Ein relativer Laufzeitsuchpfad findet die Bibliothek;
`LD_LIBRARY_PATH` ist nicht erforderlich. Version 2.1 ändert die NewT-ABI.
Anwendungen, die `libNewT.so.1` oder `libNewT.so.2` verwenden, neu kompilieren.

Menüeintrag **HP-41CX** und Symbol liegen unter
`share/applications/qtnewt.desktop` und `share/pixmaps/hp41cx.png`.
Für den kurzen Aufruf `qtnewt` muss `~/.local/bin` in `PATH` stehen.
Optional nach der Installation einen Desktop-Starter anlegen:

```sh
install -m 755 "$HOME/.local/share/applications/qtnewt.desktop" \
  "$(xdg-user-dir DESKTOP)/qtnewt.desktop"
```

Je nach Desktop-Umgebung anschließend **Starten erlauben** oder eine vergleichbare
Aktion wählen. Das Desktop-Verzeichnis kann ein eigener Pfad sein. CMake mit dem
endgültigen Präfix konfigurieren: Der Menüeintrag enthält absolute Programm- und
Symbolpfade.

## Bedienung

Rechnertasten anklicken. Zum Verschieben einen freien Fensterbereich ziehen;
ein Klick auf den Schablonenhalter öffnet die Schablonenauswahl. Das Kontextmenü
bietet **Set Clock from host** zur Übernahme der Rechnerzeit. Escape oder der
kleine **×** oben rechts speichert den Zustand und beendet das Programm.
**−** daneben minimiert das Fenster.

Weitere Einträge im Kontextmenü:

- **Print…** öffnet den emulierten HP-82143A-Drucker. `PRX`, `PRA` und `PRP`
  geben auf dem Papier aus. Das Fenster bietet MAN/NORM/TRACE, PRINT,
  Papiervorschub, Papier leeren und Speichern als PNG.
- **Load…** lädt HP-41-Programme aus `.raw` oder UTF-8-Textlistings `.hptxt`.
  Vorhandene Programme und Daten bleiben erhalten; zum Aufrufen `XEQ` und
  das globale Label verwenden. Laufende Programme vor dem Import anhalten.
- **Export…** speichert alle Programme im Hauptspeicher als `.hptxt` oder `.raw`.
- **About HP-41CX…** zeigt Version, Autoren und Lizenz an.

Textlistings dürfen Zeilennummern, Leerzeilen und Kommentare enthalten.
Kommentarzeilen beginnen mit `;`, `//`, `#` oder `REM`. Hinter einem Befehl
sind `;`, `//` und ein durch Leerraum getrenntes `#` erlaubt; Zeichen innerhalb
von Anführungszeichen werden unverändert übernommen. Syntaxfehler nennen die
betroffene Zeile. Auch Kommentare in einer durch mindestens zwei Leerzeichen
abgesetzten zweiten Spalte und eingerückte Kommentarfortsetzungen werden
ignoriert. Die ältere Labelschreibweise `LBL'Fac` wird als `LBL "FAC"` gelesen.
Beispiel für eine `.hptxt`-Datei:

```text
001 LBL "SUMME" ; Programmname
002 2
003 ENTER
004 3 // zweiter Summand
005 +
006 END
```

Weitere importierbare Beispiele: [Fakultät](listings/factorial.hptxt) und
[BLACKJAC](listings/blackjac.hptxt). BLACKJAC verwendet mindestens `SIZE 027`;
die Initialisierung und die Aufrufe `SH`, `DL`, `HT` und `S` sind im Listing erklärt.

Alpha-Texte stehen in Anführungszeichen. `APPEND "Text"` hängt Text an.
Sonderzeichen lassen sich mit `\xHH`, Anführungszeichen mit `\"` und
Backslashes mit `\\` schreiben. Nicht benannte Modulbefehle verwenden
`XROM mm,ff`; synthetische Befehlsbytes können als `RAW HH HH …` erhalten werden.

| Computertaste | Rechneraktion |
| --- | --- |
| `0`–`9`, `+`, `-`, `*`, `/` | Zahlen und Grundrechenarten |
| Return / Eingabe am Ziffernblock | ENTER |
| Punkt / Komma | Dezimaltrennzeichen |
| Rücktaste / Entf | Rückpfeil |
| Umschalt | Umschalttaste des Rechners |
| Strg+O | ON |
| Strg+A / Strg+P / Strg+U | ALPHA / PRGM / USER |

Buchstaben entsprechen physischen Rechnertasten. Beispiele: `B` Kehrwert,
`C` Quadratwurzel, `D` Logarithmus, `F` X/Y-Tausch, `H`/`I`/`J` sin/cos/tan,
`N` ENTER, `O` CHS, `P` EEX, `Q` Minus und `U` Plus. Dies sind physische
Tastenzuordnungen und keine direkten ALPHA-Kommandos.
Beispiel: `2`, Return, `3`, `+` berechnet 5.

## Erweiterungsmodule

Im Kontextmenü **Module verwalten…** wählen oder **F2** drücken. Eigene
MOD1-/MOD2-, ROM-/41R- oder HEX-Dateien den vier Steckplätzen zuordnen,
speichern und die Anwendung neu starten. Größere Module belegen folgende
leere Steckplätze. Die Dateien bleiben am ursprünglichen Speicherort.
Die [Modulanleitung](doc/modules.de.md) erklärt Formate, Platzierung und
Hardwaregrenzen.

## Firmware, Zustand und Wiederherstellung

Die vier Dateien aus `roms/` sind als Qt-Ressourcen eingebunden. Eine persönliche
`~/.qtnewt_rom` hat Vorrang; andernfalls ist keine externe ROM-Datei erforderlich.
Build und Installation erzeugen oder überschreiben keine persönliche ROM-Datei.
Siehe [ROM-Format und Reihenfolge](roms/README.TXT).

Reguläres Beenden speichert Prozessor, Anzeige, Timer und RAM atomar in
`~/.qtnewt_ram`. Ungültige Dateien führen zu einer Fehlermeldung. Ein ausdrücklich
aufgerufener fehlgeschlagener Ladevorgang stellt den bisherigen Zustand wieder
her. `QSettings` speichert Fensterposition und Schablone. Ein umbenanntes Programm
verwendet auch einen anderen Standardnamen für ROM und Zustand.

Scheitert der Start an einer persönlichen ROM- oder Zustandsdatei, alle Instanzen
schließen, die genannte Datei sichern und umbenennen, danach neu starten.
Für einen Speicher-Neustart `~/.qtnewt_ram` sichern und umbenennen. Gespeicherte
Programme und Berechnungen erscheinen dann nicht im frischen Rechner. Die
Sicherung bewahrt die bisherigen Daten.

## Tests und Coverage

```sh
ctest --test-dir build-release --output-on-failure
ctest --test-dir build-release -L unit --output-on-failure
cmake -S . -B build-coverage -DCMAKE_BUILD_TYPE=Debug -DHP41_ENABLE_COVERAGE=ON
cmake --build build-coverage --target coverage --parallel
```

Fünfzehn Testgruppen prüfen Register, Befehle, Speicher, Timer, Anzeige,
Zustandsdateien, Module, Eingabe, Rechenoperationen, Start, D-Bus und temporäre Installation.
GUI-Tests verwenden `offscreen`; Tests verwenden temporäre Benutzerverzeichnisse
und eigene D-Bus-Sitzungen. Coverage-Berichte liegen unter
`build-coverage/coverage/`; unter 90 % Zeilenabdeckung schlägt das Ziel fehl.
Der Entwicklungsstand erreichte 96,6 % Zeilen- und 58,3 % Zweigabdeckung.
[Prüfumfang und Grenzen](tests/README.md) sind gesondert dokumentiert.

Sanitizer: einen eigenen Debug-Build mit `-DHP41_ENABLE_SANITIZERS=ON` einrichten.
Dafür müssen die AddressSanitizer-/UndefinedBehaviorSanitizer-Laufzeitbibliotheken
des Compilers installiert sein. Auch Valgrind kann die Testprogramme prüfen.

## Struktur und Grenzen

`NewT/` enthält Prozessor, Register, Disassembler und Timer, `Qtnewt/` den Rechner-
Thread und die Oberfläche. `resources/` enthält Bilder, Schablonen und Firmware;
`tests/` enthält die Regressionstests.

WROM, CLRDATA, Teile der Peripherie und die Halfnut-Anzeige enthalten weiterhin
nicht implementiertes Verhalten. Bankumschaltung erfolgt je Seite und berücksichtigt Modul-Bankgruppen. Die Tests
belegen nicht sämtliche physischen ROM-Bankregeln, Langzeitgenauigkeit des Timers,
alle Erweiterungs-ROMs, jeden Thread-Ablauf oder jede Desktop-Umgebung.
Coverage ist kein Nachweis vollständiger Rechnerkorrektheit.

## Historie und Hinweise

Die [Versionsänderungen 2.0.0](CHANGELOG.md) beschreiben die Modernisierung.
Ursprüngliche Autoren- und Lizenzhinweise bleiben in Quelldateien und der
[historischen README](doc/README.legacy.md) erhalten; diese Version ersetzt sie
nicht. Ältere PDFs unter `doc/`, einschließlich `Bauanleitung.pdf`, beschreiben
den historischen Qt-5-/qmake-Stand.
