/**
 * @file
 * @brief 56-Bit-Register und Ziffernzugriffe.
 * @ingroup core
 */
#ifndef REGISTER_H
#define REGISTER_H

#include <stdint.h>
#include <cstring>
#include <iostream>
#include <iomanip>
#include <ios>

namespace NEWT {

using namespace std;

const int REG_SIZE    =14; ///< Ziffernzahl eines NUT-Registers.

typedef uint8_t digit; ///< Speicherträger für eine 4-Bit-Ziffer (0..15).
typedef uint64_t regvalue_t; ///< Ganzzahliger Speicherträger für die 56 Registerbits.
typedef uint16_t address_t; ///< 16-Bit-Programmadresse bzw. gerätespezifische Busadresse.

/**
 * @brief NUT-Register aus 14 vier Bit breiten Ziffern.
 * @ingroup core
 * Ziffer 0 liegt im niederwertigsten Nibble. Feldgrenzen sind inklusive und
 * müssen kleiner als REG_SIZE sein. Bei `last < first` reicht das Feld bis
 * Ziffer 13. Schreibzugriffe erhalten alle Ziffern außerhalb des Feldes.
 */
class Register
{
public:
	/**
	 * @brief Erzeugt ein vollständig gelöschtes Register.
	 */
	Register();
	/**
	 * @brief Übernimmt die unteren 56 Bits von val.
	 * @param val Initialer Registerinhalt.
	 */
	explicit Register(regvalue_t val);
	/**
	 * @brief Kopiert den vollständigen Inhalt von rh.
	 */
	Register(const Register &rh);
	/**
	 * @brief Ermöglicht das Zerstören abgeleiteter Register über diese Basisklasse.
	 */
	virtual ~Register();

	/**
	 * @brief Ersetzt eine Ziffer durch die unteren vier Bits von val.
	 * @param idx Ziffernindex von 0 bis 13.
	 * @param val Neuer Ziffernwert.
	 */
	void   	   		set(unsigned idx, digit val);
	/**
	 * @brief Schreibt einen rechtsbündigen Wert in ein inklusives Ziffernfeld.
	 * @param first Erste zu ersetzende Ziffer.
	 * @param last Letzte Ziffer; kleinere Werte als first bedeuten Ziffer 13.
	 * @param val Wert, dessen niederwertigste Ziffer nach first verschoben wird.
	 */
	void   	   		set(unsigned first, unsigned last, regvalue_t val);
	/**
	 * @brief Kopiert das Feld aus denselben Ziffernpositionen von d.
	 * @param first Erste zu ersetzende Ziffer.
	 * @param last Inklusive Feldgrenze.
	 * @param d Quellregister; dessen Inhalt wird nicht nach first verschoben.
	 */
	void   	   		set(unsigned first, unsigned last, const Register&d);
	/**
	 * @brief Weist einen auf 56 Bits begrenzten Wert zu und liefert ihn zurück.
	 */
	regvalue_t 		operator = (regvalue_t val) {return data_ = val & MAX_REG;}
	/**
	 * @brief Kopiert den Inhalt und liefert dieses Register zurück.
	 */
	const Register& operator = (const Register &rh);

	/**
	 * @brief Liefert die Ziffer am Index idx im Bereich 0 bis 15.
	 */
	digit      		get(unsigned idx) const;
	/**
	 * @brief Liefert das ausgewählte inklusive Feld rechtsbündig.
	 */
	regvalue_t 		get(unsigned first, unsigned last)const;
	/**
	 * @brief Liefert den gesamten Registerinhalt als Ganzzahl.
	 */
	operator   		regvalue_t() const { return data_;}

	/**
	 * @brief Setzt alle 14 Ziffern auf null.
	 */
	void clr(void) { data_ = 0;}

	/**
	 * @brief Schreibt den Inhalt als Hexadezimalzahl mit 14 Ziffern.
	 */
	friend ostream& operator << (ostream &os, const Register& d);
	/**
	 * @brief Liest eine Hexadezimalzahl; ein Lesefehler lässt den Inhalt unverändert.
	 */
	friend istream& operator >> (istream &is,       Register& d);
	/**
	 * @brief Maske aller 56 gültigen Registerbits.
	 */
	static const regvalue_t MAX_REG;
protected:
	/**
	 * @brief Erzeugt die Bitmaske für ein inklusives Ziffernfeld.
	 */
	regvalue_t fmsk( unsigned first, unsigned last) const;

private:
	regvalue_t data_;
};


} // namespace NEWT

#endif // REGISTER_H
