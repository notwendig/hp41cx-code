/*
 * NutRegister.h
 *
 *  Created on: 12.09.2014
 *      Author: juergen
 */

#ifndef NUTREGISTER_H_
#define NUTREGISTER_H_

#include "register.h"

namespace NEWT {

class NutRegister : public Register
{
public:
	NutRegister();
	NutRegister(regvalue_t val);
	NutRegister(const Register& val);
	virtual ~NutRegister();

	const NutRegister& swap(unsigned first, unsigned last, NutRegister &rh);
	const NutRegister& swap(NutRegister &rh);

	digit adc(unsigned first, unsigned last, const Register& rh, uint8_t base, int carry=0);
	digit sbc(unsigned first, unsigned last, const Register& rh, uint8_t base, int carry=0);

	const NutRegister& ored(unsigned first, unsigned last, const Register& rh);
	const NutRegister& anded(unsigned first, unsigned last, const Register& rh);

	const NutRegister& sr(unsigned first, unsigned last);
	const NutRegister& sl(unsigned first, unsigned last);
};

} /* namespace NEWT */

#endif /* NUTREGISTER_H_ */
