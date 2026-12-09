/**
 * @file
 * @brief Regressionstests und Testhilfen: core tests.
 * @ingroup tests
 */
#include "NewTCore.h"
#include "NewTPhineas.h"
#include <chrono>
#include <sstream>
#include <stdexcept>
#include <thread>

using namespace NEWT;

static void check(bool result, const char *message)
{
	if(!result) throw std::runtime_error(message);
}

class Core : public NewT
{
public:
	using NewT::a_;
	using NewT::c_;
	using NewT::p;
	using NewT::q;
	using NewT::first;
	using NewT::last;
	using NewT::rom;
	using NewT::rom_;
	using NewT::dev_;
	using NewT::device_;
	void selectQ() { process(opcode(0xE0)); }
	void seed()
	{
		a_ = NutRegister(0x123456789ABCDE);
		c_ = NutRegister(0xFEDCBA98765432);
		g_[0] = 0xA; g_[1] = 0xF; st_ = 0x1234; fo_ = 0xAB;
		p(12); q(13); stacktop_ = 2;
		stack_[0] = 0x1234; stack_[1] = 0xABCD;
	}
private:
	bool op_C_equ_KEYS(const opcode&) override { return false; }
	bool op_GOKEYS(const opcode&) override { return false; }
	bool op_RSTKB(const opcode&) override { return false; }
	bool op_CHKKB(const opcode&) override { return false; }
	bool op_DISOFF(const opcode&) override { return false; }
	bool op_DISTOG(const opcode&) override { return false; }
	bool op_POWOFF(const opcode&) override { return false; }
};

class Peripheral : public NewTPeriphery
{
public:
	Peripheral() : NewTPeriphery(0xFB, 1) {}
	const Register& get(address_t) override { return value; }
	void set(address_t, const Register&) override {}
	pstatus_t st(bool selected) const override
	{
		return static_cast<pstatus_t>(selected ? 1 << 13 : 0);
	}
	Register value;
};

class Timer : public NewTPhineas
{
public:
	Timer() : NewTPhineas(0xFB, 1) {}
	using NewTPhineas::bin2bcd;
	using NewTPhineas::addbcd;
};

int main()
{
	try
	{
		Register reg;
		reg = ~regvalue_t(0);
		check(reg == Register::MAX_REG, "register assignment exceeds 14 digits");
		std::istringstream badRegister("invalid");
		badRegister >> reg;
		check(badRegister.fail() && reg == Register::MAX_REG, "failed extraction changes register");
		std::istringstream badOpcode("400");
		opcode op(0x123); badOpcode >> op;
		check(badOpcode.fail() && unsigned(op) == 0x123, "oversized opcode accepted");

		Core source, restored;
		source.seed();
		std::ostringstream saved; saved << source;
		std::istringstream input(saved.str()); input >> restored;
		std::ostringstream actual; actual << restored;
		check(bool(input) && actual.str() == saved.str(), "core state round trip differs");
		std::istringstream invalid("px 14\nEND\n"); invalid >> restored;
		check(invalid.fail() && restored.p() == 12, "invalid pointer accepted");
		std::istringstream truncated("px 1\n"); truncated >> restored;
		check(truncated.fail() && restored.p() == 12, "incomplete state accepted");
		source.selectQ(); source.p(2); source.q(9);
		check(source.last(opcode(WPT << 2)) == 9, "WPT ignores selected Q pointer");
		check(Core::Page5 == 5 && Core::MAX_PAGE == 16, "ROM page numbering is shifted");
		source.rom_[Core::Page15][Core::Bank1][0xFFF] = opcode(0x123);
		check(unsigned(source.rom(Core::Bank1, 0xFFFF)) == 0x123, "last ROM page inaccessible");

		Peripheral first, second;
		source.dev_[0xFB] = &first; source.device_ = &second;
		source.process(opcode((11 << 6) | (11 << 2))); // ?F13=1
		std::ostringstream unselected; unselected << source;
		check(unselected.str().find("cy 0") == 0, "unselected peripheral reports selected alarm");
		source.device_ = &first;
		source.process(opcode((11 << 6) | (11 << 2)));
		std::ostringstream selected; selected << source;
		check(selected.str().find("cy 1") == 0, "status flag uses wrong bit mapping");
		for(unsigned row = 0; row < 15; ++row)
			if(row != 7) source.process(opcode((row << 6) | (11 << 2)));

		std::ostringstream peripheral; peripheral << first;
		check(peripheral.str() == "addr=0x00fb, size=1", "peripheral serialization fails in release");
		Timer timer;
		check(timer.addbcd(0x9999, 1, 4) == 0, "BCD overflow is incorrect");
		check(timer.bin2bcd(123456789012345ULL) == 0x23456789012345ULL, "BCD conversion exceeds width");
		std::ostringstream state;
		state << "addr=0x00fb, size=1\ncl 0 0\nst 40\ntm " << std::hex
			<< (time(nullptr) - 2) << "\nEND\n";
		std::istringstream oldState(state.str()); oldState >> timer;
		check(bool(oldState) && regvalue_t(timer.get(0)) >= 0x200, "elapsed timer seconds are not centiseconds");
		std::istringstream badTimer("addr=0x00fb, size=1\nsl ff\nEND\n");
		badTimer >> timer;
		check(badTimer.fail(), "invalid timer selection accepted");
		// Setting accuracy must retain the clock rate instead of accelerating it tenfold.
		timer.set(0xE, Register(0)); timer.set(3, Register(0x10));
		timer.set(0, Register(0)); timer.set(0xD, Register(0));
		std::this_thread::sleep_for(std::chrono::milliseconds(120));
		std::ostringstream tickState; tickState << timer;
		std::istringstream tickInput(tickState.str());
		std::string line;
		regvalue_t clockB = 0;
		while(std::getline(tickInput, line))
			if(line.rfind("cl ", 0) == 0)
			{
				std::istringstream clocks(line.substr(3));
				regvalue_t clockA; clocks >> std::hex >> clockA >> clockB;
			}
		check(clockB >= 0x5 && clockB < 0x60, "timer accuracy changed time units");
		for(int i = 0; i < 20; ++i) { Timer shortLived; }
		std::cout << "Core regression tests passed\n";
		return 0;
	}
	catch(const std::exception& error)
	{
		std::cerr << error.what() << '\n';
		return 1;
	}
}
