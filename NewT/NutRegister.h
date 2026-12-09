/**
 * @file
 * @brief Feldweise NUT-Registerarithmetik.
 * @ingroup core
 */
/*
 * NutRegister.h
 *
 *  Created on: 12.09.2014
 *      Author: juergen
 */

#ifndef NUTREGISTER_H_
#define NUTREGISTER_H_

#include "register.h"

namespace NEWT {

/**
 * @brief Ziffernweise NUT-Arithmetik und Logik auf einem 56-Bit-Register.
 * @ingroup core
 * Die Operationen verändern nur das inklusive Feld [first, last]. Für Arithmetik
 * und Verschiebungen gilt `0 <= first <= last < REG_SIZE`.
 */
class NutRegister : public Register
{
public:
	/**
	 * @brief Initialisiert alle Ziffern mit null.
	 */
	NutRegister();
	/**
	 * @brief Initialisiert den Inhalt mit den unteren 56 Bits von val.
	 */
	NutRegister(regvalue_t val);
	/**
	 * @brief Kopiert ein allgemeines Register in ein Rechenregister.
	 */
	NutRegister(const Register& val);
	/**
	 * @brief Zerstört das Rechenregister.
	 */
	virtual ~NutRegister();

	/**
	 * @brief Tauscht das inklusive Ziffernfeld mit rh.
	 * @return Dieses Register.
	 * @note Bei last < first wird die obere Grenze auf Ziffer 13 erweitert.
	 */
	const NutRegister& swap(unsigned first, unsigned last, NutRegister &rh);
	/**
	 * @brief Tauscht sämtliche Ziffern mit rh und liefert dieses Register.
	 */
	const NutRegister& swap(NutRegister &rh);

	/**
	 * @brief Addiert ein Ziffernfeld mit Eingangsübertrag.
	 * @param first Niederwertigste beteiligte Ziffer.
	 * @param last Höchstwertigste beteiligte Ziffer, inklusive.
	 * @param rh Rechter Operand mit gleich positionierten Ziffern.
	 * @param base Zahlenbasis, normalerweise 10 oder 16.
	 * @param carry Eingangsübertrag 0 oder 1.
	 * @return Ausgangsübertrag der letzten Ziffer, 0 oder 1.
	 */
	digit adc(unsigned first, unsigned last, const Register& rh, uint8_t base, int carry=0);
	/**
	 * @brief Subtrahiert rh und einen Eingangs-Borrow aus dem Ziffernfeld.
	 * @param first Niederwertigste beteiligte Ziffer.
	 * @param last Höchstwertigste beteiligte Ziffer, inklusive.
	 * @param rh Rechter Operand mit gleich positionierten Ziffern.
	 * @param base Zahlenbasis, normalerweise 10 oder 16.
	 * @param carry Eingangs-Borrow 0 oder 1.
	 * @return Ausgangs-Borrow der letzten Ziffer, 0 oder 1.
	 */
	digit sbc(unsigned first, unsigned last, const Register& rh, uint8_t base, int carry=0);

	/**
	 * @brief Verknüpft das Feld ziffernweise mit rh durch bitweises ODER.
	 */
	const NutRegister& ored(unsigned first, unsigned last, const Register& rh);
	/**
	 * @brief Verknüpft das Feld ziffernweise mit rh durch bitweises UND.
	 */
	const NutRegister& anded(unsigned first, unsigned last, const Register& rh);

	/**
	 * @brief Verschiebt das Feld um eine Ziffer nach rechts; links wird null eingefügt.
	 */
	const NutRegister& sr(unsigned first, unsigned last);
	/**
	 * @brief Verschiebt das Feld um eine Ziffer nach links; rechts wird null eingefügt.
	 */
	const NutRegister& sl(unsigned first, unsigned last);
};

} /* namespace NEWT */

#endif /* NUTREGISTER_H_ */
