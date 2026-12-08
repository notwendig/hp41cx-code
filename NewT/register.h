#ifndef REGISTER_H
#define REGISTER_H

#include <stdint.h>
#include <cstring>
#include <iostream>
#include <iomanip>
#include <ios>

namespace NEWT {

using namespace std;

const int REG_SIZE    =14;

typedef uint8_t digit;
typedef uint64_t regvalue_t;	// all in one
typedef uint16_t address_t;

class Register
{
public:
	Register();
	explicit Register(regvalue_t val);
	Register(const Register &rh);
	virtual ~Register();

	void   	   		set(unsigned idx, digit val);
	void   	   		set(unsigned first, unsigned last, regvalue_t val);
	void   	   		set(unsigned first, unsigned last, const Register&d);
	regvalue_t 		operator = (regvalue_t val) {return data_ = val & MAX_REG;}
	const Register& operator = (const Register &rh);

	digit      		get(unsigned idx) const;
	regvalue_t 		get(unsigned first, unsigned last)const;
	operator   		regvalue_t() const { return data_;}

	void clr(void) { data_ = 0;}

	friend ostream& operator << (ostream &os, const Register& d);
	friend istream& operator >> (istream &is,       Register& d);
	static const regvalue_t MAX_REG;
protected:
	regvalue_t fmsk( unsigned first, unsigned last) const;

private:
	regvalue_t data_;
};


} // namespace NEWT

#endif // REGISTER_H
