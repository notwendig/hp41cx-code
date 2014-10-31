/*
 * NewTRom.h
 *
 *  Created on: 18.10.2014
 *      Author: juergen
 */

#ifndef NEWTROM_H_
#define NEWTROM_H_

#include <stdexcept>
#include <deque>

#include "register.h"

namespace NEWT
{

#define DEF_BANKS 		 2
#define DEF_PAGES 		16
#define DEF_PAGE_SIZE 4096

#define MAX_ROM 65536


typedef uint16_t romdata_t;	// 10 bit

class NewTRom
{
public:
	NewTRom(address_t size);
	virtual ~NewTRom();
	romdata_t operator [] (address_t addr) throw(std::out_of_range);
	void setRom(address_t addr, romdata_t data) throw(std::out_of_range);
protected:
private:
	std::deque<romdata_t>  data_;
};

} /* namespace NEWT */

#endif /* NEWTROM_H_ */
