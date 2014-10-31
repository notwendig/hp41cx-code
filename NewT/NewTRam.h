/*
 * NewTRam.h
 *
 *  Created on: 18.10.2014
 *      Author: juergen
 */

#ifndef NEWTRAM_H_
#define NEWTRAM_H_

#include <stdexcept>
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
	virtual void      set(address_t addr, const Register& reg);
	friend ostream& operator << (ostream& os, const NewTRam& ram)
	{
		int n = 0;
		os << "<RAM " << *(NewTPeriphery*)&ram << " >" << endl;
		for_each(
			ram.data_.begin(),
			ram.data_.end(),
			[&os,&n](Register r)
			{
			if((regvalue_t) r)
			  os << "\t<CELL offset=\"" << dec << setw(5) << setfill(' ') << n << "\"> "
				 << r << " </CELL>" << endl;
			n++;
			}
		);
		os << " </RAM>" << endl;
		return os;
	}

protected:
private:
	std::deque<Register>  data_;
};

} /* namespace NEWT */

#endif /* NEWTRAM_H_ */
