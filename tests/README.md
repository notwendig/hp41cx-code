# Testsuite — HP-41CX 3.0.0

[English](README.en.md) · [Projektdokumentation](../README.de.md)

Prüfstand v3.0.0 vom 09.12.2026: Release-Build mit GCC 16.2.1 und Qt 6.11.2;
alle 16 CTest-Gruppen erfolgreich, einschließlich D-Bus- und Installationsprüfungen.
Die Doxygen-Dokumentation wurde ohne Fehler erzeugt.

## Ausführen

Voraussetzungen: Linux, GCC mit C++20, Qt ab 6.11 einschließlich Qt Test,
CMake ab 3.21, Python 3, `dbus-run-session`, `gdbus`, `desktop-file-validate`
und `ldd`. Python benötigt keine zusätzlichen Pakete.

```sh
cmake -S . -B build-tests -DCMAKE_BUILD_TYPE=Debug
cmake --build build-tests --parallel
ctest --test-dir build-tests --output-on-failure
```

Für die Prüfung mit deaktivierten Assertions dasselbe mit
`-DCMAKE_BUILD_TYPE=Release` in einem separaten Build-Verzeichnis ausführen.
`-DBUILD_TESTING=OFF` baut ausschließlich die Anwendung und das CLI-Werkzeug.

Alle GUI-Tests laufen mit `QT_QPA_PLATFORM=offscreen`. Anwendungstests benutzen
einen eigenen D-Bus. Dafür müssen lokale Unix-Sockets erlaubt sein. Fehler beim
Start des D-Bus lassen den Test fehlschlagen; sie werden nicht still übersprungen.
Benutzerverzeichnis, Zustandsdateien und Installationsziele der Tests liegen in
temporären Verzeichnissen. Die Installation verwendet `DESTDIR`.

## Umfang und Sollwerte

| Suite | Geprüftes Verhalten |
| --- | --- |
| `register_suite` | Alle Feldgrenzen, Einzelziffern, Maskierung, Kopieren, Streams, Verschieben, Logik und Austausch; Addition/Subtraktion für Basis 10/16 mit beiden Überträgen. |
| `isa_suite` | Alle 1.024 Opcode-Kodierungen; 32 Rechenbefehle × acht Felder × zwei Basen × vier Zeigerkonfigurationen mit je acht Operanden; Sprünge, vierstufiger Stack, Registertransfers, Status, Bus, ROM-Bänke und Disassembler. |
| `timer_suite` | BCD-Rechenmodell, A/B-Kommandos, Start/Stop, Alarme, Überläufe, Intervalltimer, Kalibrierungszugriffe, Zustandsprüfung und Thread-Lebensdauer. |
| `io_suite` | RAW-Import/Export, Erhalt vorhandener Programme und Daten, unveränderter Speicher nach Importfehlern sowie Druckerprotokoll, Zeichen, Grafik und Ausrichtung. |
| `program_suite` | Textlistings, Zeilennummern, Kommentare, Zahlen, Alpha-Texte, Sprünge, Register, XROM und Export/Import-Rundlauf. |
| `display_suite` | Alle 17 Lese-/Schreibadressen gegen ein Ringpuffermodell, Zeichen und Satzzeichen, Annunciatoren, Ein/Aus und fehlerhafte Zustände. |
| `module_suite` | MOD1/MOD2, gepackte und ungepackte ROMs, HEX, Metadatenfehler, Platzierung, Bankgruppen, Konfiguration, Start und Dialogvalidierung mit synthetischen Modulen. |
| `state_suite` | Vollständige Wiederherstellung, Nullsetzen ausgelassener RAM-Werte, ungültige/adressfremde Firmware, Dateifehler, Rücknahme fehlgeschlagener Ladevorgänge und Zugriffe bei laufendem Prozessor. |
| `core_regressions` | Frühere Fehler in ROM-Seiten, Registerbreite, Statusabfragen, Zeigern und Timer-Wiederherstellung. |
| `gui_regressions` | Tastaturzuordnungen, Wiederholungen, Mausfreigabe, Schablonenauswahl aus dem Konfigurationsordner mit Formatprüfung, Geometrieanpassung und Wiederherstellung, Anzeigenübertragung und zehn Rechenabläufe mit numerisch geprüften Ergebnissen. |
| `opcode_table`, `integration_cli` | Erfolgreiche, vollständige Ausgabe aller vier Opcode-Tabellen. |
| `integration_config_install` | Installation von Modulen, ROMs und Schablonen im Standard-/XDG-Konfigurationsordner, wiederholte Installation und Erhalt eigener Dateien; CMake-Aufrufe werden für diesen isolierten Skripttest ersetzt. |
| `integration_install` | Temporäre Installation, Programmausführung, Bibliotheksauflösung sowie Menüeintrag und Symbol. |
| `integration_startup`, `app_lifecycle` | Start ohne externe Firmware, Einzelinstanz, fehlender D-Bus, ungültige Startdateien und reguläres Beenden einschließlich Speicherung. |

