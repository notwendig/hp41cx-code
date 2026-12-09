/**
 * @file
 * @brief HP-82143A-Druckermodell und Rasterausgabe.
 * @ingroup core
 */
#pragma once
#include "NewTPeriphery.h"
#include <array>
#include <deque>
#include <functional>
#include <mutex>
#include <vector>

namespace NEWT
{
/**
 * @brief HP-82143A-Drucker mit NPIC-Schnittstelle für SELPF 9.
 * @ingroup devices
 * Der Prozessor liefert Text-, Grafik- und Steuerbytes über ropc(). Zeilen werden
 * als 168 sieben Bit hohe Rasterspalten an den registrierten Empfänger übergeben.
 * Öffentliche Zugriffe sind durch einen rekursiven Mutex serialisiert.
 */
class NewTPrinter : public NewTPeriphery
{
  public:
	/**
	 * @brief Eine Druckzeile; Bit 0 jeder Rasterspalte ist der oberste Bildpunkt.
	 */
	using Line = std::array<uint8_t, 168>;
	/**
	 * @brief Startet mit eingeschaltetem, bereitem Drucker im MAN-Modus.
	 */
	NewTPrinter();
	/**
	 * @brief Liefert den Druckerstatus in den Ziffern 10 bis 13 des Ergebnisregisters.
	 * @return Interne Referenz, die beim nächsten get()-Zugriff überschrieben wird.
	 * @note Die Adresse wird ignoriert; die Firmware verwendet normalerweise ropc().
	 */
	const Register &get(address_t) override;
	/**
	 * @brief Ignoriert gewöhnliche Registerschreibzugriffe; NPIC verwendet ropc().
	 */
	void set(address_t, const Register &) override
	{
	}
	/**
	 * @brief Verarbeitet PRINTC, RDPTRN und die drei NPIC-Flagabfragen.
	 * @param[out] end Niederwertiges Opcode-Bit; true beendet die SELPF-Übergabe.
	 * @param instruction Vom Prozessor geholtes 10-Bit-Wort.
	 * @param[in,out] data Register C: Ausgabe im unteren Byte, Status in Ziffern 10..13.
	 * @return Ergebnis einer Flagabfrage; der Drucker ist eingeschaltet und sofort bereit.
	 */
	bool ropc(bool &end, unsigned instruction, Register &data) override;
	/**
	 * @brief Registriert den Empfänger fertig gerasterter Druckzeilen.
	 * @param output Rückruf; eine leere Funktion deaktiviert die Ausgabe.
	 * @warning Der Rückruf läuft synchron im aufrufenden CPU-Thread unter der
	 * Gerätesperre. Er darf nicht auf den GUI-Thread warten und muss Zeilendaten kopieren.
	 */
	void setOutput(std::function<void(const Line &)> output);
	/**
	 * @brief Stellt den mechanischen Druckermodusschalter nach.
	 * @param mode 0 = MAN, 1 = NORM, 2 = TRACE; andere Werte werden wie MAN behandelt.
	 */
	void setMode(unsigned mode);
	/**
	 * @brief Setzt den Zustand einer Taste am Drucker.
	 * @param advance true für Papiervorschub, false für PRINT.
	 * @param pressed true während die Taste gedrückt ist.
	 * @note Das Aufwecken des Prozessors übernimmt HP41::setPrinterKey().
	 */
	void setKey(bool advance, bool pressed);

  private:
	/**
	 * @brief Dekodiert ein Daten- oder Steuerbyte und aktualisiert Puffer und Status.
	 */
	void write(uint8_t byte);
	/**
	 * @brief Gibt bis zu 168 Rasterspalten aus; Überhang bleibt für Folgezeilen.
	 * @param right true richtet die ausgegebenen Spalten rechtsbündig aus.
	 */
	void flush(bool right);
	/**
	 * @brief Rastert ein Zeichen mit den aktuellen Kleinbuchstaben-/Breitenoptionen.
	 */
	void addCharacter(unsigned character);
	Register result_;
	unsigned status_ = 0x300, mode_ = 0, count_ = 0;
	std::deque<std::vector<uint8_t>> buffer_;
	std::function<void(const Line &)> output_;
	std::recursive_mutex mutex_;
};
} // namespace NEWT
