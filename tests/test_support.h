/**
 * @file
 * @brief Regressionstests und Testhilfen: test support.
 * @ingroup tests
 */
#pragma once
#include "NewTCore.h"
#include <array>
#include <sstream>

namespace TestSupport {
using namespace NEWT;

template<class T> std::string state(const T &object)
{
	std::ostringstream output; output << object; return output.str();
}

class Core : public NewT
{
public:
	using NewT::a_; using NewT::b_; using NewT::c_; using NewT::m_; using NewT::n_;
	using NewT::g_; using NewT::st_; using NewT::fo_; using NewT::carry_;
	using NewT::pc_; using NewT::bank_; using NewT::numbase_; using NewT::mcycles_;
	using NewT::p; using NewT::q; using NewT::pt; using NewT::first; using NewT::last;
	using NewT::rom; using NewT::rom_; using NewT::ram_; using NewT::dev_;
	using NewT::device_; using NewT::reg_addr_; using NewT::apush; using NewT::apop;
	std::array<unsigned, 7> hooks{};
	void put(address_t address, unsigned code, bank_t bank = Bank1)
	{
		rom_[address / PAGESIZE][bank][address % PAGESIZE] = opcode(code);
	}
private:
	bool op_C_equ_KEYS(const opcode&) override { ++hooks[0]; return false; }
	bool op_GOKEYS(const opcode&) override { ++hooks[1]; return false; }
	bool op_RSTKB(const opcode&) override { ++hooks[2]; return false; }
	bool op_CHKKB(const opcode&) override { ++hooks[3]; return true; }
	bool op_DISOFF(const opcode&) override { ++hooks[4]; return false; }
	bool op_DISTOG(const opcode&) override { ++hooks[5]; return false; }
	bool op_POWOFF(const opcode&) override { ++hooks[6]; ++pc_; ++mcycles_; return false; }
};

// Whole-field integer model; production arithmetic operates one nibble at a time.
inline uint64_t power(unsigned base, unsigned digits)
{
	uint64_t value = 1;
	while(digits--) value *= base;
	return value;
}
inline uint64_t decode(regvalue_t value, unsigned first, unsigned last, unsigned base)
{
	uint64_t result = 0;
	for(int i = int(last); i >= int(first); --i)
		result = result * base + ((value >> (4 * i)) & 15);
	return result;
}
inline regvalue_t encode(uint64_t value, unsigned digits, unsigned base)
{
	regvalue_t result = 0;
	for(unsigned i = 0; i < digits; ++i, value /= base)
		result |= (value % base) << (4 * i);
	return result;
}
inline regvalue_t mask(unsigned first, unsigned last)
{
	return ((uint64_t(1) << (4 * (last - first + 1))) - 1) << (4 * first);
}
inline regvalue_t replace(regvalue_t original, uint64_t field,
	unsigned first, unsigned last, unsigned base = 16)
{
	return (original & ~mask(first, last)) |
		(encode(field, last - first + 1, base) << (4 * first));
}
}
