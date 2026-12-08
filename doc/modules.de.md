# Erweiterungsmodule

[English](modules.en.md) · [README](../README.de.md)

## Module einrichten

1. Mit **F2** oder im Kontextmenü **Module verwalten…** öffnen.
2. Eine eigene `.mod`, `.rom`, `.41r` oder `.hex` auswählen. Die Vorschau zeigt
   Titel, Format und belegte Steckplätze; der Tooltip enthält Seiten/Banken und Metadaten.
3. **Speichern**, die Anwendung mit Escape beenden und neu starten.
   **Abbrechen** verwirft Änderungen. **Entfernen** löst die Zuordnung.

Die Dateien werden nicht kopiert und müssen lesbar am gewählten Ort bleiben.
Absolute Pfade liegen in QSettings unter `Modules/port1` bis `Modules/port4`.
Beim Neustart wird jede Datei erneut geprüft. Bei ungültiger Konfiguration
erscheint eine Meldung; die Grundfirmware startet ohne zusätzliche Module.
Mit F2 die Zuordnungen korrigieren oder entfernen und erneut starten.

Jeder Steckplatz umfasst zwei 4K-Wort-Seiten: 1 = 8/9, 2 = A/B, 3 = C/D,
4 = E/F. Größere Module dürfen folgende leere Steckplätze belegen, jedoch
keinen weiteren konfigurierten Steckplatz überspringen. Konflikte verhindern
das Speichern. Änderungen wirken erst beim nächsten Programmstart.

## Dateiformate

- **MOD1/MOD2:** Metadaten, feste/relative Seiten, Seitengruppen und bis zu vier
  Bänke werden ausgewertet. Jede belegte Seite benötigt Bank 1. Bankgruppen
  schalten zusammen; unabhängige Module und System-ROM bleiben getrennt.
- **ROM/41R:** aufeinanderfolgende Seiten mit je 8192 Bytes (4096 10-Bit-Wörter,
  je zwei Bytes, höherwertiges zuerst) oder 5120 Bytes im MOD1-Bitformat.
  Bei mehrdeutiger Länge hat gültiges ungepacktes Format Vorrang.
  Andere 5120-Byte-Packungen müssen vorher konvertiert werden.
- **HEX:** vier hexadezimale Felder `bank page offset opcode`, beispielsweise
  `0 0 000 130`. Bank ist 0–3, Offset 000–FFF, Opcode 000–3FF.
  Seiten 0–7 sind relativ zum gewählten Steckplatz; Seiten 8–F sind fest.
  Beide Varianten dürfen nicht gemischt werden. `#` beginnt einen Kommentar.
  Fehlende Wörter werden mit null gefüllt. Intel HEX wird nicht unterstützt.

Maximale Dateigröße: 4 MiB. Systemseiten 0–7, RAM-/MLDL-Module und MOD-Dateien
mit zusätzlicher Hardware oder Speicher werden abgewiesen. Drucker, HP-IL,
Kartenleser und andere Peripherie werden dadurch nicht ergänzt. Die bisherigen
Emulatorgrenzen gelten weiterhin; nicht jedes Modulprogramm ist geprüft.

Zusätzliche Modul-ROMs werden nicht mitgeliefert. Nur Dateien verwenden, für
die entsprechende Nutzungsrechte bestehen. Formatreferenz: die MOD-Werkzeuge
im [V41-Quellpaket](https://hp.giesselink.com/v41.htm).
