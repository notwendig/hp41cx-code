/*
 * NewTRom.cpp
 *
 *  Created on: 18.10.2014
 *      Author: juergen
 */

#include "NewTRom.h"

namespace NEWT
{

NewTRom::NewTRom(address_t size)
:data_(size)
{
}

NewTRom::~NewTRom()
{
}

romdata_t NewTRom::operator [] (address_t addr) throw(std::out_of_range)
{
	return data_.at(addr);
}

void NewTRom::setRom(address_t addr, romdata_t data) throw(std::out_of_range)
{
	data_.at(addr) = data;
}

} /* namespace NEWT */
