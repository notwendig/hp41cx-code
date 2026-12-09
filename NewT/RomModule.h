/**
 * @file
 * @brief ROM-Modulformate und Platzierung auf vier Steckplätzen.
 * @ingroup core
 */
#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace NEWT {
/**
 * @brief Unplatzierte 4-Kwort-ROM-Seite einschließlich MOD-Platzierungsregeln.
 * @ingroup modules
 * MOD-Dateien verwenden Banknummern 1..4. Positionswerte 0x100..0x107 stehen
 * intern für relativ zum gewählten Steckplatz adressierte ROM-/HEX-Seiten.
 */
struct ModulePage
{
	std::string name; ///< Anzeigename der Seite aus dem MOD-Deskriptor.
	unsigned position = 0x1F; ///< Feste Seite, MOD-Platzierungsregel oder interne relative Position.
	unsigned pageGroup = 0; ///< Gemeinsame Platzierungsgruppe; null bedeutet unabhängig.
	unsigned bank = 1; ///< MOD-Banknummer 1..4 vor der Platzierung.
	unsigned bankGroup = 0; ///< MOD-Gruppe für gekoppelte Bankumschaltung; null bedeutet unabhängig.
	std::array<uint16_t,4096> words{}; ///< ROM-Inhalt, ein 10-Bit-Opcode pro Element.
};

/**
 * @brief Validiertes ROM-Modul mit Metadaten und unplatzierten Seiten.
 * @ingroup modules
 */
struct RomModule
{
	/// Metadaten des MOD-Kopfs und erkannte Formatkennung; bei Roh-ROMs teilweise leer.
	std::string title, version, author, copyright, license, format;
	std::vector<ModulePage> pages; ///< Geprüfte Seiten in Dateireihenfolge.
	/**
	 * @brief Liest MOD1/MOD2, HEX oder gepackte/ungepackte ROM-/41R-Dateien.
	 * @param data Vollständiger Dateiinhalt; maximal 4 MiB.
	 * @param extension Dateiendung mit oder ohne Punkt, unabhängig von Großschreibung.
	 * @return Geprüfte Metadaten und auf 10 Bit begrenzte ROM-Wörter.
	 * @throws std::runtime_error Bei Formatfehlern oder nicht unterstützter Zusatzhardware.
	 * @note Beschreibbare MOD-Seiten, System-MODs und RAM-Anforderungen werden abgewiesen.
	 */
	static RomModule parse(const std::vector<uint8_t> &data, const std::string &extension);
};

/**
 * @brief Eine ROM-Seite nach erfolgreicher Belegung von Adresse und Bank.
 * @ingroup modules
 * Banknummern sind hier nullbasiert. Bankgruppen sind pro Modul-Steckplatz getrennt.
 */
struct PlacedModulePage
{
	/// Absolute Seite 8..15, nullbasierte Bank und isolierte Umschaltgruppe.
	unsigned page, bank, bankGroup;
	std::array<uint16_t,4096> words; ///< Vollständiger Inhalt der platzierten Seite.
};

// Ports are numbered 1..4. A module may also consume following empty ports.
/**
 * @brief Verteilt Modulseiten unter Beachtung fester und relativer Platzierungsregeln.
 * @ingroup modules
 * @param module Bereits geparstes Modul mit mindestens einer Seite.
 * @param firstPort Erster erlaubter Steckplatz, 1..4.
 * @param lastPort Letzter erlaubter Steckplatz, inklusive.
 * @return Belegte Seiten/Bänke mit voneinander isolierten Modul-Bankgruppen.
 * @throws std::runtime_error Bei ungültigen Regeln oder fehlender Belegung.
 * @note Zusammengehörige Seiten werden gemeinsam platziert; jede belegte Seite
 * braucht eine Basisbank. Die Backtracking-Suche ist auf 100000 Aufrufe begrenzt.
 */
std::vector<PlacedModulePage> placeModule(const RomModule &module, unsigned firstPort,
	unsigned lastPort = 4);
}
