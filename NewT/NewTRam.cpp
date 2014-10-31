/*
 * NewTRam.cpp
 *
 *  Created on: 18.10.2014
 *      Author: juergen
 */

#include "NewTRam.h"

namespace NEWT
{

NewTRam::NewTRam(address_t start, address_t size)
:NewTPeriphery(start, size)
,data_(size)
{
}

NewTRam::~NewTRam()
{
}

const Register& NewTRam::get(address_t addr)
{
	return data_.at(addr);
}

void NewTRam::set(address_t addr, const Register& reg)
{

	 data_.at(addr) = reg;
}


} /* namespace NEWT */
