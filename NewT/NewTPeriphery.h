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

class NewTPeriphery
{
public:
	NewTPeriphery(address_t  start, address_t size);
	virtual ~NewTPeriphery();
	virtual const Register& get(address_t addr) = 0;
	virtual void      set(address_t addr, const Register& reg) = 0;
	virtual pstatus_t st(bool seldev) const { return (pstatus_t)0;}
	virtual address_t size(void) const { return size_;}
	virtual address_t start(void) const { return start_;}

	virtual bool ropc(bool &endctrl, unsigned opc, Register &reg) { endctrl=true; return false;}

	friend istream& operator >> (istream& is,       NewTPeriphery& opj);
	friend ostream& operator << (ostream& os, const NewTPeriphery& obj);

protected:
	static const char* ifmt_;	// input format
	static const char* ofmt_;	// output format

private:
	address_t size_;			// size (register) of device
	address_t start_;			// device select address
	static uint8_t		fo_;
};

} /* namespace NEWT */

#endif /* NEWTPERIPHERY_H_ */
