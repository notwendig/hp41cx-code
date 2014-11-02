/*
 * NewTRam.h
 *
 *  Created on: 18.10.2014
 *      Author: juergen
 */

#ifndef NEWTRAM_H_
#define NEWTRAM_H_

#include <stdexcept>
#include <iostream>
#include <deque>
#include <algorithm>

#include "register.h"
#include "NewTPeriphery.h"
namespace NEWT
{

using namespace std;

class NewTRam : public NewTPeriphery
{
public:
	NewTRam(address_t start, address_t size);
	virtual ~NewTRam();
	virtual const Register& get(address_t addr);
	virtual void    set(address_t addr, const Register& reg);

	friend ostream& operator << (ostream& os, const NewTRam& ram);
	friend istream& operator >> (istream& is,       NewTRam& ram);

protected:
	static const char *ifmt_;
	static const char *ofmt_;
private:
	std::deque<Register>  data_;
};

} /* namespace NEWT */

#endif /* NEWTRAM_H_ */
