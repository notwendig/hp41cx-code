/*
 * NewTPeriphery.cpp
 *
 *  Created on: 19.10.2014
 *      Author: juergen
 */

#include "NewTPeriphery.h"
#include <assert.h>

namespace NEWT
{

NewTPeriphery::NewTPeriphery(address_t start, address_t size)
:size_(size)
,start_(start)
{
}

NewTPeriphery::~NewTPeriphery()
{
}

const char *NewTPeriphery::ofmt_ = "addr=%#4.4hx, size=%hu";
const char *NewTPeriphery::ifmt_ = "addr=%hX, size=%hu";

istream& operator >> (istream& is, NewTPeriphery& obj)
{
	char buffer[80];
	is.getline(buffer,sizeof buffer);
	int rc = sscanf(buffer,obj.ifmt_,&obj.start_,&obj.size_);
	assert(2 == rc);
	return is;
}

ostream& operator << (ostream& os, const NewTPeriphery& obj)
{
	char buffer[80];
	assert( 0 < snprintf(buffer,sizeof buffer,obj.ofmt_,obj.start_,obj.size_));
	os << buffer;
	return os;
}


} /* namespace NEWT */
