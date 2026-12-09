/**
 * @file
 * @brief Übersetzung zwischen UTF-8-HPTXT und RAW-Programmen.
 * @ingroup gui
 */
#pragma once
#include <QByteArray>
#include <QString>

/**
 * @brief Übersetzt ein UTF-8-dekodiertes HP-41-Listing in RAW-Befehlsbytes.
 * @ingroup programs
 * @param text Listing mit optionalen Schrittnummern und Kommentaren.
 * @return Befehlsstrom mit abschließendem END; der Rechner wird nicht verändert.
 * @throws std::runtime_error Bei Syntaxfehlern mit Quellzeile oder überschrittenen Grenzen.
 * @note Unterstützt markierte und ausgerichtete Kommentarspalten, Legacy-Labels,
 * Alpha-Escapes, XROM-Nummern und synthetische RAW-Bytes. Der eigentliche
 * Speicherimport erfolgt getrennt durch NEWT::importRawProgram().
 */
QByteArray compileProgramText(const QString &text);
/**
 * @brief Wandelt einen RAW-Befehlsstrom in ein nummeriertes Textlisting um.
 * @ingroup programs
 * @param bytes Befehlsbytes einschließlich END-Anweisungen.
 * @return Mit Zeilenumbrüchen abgeschlossenes Listing für .hptxt-Dateien.
 * @throws std::runtime_error Bei abgeschnittenen Befehlen.
 * @note Nullfüllbytes werden ausgelassen. Bekannte Modulbefehle erhalten Namen;
 * andere XROMs und synthetische Bytes werden numerisch bzw. als RAW ausgegeben.
 */
QString decompileProgramText(const QByteArray &bytes);
