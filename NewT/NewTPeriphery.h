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

class NewTPeriphery
{
public:
	NewTPeriphery(address_t  start, address_t size);
	virtual ~NewTPeriphery();
	virtual const Register& get(address_t addr) = 0;
	virtual void      set(address_t addr, const Register& reg) = 0;
	virtual address_t size(void) const { return size_;}
	virtual address_t start(void) const { return start_;}

	friend istream& operator >> (istream& is,       NewTPeriphery& opj);
	friend ostream& operator << (ostream& os, const NewTPeriphery& obj);

protected:
	static const char* ifmt_;
	static const char* ofmt_;

private:
	address_t size_;
	address_t start_;

};

} /* namespace NEWT */

#endif /* NEWTPERIPHERY_H_ */