Rechen-Sollwerte entstehen aus Ganzzahlarithmetik auf ganzen Registerfeldern;
der Produktionscode rechnet ziffernweise. LCD-Sollwerte verwenden rotierende
Arrays. Zufallsoperanden haben feste Seeds. Zeitabhängige Tests warten auf eine
Bedingung mit Zeitlimit statt auf einen exakten Scheduler-Zeitpunkt.

Gezielte Ausführung:

```sh
ctest --test-dir build-tests -L unit --output-on-failure
ctest --test-dir build-tests -L dbus --output-on-failure
./build-tests/bin/isa_tests arithmetic:op09-field3-base10-pointer0
```

## Gemessene Abdeckung

Zusätzlich wird `gcovr` benötigt. Compiler und `gcov` müssen zueinander passen.

```sh
cmake -S . -B build-coverage -DCMAKE_BUILD_TYPE=Debug -DHP41_ENABLE_COVERAGE=ON
cmake --build build-coverage --target coverage --parallel
```

Das Ziel führt zuerst sämtliche Tests aus und erzeugt danach
`build-coverage/coverage/index.html`, `summary.json` und `summary.txt`.
Der Bericht erfasst Produktionscode, keine Testdateien oder generierten
Qt-Ressourcen. Unter 90 % Zeilenabdeckung schlägt das Coverage-Ziel fehl.
Für einen frischen Messlauf ein neues Build-Verzeichnis verwenden;
gcov-Zähler bereits ausgeführter Tests werden sonst zusammengeführt.

Messstand vom 08.12.2026 mit GCC 16.2.1 und Qt 6.11.2: dreizehn erfolgreiche
Testgruppen, über 2.800 Prüffälle, 96,6 % Zeilenabdeckung und 58,3 %
Zweigabdeckung. Diese Werte gelten für den gemessenen Stand und müssen nach
Änderungen neu ermittelt werden. Ausnahmewege und nicht implementierte
Hardwarefunktionen sind ausdrücklich kein Vollständigkeitsnachweis.

## Grenzen

Ausführung aller Opcode-Kodierungen ist keine vollständige semantische Prüfung
aller Maschinenzustände. `WROM`, `CLRDATA`, Teile der Peripherie und die
Halfnut-Anzeige enthalten weiterhin nicht implementierte Funktionen. Die Tests
belegen dort nur das vorhandene Stub-Verhalten. Die seitenweise
Bankumschaltung und Modul-Bankgruppen belegen nicht sämtliche realen HP-ROM-Bankregeln.

Nicht vollständig geprüft sind Langzeitgenauigkeit und physische Timer-Hardware,
sämtliche ROM-Programme und Erweiterungsmodule, jeder mögliche Thread-Ablauf,
Anzeige auf allen Desktop-Systemen sowie Menüsortierung und Desktop-Vertrauen
eines konkreten Fenstermanagers. Coverage-Prozente ersetzen diese Nachweise nicht.
