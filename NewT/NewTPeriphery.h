/**
 * @file
 * @brief Abstrakte Peripherieschnittstelle und Zustandsspeicherung.
 * @ingroup core
 */
/*
 * NewTPeriphery.h
 *
 *  Created on: 19.10.2014
 *      Author: juergen
 */

#ifndef NEWTPERIPHERY_H_
#define NEWTPERIPHERY_H_
#include "register.h"
#include <iostream>
#include <iomanip>

namespace NEWT
{

using namespace std;

/**
 * @brief Historische Bezeichnungen der externen NUT-Statusleitungen.
 * @ingroup devices
 * st() liefert eine Bitmaske. Die Enum-Werte bilden die in den Kommentaren
 * genannten Hardware-Bitnummern nicht durchgängig ab. Geräte bilden ihre
 * tatsächlichen Flagmasken ausdrücklich, siehe NewTPhineas::st().
 */
typedef enum {
	//	flag number device	        Mnemonic Used for
	PBSY,	//	0	82143A 82242A	?PBSY	Printer Busy
	CRDR,	//	1	82104A			?CRDR	Card Reader
	WNDB,	//	2	82153A			?WNDB	Wand Byte Available
	EDAV,	//	5	82242A			?EDAV	Emitter Diode Available
	IFCR,	//	6	82160A			?IFCR	Interface Clear Received
	SRQR,	//	7	82160A			?SRQR	Service Request Received
	FRAV,	//	8	82160A			?FRAV	Frame Available
	FRNS,	//	9	82160A			?FRNS	Frame Received Not As Sent
	ORAV,	//	10	82160A			?ORAV	Output Register Available
	ALM	=12,//	12	82182A			?ALM	Alarm
	SER,	//	13	all				?SER 	Service Request
} pstatus_t;

/**
 * @brief Gemeinsame Schnittstelle für Register- und intelligente Peripherie.
 * @ingroup devices
 * Der Prozessorkern besitzt die angeschlossenen Geräte nicht. Sie müssen während
 * aller Buszugriffe leben. Leseergebnisse werden üblicherweise sofort kopiert.
 */
class NewTPeriphery
{
public:
	/**
	 * @brief Legt die Geräteidentität für Bus und Zustandsdateien fest.
	 * @param start Geräteadresse bzw. SELPF-Gerätenummer.
	 * @param size Anzahl der vom Geräteobjekt beschriebenen Adressen.
	 */
	NewTPeriphery(address_t  start, address_t size);
	/**
	 * @brief Virtueller Destruktor für gerätespezifische Aufräumarbeiten.
	 */
	virtual ~NewTPeriphery();
	/**
	 * @brief Liest ein Geräteregister an der Adresse addr.
	 * @return Geräteinterne Referenz, die ein Folgezugriff überschreiben darf.
	 */
	virtual const Register& get(address_t addr) = 0;
	/**
	 * @brief Schreibt den Inhalt von reg an die gerätespezifische Adresse addr.
	 */
	virtual void      set(address_t addr, const Register& reg) = 0;
	/**
	 * @brief Liefert externe Flagbits; seldev kennzeichnet die Auswahl durch PFAD=C.
	 */
	virtual pstatus_t st(bool seldev) const { return (pstatus_t)0;}
	/**
	 * @brief Liefert die bei der Konstruktion angegebene Gerätegröße.
	 */
	virtual address_t size(void) const { return size_;}
	/**
	 * @brief Liefert die bei der Konstruktion angegebene Startadresse.
	 */
	virtual address_t start(void) const { return start_;}

	/**
	 * @brief Verarbeitet einen nach SELPF an das Gerät übergebenen Opcode.
	 * @param[out] endctrl true gibt die Befehlsausführung an die CPU zurück.
	 * @param opc Vom Prozessor geholtes 10-Bit-Wort.
	 * @param[in,out] reg CPU-Register C für Geräte-Ein- und -Ausgabe.
	 * @return Vom Gerät gelieferter Carry-Zustand.
	 */
	virtual bool ropc(bool &endctrl, unsigned opc, Register &reg) { endctrl=true; return false;}

	/**
	 * @brief Prüft gespeicherte Adresse und Größe; Abweichungen setzen failbit.
	 */
	friend istream& operator >> (istream& is,       NewTPeriphery& opj);
	/**
	 * @brief Schreibt Adresse und Größe als gemeinsamen Geräte-Zustandskopf.
	 */
	friend ostream& operator << (ostream& os, const NewTPeriphery& obj);

protected:
	/**
	 * @brief scanf-Format des gespeicherten Geräte-Zustandskopfs.
	 */
	static const char* ifmt_;	// input format
	/**
	 * @brief printf-Format des gespeicherten Geräte-Zustandskopfs.
	 */
	static const char* ofmt_;	// output format

private:
	address_t size_;			// size (register) of device
	address_t start_;			// device select address
	static uint8_t		fo_;
};

} /* namespace NEWT */

#endif /* NEWTPERIPHERY_H_ */
