/**
 * @file
 * @brief Atomarer RAW-Programmaustausch mit dem Hauptspeicher.
 * @ingroup core
 */
#pragma once
#include "register.h"
#include <map>
#include <vector>

namespace NEWT
{
// Import packed HP-41 FOCAL code at .END.; preserve existing programs and data.
/**
 * @brief Hängt gepackten HP-41-FOCAL-Code am globalen .END. an.
 * @ingroup programs
 * @param[in,out] memory Initialisierter Registerspeicher einschließlich Register 0xD.
 * @param bytes RAW-Befehlsstrom mit abschließendem END und optionalen Nullfüllbytes.
 * @throws std::runtime_error Bei ungültigem Code, Verkettung oder fehlendem Platz.
 * @note Bestehende Programme und Daten bleiben erhalten. Ein bisher nur durch
 * .END. abgeschlossenes Programm erhält ein eigenes END. Sprungdistanzen und
 * Labelketten werden neu aufgebaut; importierte Tastenzuordnungen werden gelöscht.
 * @post Erst nach erfolgreicher Prüfung wird die bearbeitete Speicherkopie getauscht.
 * @warning Der Aufrufer muss gleichzeitige Prozessorzugriffe ausschließen.
 */
void importRawProgram(std::map<address_t, Register> &memory, const std::vector<uint8_t> &bytes);
/**
 * @brief Exportiert die Programme des Hauptspeichers als portablen RAW-Strom.
 * @ingroup programs
 * @param memory Initialisierter, während des Zugriffs unveränderlicher Registerspeicher.
 * @return Programme in Speicherreihenfolge; leer, wenn nur das globale .END. existiert.
 * @throws std::runtime_error Bei ungültigen Speichergrenzen oder Befehlsdaten.
 * @note Globale Verweise, Sprung-Caches und Tastenzuordnungen werden normalisiert;
 * der Registerspeicher selbst bleibt unverändert.
 */
std::vector<uint8_t> exportRawPrograms(const std::map<address_t, Register> &memory);
} // namespace NEWT
