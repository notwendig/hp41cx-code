/**
 * @file
 * @brief 56-Bit-Register und Ziffernzugriffe.
 * @ingroup core
 */
#include "register.h"

#include <climits>
#include <cassert>

namespace NEWT {

using namespace std;

// 14 nibble
const regvalue_t Register::MAX_REG = 0xFFFFFFFFFFFFFFULL;


/*!
Register::Register()
\brief	Default zero preset Register constructor
*/
Register::Register()
	:data_(0)
{};

/*!
Register::Register(regvalue_t val)
\brief Register constructor and initializer.

Construct an Object Register and initializes its value to the <em>val</em>
*/
Register::Register(regvalue_t val)
	:data_(val & MAX_REG)
{
}

/*!
Register::Register(const Register &rh)
\brief Register copy constructor. Constructs a copy of the given Register object.
\param rh A reference to the Register object to be copied.
Construct an copy of an Register object.
*/
Register::Register(const Register &rh)
	:data_(rh.data_)
{
}

/*!
Register::~Register()
\brief Destructor
*/
Register::~Register(){}


const Register& Register::operator = (const Register &rh)
{
	data_ = rh;
	return *this;
}

regvalue_t Register::fmsk( unsigned first, unsigned last) const
{
	assert(first < REG_SIZE && last < REG_SIZE );
	if( last < first)
		last = REG_SIZE-1;
	return (MAX_REG << (first << 2)) & (MAX_REG >> ((REG_SIZE-last-1) << 2));
}

digit Register::get(unsigned idx) const
{
	assert ( idx < REG_SIZE);

	return data_ >> (idx << 2) & 0xF;
}

regvalue_t Register::get(unsigned first, unsigned last) const
{
	regvalue_t msk = fmsk(first, last);
	return (data_ & msk) >> (first << 2);
}

void   Register::set(unsigned idx, digit val)
{
	assert ( idx < REG_SIZE);
	data_ &= ~(0xFLL << (idx << 2));
	data_ |= (val & 0xFLL) << (idx << 2);
}
void Register::set(unsigned first, unsigned last, regvalue_t val)
{
	return set(first, last, Register(val << (first << 2)));
}

void Register::set(unsigned first, unsigned last, const Register& d)
{
	regvalue_t msk = fmsk(first, last);
	data_ = MAX_REG &((data_ & ~msk) | (d & msk));
}


ostream& operator << (ostream &os, const Register& d)
{
	os << noshowbase << "0x" << hex << setw(14) << setfill('0') << (regvalue_t) d ;
	return os;
}

istream& operator >> (istream &is,       Register& d)
{
	regvalue_t val = 0;
	is >> hex >> showbase >> val;
	if(is)
		d = val;
	return is;
}
} // namespace NEWT
