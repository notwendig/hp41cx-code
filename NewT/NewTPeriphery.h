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

class NewTPeriphery
{
public:
	NewTPeriphery(address_t  start, address_t size);
	virtual ~NewTPeriphery();
	virtual const Register& get(address_t addr) = 0;
	virtual void      set(address_t addr, const Register& reg) = 0;
	virtual address_t size(void) const { return size_;}
	virtual address_t start(void) const { return start_;}
	friend std::ostream& operator << (std::ostream& os, const NewTPeriphery& obj)
	{
		os << "addr=\"0x" << std::hex << std::setw(4) << std::setfill('0') << obj.start_
		   << "\", size=\"" << std::dec << obj.size_ << "\"";
		return os;
	}

protected:
private:
	address_t size_;
	address_t start_;

};

} /* namespace NEWT */

#endif /* NEWTPERIPHERY_H_ */
