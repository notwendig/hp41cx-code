/**
 * @file
 * @brief Abstrakte Peripherieschnittstelle und Zustandsspeicherung.
 * @ingroup core
 */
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
	address_t start = 0, size = 0;
	int rc = sscanf(buffer,obj.ifmt_,&start,&size);
	if(rc != 2 || start != obj.start_ || size != obj.size_)
		is.setstate(ios::failbit);
	return is;
}

ostream& operator << (ostream& os, const NewTPeriphery& obj)
{
	char buffer[80];
	if(snprintf(buffer,sizeof buffer,obj.ofmt_,obj.start_,obj.size_) <= 0)
		os.setstate(ios::failbit);
	os << buffer;
	return os;
}


} /* namespace NEWT */
