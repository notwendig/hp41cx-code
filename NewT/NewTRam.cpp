/*
 * NewTRam.cpp
 *
 *  Created on: 18.10.2014
 *      Author: juergen
 */

#include "NewTRam.h"
#include <assert.h>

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

const char *NewTRam::ofmt_ = "offset=%#4.4hX, val=%#14.14llX";
const char *NewTRam::ifmt_ = "offset=%hX, val=%llX";

istream& operator >> (istream& is, NewTRam& ram)
{
	char buffer[80];
	address_t  o=0;
	regvalue_t v=0;
	is >> *(NewTPeriphery*)&ram;
	ram.data_.resize(ram.size());

	while( is && is.getline(buffer,sizeof buffer))
	{
		if( !strcmp(buffer,"END"))

			break;
		int rc = sscanf(buffer,ram.ifmt_, &o, &v);
		if( 2 == rc)
		{
			assert( o < ram.size());
			ram.data_.at(o) = Register(v);
		}
		else
			throw;
	}
	return is;
}

ostream& operator << (ostream& os, const NewTRam& ram)
{
	int n = 0;

	os << *(NewTPeriphery*)&ram << endl;
	for_each(
		ram.data_.begin(),
		ram.data_.end(),
		[&os,&n,&ram](Register r)
		{
		char buffer[80];
		if((regvalue_t) r)
		{
			snprintf(buffer, sizeof buffer, ram.ofmt_, n , (regvalue_t) r);
			os << buffer << endl;
		}
		n++;
		}
	);
	os << "END" << endl;
	return os;
}

} /* namespace NEWT */
