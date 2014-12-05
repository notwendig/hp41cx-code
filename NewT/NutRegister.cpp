/*
 * NutRegister.cpp
 *
 *  Created on: 12.09.2014
 *      Author: juergen
 */

#include "NutRegister.h"
#include <cassert>

namespace NEWT {


/*!
 * NutRegister Default constructor
 * Initialized register value to zero.
 */
NutRegister::NutRegister()
:Register(0)
{}

/*!
 * NutRegister presetting constructor
 * Initialized register to the given value.
 */
NutRegister::NutRegister(regvalue_t val)
	:Register(val)
{}

/*!
 * NutRegister presetting constructor
 * Initialized register to the given value.
 */
NutRegister::NutRegister(const Register& val)
	:Register(val)
{}

/*!
 * NutRegister destructor
 */
NutRegister::~NutRegister()
{}

/*!
 * Exchanges the digits between (inclusive) first and last.
 */
const NutRegister& NutRegister::swap(unsigned first, unsigned last, NutRegister &rh)
{
	assert(first < REG_SIZE && last < REG_SIZE);
	if( last < first) last = REG_SIZE-1;

	regvalue_t tmp = rh.get(first,last);
	rh.set(first,last,get(first,last));
	set(first,last,tmp);
	return *this;
}

/*!
 * Exchanges all digits.
 */
const NutRegister& NutRegister::swap(NutRegister &rh)
{
	return swap(0, REG_SIZE-1, rh);
}

/*!
 * addition with carry of all digits from (including) \e first to \e last
 *
 */
//digit NutRegister::adc(unsigned first, unsigned last, regvalue_t val, uint8_t carry, uint8_t base)
//{
//	return adc(first, last, Register(val<<(first << 2)), carry, base);
//}

digit NutRegister::adc(unsigned first, unsigned last, const Register& rh, uint8_t carry, uint8_t base)
{
	for(unsigned i = first; i <= last; i++)
	{
		int acc = get(i) + rh.get(i) +carry;
		carry = acc >= base ? 1:0;
		if(carry)
			acc -= base;
		set(i, acc);
	}
	return carry;
}


digit NutRegister::sbc(unsigned first, unsigned last, const Register& rh, uint8_t carry, uint8_t base)
{
	for(unsigned i = first; i <= last; i++)
	{
		int acc = get(i) - rh.get(i) - carry;
		carry = acc < 0 ? 1:0;
		set(i, carry? base + acc : acc);
	}
	return carry;
}

digit NutRegister::xsbc(unsigned first, unsigned last, Register& rh, uint8_t carry, uint8_t base)
{
	for(unsigned i = first; i <= last; i++)
	{
		int acc = (rh.get(i) - get(i)) - carry;
		carry = acc < 0 ? 1:0;
		set(i, carry? acc + base : acc);
	}
	return carry;
}


digit NutRegister::equal(unsigned first, unsigned last, const Register& rh)
{
	for(unsigned i= first; i <= last; i++)
		if(get(i) != rh.get(i))
			return 1;
	return 0;
}

digit NutRegister::equal(unsigned first, unsigned last, regvalue_t rh)
{
	for(unsigned i= first; i <= last; i++, rh >>= 4)
		if(get(i) != (rh & 0xF))
			return 1;
	return 0;
}

digit NutRegister::less(unsigned first, unsigned last, const Register& rh)
{
	return get(first,last) < rh.get(first,last);
}

digit NutRegister::less(unsigned first, unsigned last, regvalue_t rh)
{
	return get(first,last) < rh;
}

const NutRegister& NutRegister::ored(unsigned first, unsigned last, const Register& rh)
{
	for(unsigned i= first; i <= last; i++)
		set(i, get(i) | rh.get(i));
	return *this;
}

const NutRegister& NutRegister::anded(unsigned first, unsigned last, const Register& rh)
{
	for(unsigned i= first; i <= last; i++)
		set(i,get(i) & rh.get(i));
	return *this;
}

const NutRegister& NutRegister::sr(unsigned first, unsigned last)
{
	unsigned i;
	for( i=first ; i < last; i++)
	   set(i, get(i+1));
	set(i, 0);
	return *this;
}

const NutRegister& NutRegister::sl(unsigned first, unsigned last)
{
	unsigned i;
	for( i=last ; i > first; i--)
	   set(i, get(i-1));
	set(i, 0);
	return *this;
}


} /* namespace NEWT */
