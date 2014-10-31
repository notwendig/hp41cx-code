/*
 * NewTPeriphery.cpp
 *
 *  Created on: 19.10.2014
 *      Author: juergen
 */

#include "NewTPeriphery.h"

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

} /* namespace NEWT */
