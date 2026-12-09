/**
 * @file
 * @brief Regressionstests und Testhilfen: isa tests.
 * @ingroup tests
 */
#include "test_support.h"
#include <QtTest/QtTest>
#include <random>
using namespace TestSupport;

class Peripheral : public NewTPeriphery
{
public:
	Peripheral() : NewTPeriphery(0xFB,1) {}
	Register value;
	address_t address = 0;
	unsigned flags = 0, instructions = 0;
	bool selected = false;
	const Register& get(address_t addr) override { address = addr; return value; }
	void set(address_t addr, const Register &data) override { address = addr; value = data; }
	pstatus_t st(bool active) const override
	{
		const_cast<Peripheral*>(this)->selected = active;
		return pstatus_t(flags);
	}
	bool ropc(bool &end, unsigned, Register &reg) override
	{
		reg = ++instructions; end = instructions == 2; return true;
	}
};

class IsaTests : public QObject
{
	Q_OBJECT
private slots:
	void malformedCoreStates_data()
	{
		QTest::addColumn<QString>("body");
		for(const char *body : {"cy 2","rg 10 0","rg 0 10","ba 8","st 4000","sp 4 0 0 0 0",
			"fo 100","pt x","px 14","qx 14","ra xyz","rm xyz","rn xyz","rb xyz","rc xyz",
			"sp 0 10000 0 0 0","cy nope","unknown 1","px","rg 1"})
			QTest::addRow("%s",body) << QString(body);
	}
	void malformedCoreStates()
	{
		QFETCH(QString,body); Core core; core.a_=NutRegister(0x1234); auto before=state(core);
		std::istringstream input(body.toStdString()+"\nEND\n"); input >> core;
		QVERIFY2(input.fail(),qPrintable(body)); QCOMPARE(state(core),before);
	}
	void allFieldSelections()
	{
		for(unsigned p = 0; p < 14; ++p) for(unsigned q = 0; q < 14; ++q)
			for(unsigned selected = 0; selected < 2; ++selected)
			{
				Core core; core.p(p); core.q(q); core.process(opcode(selected ? 0xE0 : 0xA0));
				unsigned pointer = selected ? q : p;
				unsigned starts[] = {pointer,0,0,0,p,2,3,13};
				unsigned ends[] = {pointer,2,pointer,13,p > q ? 13 : q,2,12,13};
				for(unsigned field = 0; field < 8; ++field)
				{
					QCOMPARE(core.first(opcode(field << 2)), starts[field]);
					QCOMPARE(core.last(opcode(field << 2)), ends[field]);
				}
			}
	}
	void arithmetic_data()
	{
		QTest::addColumn<unsigned>("instruction"); QTest::addColumn<unsigned>("field");
		QTest::addColumn<unsigned>("base"); QTest::addColumn<unsigned>("selection");
		for(unsigned instruction = 0; instruction < 32; ++instruction)
			for(unsigned field = 0; field < 8; ++field)
				for(unsigned base : {10U,16U})
					for(unsigned selection = 0; selection < 4; ++selection)
						QTest::addRow("op%02u-field%u-base%u-pointer%u",instruction,field,base,selection)
							<< instruction << field << base << selection;
	}
	void arithmetic()
	{
		QFETCH(unsigned,instruction); QFETCH(unsigned,field); QFETCH(unsigned,base); QFETCH(unsigned,selection);
		std::mt19937_64 random(0x41C);
		for(unsigned sample = 0; sample < 8; ++sample)
		{
			Core core;
			unsigned p[] = {0,13,4,10}, q[] = {13,0,10,4};
			core.p(p[selection]); core.q(q[selection]);
			core.process(opcode(selection & 1 ? 0xE0 : 0xA0)); core.numbase_ = base;
			unsigned pointer = selection & 1 ? q[selection] : p[selection];
			unsigned starts[] = {pointer,0,0,0,p[selection],2,3,13};
			unsigned ends[] = {pointer,2,pointer,13,p[selection] > q[selection] ? 13 : q[selection],2,12,13};
			unsigned first = starts[field], last = ends[field], count = last-first+1;
			uint64_t fullModulus = power(base,14), modulus = power(base,count);
			uint64_t a = sample == 0 ? 0 : sample == 1 ? fullModulus-1 : random()%fullModulus;
			uint64_t b = sample == 0 ? 0 : sample == 2 ? fullModulus-1 : random()%fullModulus;
			uint64_t c = sample == 0 ? 0 : sample == 3 ? fullModulus-1 : random()%fullModulus;
			regvalue_t av = encode(a,14,base), bv = encode(b,14,base), cv = encode(c,14,base);
			core.a_ = NutRegister(av); core.b_ = NutRegister(bv); core.c_ = NutRegister(cv);
			uint64_t af = decode(av,first,last,base), bf = decode(bv,first,last,base), cf = decode(cv,first,last,base);
			bool carry = false;
			auto assign = [&](regvalue_t &target, uint64_t value)
			{ target = replace(target,value%modulus,first,last,base); };
			auto add = [&](regvalue_t &target, uint64_t x, uint64_t y)
			{ carry = x+y >= modulus; assign(target,x+y); };
			auto subtract = [&](regvalue_t &target, uint64_t x, uint64_t y)
			{ carry = x < y; assign(target,x+modulus-y); };
			switch(instruction)
			{
			case 0: assign(av,0); break; case 1: assign(bv,0); break; case 2: assign(cv,0); break;
			case 3: assign(av,bf); assign(bv,af); break;
			case 4: assign(bv,af); break;
			case 5: assign(av,cf); assign(cv,af); break;
			case 6: assign(cv,bf); break;
			case 7: assign(bv,cf); assign(cv,bf); break;
			case 8: assign(av,cf); break; case 9: add(av,af,bf); break;
			case 10: add(av,af,cf); break; case 11: add(av,af,1); break;
			case 12: subtract(av,af,bf); break; case 13: subtract(av,af,1); break;
			case 14: subtract(av,af,cf); break; case 15: add(cv,cf,cf); break;
			case 16: add(cv,af,cf); break; case 17: add(cv,cf,1); break;
			case 18: subtract(cv,af,cf); break; case 19: subtract(cv,cf,1); break;
			case 20: subtract(cv,0,cf); break; case 21: subtract(cv,0,cf+1); break;
			case 22: carry = bf != 0; break; case 23: carry = cf != 0; break;
			case 24: carry = af < cf; break; case 25: carry = af < bf; break;
			case 26: carry = af != 0; break; case 27: carry = af != cf; break;
			case 28: assign(av,af/base); break; case 29: assign(bv,bf/base); break;
			case 30: assign(cv,cf/base); break; case 31: assign(av,af*base); break;
			}
			unsigned encoding = (instruction << 5) | (field << 2) | 2;
			core.carry_ = sample & 1; core.process(opcode(encoding));
			QCOMPARE(regvalue_t(core.a_),av); QCOMPARE(regvalue_t(core.b_),bv);
			QCOMPARE(regvalue_t(core.c_),cv); QCOMPARE(bool(core.carry_),carry);
		}
	}
	void relativeBranches()
	{
		for(unsigned start : {0U,0x1000U,0xFFFFU})
			for(int offset = -64; offset <= 63; ++offset)
				for(unsigned condition = 0; condition < 2; ++condition)
					for(unsigned carry = 0; carry < 2; ++carry)
					{
						Core core; core.pc_ = start; core.carry_ = carry;
						core.put(start, ((offset & 127) << 3) | (condition << 2) | 3);
						core.step();
						QCOMPARE(core.pc(), address_t(carry == condition ? start + offset : start + 1));
						QCOMPARE(core.mcycles_,1ULL); QCOMPARE(core.carry_,0);
					}
	}
	void longBranchesAndStack()
	{
		for(unsigned target : {0U,0x1234U,0xFFFFU})
			for(unsigned kind = 0; kind < 4; ++kind)
				for(unsigned carry = 0; carry < 2; ++carry)
					for(bool installed : {false,true})
					{
						Core core; core.pc_ = 0x100; core.carry_ = carry;
						core.put(0x100, ((target & 255) << 2) | 1);
						core.put(0x101, ((target >> 8) << 2) | kind);
						if(installed) core.put(target,0x10);
						core.step();
						bool taken = (kind & 1) == carry, call = kind < 2;
						QCOMPARE(core.pc(),address_t(taken && (!call || installed) ? target : 0x102));
						QCOMPARE(core.apop(), address_t(taken && call && installed ? 0x102 : 0));
						QCOMPARE(core.mcycles_,2ULL);
					}
		Core stack;
		for(unsigned i = 1; i <= 8; ++i) stack.apush(i);
		for(unsigned i = 8; i >= 5; --i) QCOMPARE(stack.apop(),address_t(i));
		QCOMPARE(stack.apop(),address_t(0));
		for(unsigned kind : {0x360U,0x3A0U,0x3E0U}) for(unsigned carry = 0; carry < 2; ++carry)
		{
			Core core; core.pc_ = 0x100; core.carry_ = carry; core.apush(0x4321);
			core.process(opcode(kind));
			QCOMPARE(core.pc(),address_t(kind == 0x3E0 || (kind == 0x360 ? carry : !carry) ? 0x4321 : 0x100));
		}
	}
	void pointerStatusAndTransfers()
	{
		const unsigned rows[] = {14,12,8,0,1,2,5,10,4,9,3,6,13,11};
		for(unsigned digit = 0; digit < 14; ++digit)
		{
			Core core; core.process(opcode((rows[digit] << 6) | 0x1C));
			QCOMPARE(core.pt(),digit);
			core.process(opcode((rows[digit] << 6) | 0x14)); QCOMPARE(core.carry_,1);
			core.process(opcode(0x3DC)); QCOMPARE(core.pt(),(digit+1)%14);
			core.process(opcode(0x3D4)); QCOMPARE(core.pt(),digit);
			core.process(opcode((rows[digit] << 6) | 8)); QCOMPARE(core.st_,1 << digit);
			core.process(opcode((rows[digit] << 6) | 12)); QCOMPARE(core.carry_,1);
			core.process(opcode((rows[digit] << 6) | 4)); QCOMPARE(core.st_,0);
			core.process(opcode((rows[digit] << 6) | 12)); QCOMPARE(core.carry_,0);
			core.c_ = NutRegister(0x123456789ABCDE);
			core.process(opcode(0x58)); QCOMPARE(core.g_[0],core.c_.get(digit));
			QCOMPARE(core.g_[1],digit == 13 ? 0 : core.c_.get(digit+1));
			core.g_[0] = 5; core.g_[1] = 6;
			core.process(opcode(0x98)); QCOMPARE(core.c_.get(digit),5);
			if(digit != 13) QCOMPARE(core.c_.get(digit+1),6);
			core.process(opcode(0xD8)); QCOMPARE(core.g_[0],5);
			core.c_ = NutRegister(0x123456789ABCDE);
			core.process(opcode((rows[digit] << 6) | 0x3C));
			uint64_t expected = 0;
			for(unsigned i = 0; i < 14; ++i)
				expected |= ((0x123456789ABCDEULL >> (4*((i+digit)%14))) & 15) << (4*i);
			QCOMPARE(regvalue_t(core.c_),expected);
		}
		for(auto pair : {std::pair{0x158U,0x198U},std::pair{0x70U,0xB0U}})
		{
			Core core; core.c_ = NutRegister(0x123456789ABCDE); core.process(opcode(pair.first));
			core.c_.clr(); core.process(opcode(pair.second));
			QCOMPARE(regvalue_t(core.c_),0x123456789ABCDEULL);
		}
		Core core; core.st_ = 0x12AB; core.process(opcode(0x258)); QCOMPARE(core.fo_,0xAB);
		core.fo_ = 0xCD; core.process(opcode(0x298)); QCOMPARE(core.st_,0x12CD);
		core.fo_ = 0xEF; core.process(opcode(0x2D8)); QCOMPARE(core.st_,0x12EF); QCOMPARE(core.fo_,0xCD);
		core.c_ = NutRegister(0x123456789ABC01); core.process(opcode(0x358)); QCOMPARE(core.st_,0x1201);
		core.c_.clr(); core.process(opcode(0x398)); QCOMPARE(core.c_.get(0,1),1ULL);
		core.c_.set(0,1,0x34ULL); core.process(opcode(0x3D8));
		QCOMPARE(core.st_,0x1234); QCOMPARE(core.c_.get(0,1),1ULL);
		core.process(opcode(0x3C4)); QCOMPARE(core.st_,0x1200);
	}
	void memoryAndPeripheralBus()
	{
		Core core; Peripheral peripheral;
		core.dev_[0xFB] = &peripheral;
		core.c_ = NutRegister(0x40); core.process(opcode(0x270)); QCOMPARE(core.reg_addr_,0x40);
		for(unsigned index = 0; index < 16; ++index)
		{
			core.ram_[0x40+index] = 0;
			core.c_ = NutRegister(0x1230+index); core.process(opcode((index << 6)|0x28));
			QCOMPARE(regvalue_t(core.ram_[0x40+index]),0x1230ULL+index);
			core.c_.clr(); core.process(opcode(index ? (index << 6)|0x38 : 0x38));
			QCOMPARE(regvalue_t(core.c_),0x1230ULL+index);
		}
		core.c_ = NutRegister(0xFB); core.process(opcode(0x3F0)); QCOMPARE(core.device_,&peripheral);
		core.reg_addr_ = 0x999; core.c_ = NutRegister(0xABC); core.process(opcode(0x2F0));
		QCOMPARE(peripheral.address,address_t(0x10)); QCOMPARE(regvalue_t(peripheral.value),0xABCULL);
		peripheral.value = 0xDEF; core.process(opcode(0x38)); QCOMPARE(regvalue_t(core.c_),0xDEFULL);
		core.process(opcode(0xE8)); QCOMPARE(peripheral.address,address_t(3));
		core.process(opcode(0xF8)); QCOMPARE(peripheral.address,address_t(3));
		for(unsigned bit = 0; bit < 14; ++bit)
		{
			const unsigned rows[] = {14,12,8,0,1,2,5,10,4,9,3,6,13,11};
			peripheral.flags = 1 << bit;
			core.process(opcode((rows[bit] << 6)|0x2C)); QCOMPARE(core.carry_,1);
			QVERIFY(peripheral.selected);
		}
		core.c_ = NutRegister(0xFFF); core.process(opcode(0x270)); QVERIFY(!core.device_);
		core.c_ = NutRegister(0x123); core.process(opcode(0x38)); QCOMPARE(regvalue_t(core.c_),0x123ULL);
		// A selected peripheral controls instructions until it sets endctrl.
		core.pc_ = 0x100; core.dev_[1] = &peripheral; core.process(opcode(0x64));
		core.process(opcode(0)); QCOMPARE(regvalue_t(core.c_),1ULL); QCOMPARE(core.carry_,1);
		core.process(opcode(0)); QCOMPARE(regvalue_t(core.c_),2ULL);
		core.process(opcode(0)); QCOMPARE(core.carry_,0); QCOMPARE(peripheral.instructions,2U);
	}
	void romImmediateBanksAndDisassembly()
	{
		Core core;
		for(unsigned bank = 0; bank < 4; ++bank) for(unsigned page = 0; page < 16; ++page)
		{
			unsigned value = 1 + bank*16 + page;
			core.put(page*4096+4095,value,NewT::bank_t(bank));
			QCOMPARE(unsigned(core.rom(NewT::bank_t(bank),page*4096+4095)),value);
		}
		for(auto pair : {std::pair{0x100U,0U},std::pair{0x180U,1U},std::pair{0x140U,2U},std::pair{0x1C0U,3U}})
		{ core.process(opcode(pair.first)); QCOMPARE(unsigned(core.bank_),pair.second); }
		core.bank_ = NewT::Bank1; core.pc_ = 0xFFF; core.put(0xFFF,0x130); core.put(0x1000,0x3AB);
		core.c_ = NutRegister(0x123456789ABCDE); core.step();
		QCOMPARE(core.c_.get(0,2),0x3ABULL); QCOMPARE(core.pc(),address_t(0x1001));
		core.c_.set(3,6,0x1000ULL); core.process(opcode(0x330)); QCOMPARE(core.c_.get(0,2),0x3ABULL);
		for(unsigned word = 0; word < 1024; ++word)
		{
			Core decoded; decoded.put(0,word); decoded.put(1,0x123);
			address_t pc = 0;
			QString text = QString::fromStdString(decoded.disassemble(NewT::Bank1,pc));
			QVERIFY(!text.isEmpty());
			QCOMPARE(pc,address_t((word&3)==1 || word==0x130 || word==0x60 ? 2 : 1));
		}
		for(auto golden : {std::pair{0U,"NOP"},std::pair{0x60U,"POWOFF"},std::pair{0x130U,"LDI"},std::pair{0x3E0U,"RTN"}})
		{
			core.put(0,golden.first); address_t pc = 0;
			QVERIFY(QString::fromStdString(core.disassemble(NewT::Bank1,pc)).contains(golden.second));
		}
	}
	void everyOpcodeExecutes()
	{
		for(unsigned word = 0; word < 1024; ++word)
			for(unsigned carry = 0; carry < 2; ++carry)
			{
				Core core; core.pc_ = 0x100; core.carry_ = carry;
				core.a_ = NutRegister(0x12345678901234); core.b_ = NutRegister(0x11111111111111);
				core.c_ = NutRegister(0x22222222222222); core.put(0x100,word); core.put(0x101,3);
				core.step();
				QVERIFY(core.pt() < 14); QVERIFY(core.numbase_ == 10 || core.numbase_ == 16);
				QVERIFY(core.mcycles_ >= 1 && core.mcycles_ <= 2);
				QVERIFY(regvalue_t(core.a_) <= Register::MAX_REG);
			}
		Core core;
		for(unsigned code : {0x220U,0x230U,0x3C8U,0x3CCU,0x2E0U,0x320U,0x60U}) core.process(opcode(code));
		for(unsigned count : core.hooks) QCOMPARE(count,1U);
		std::ostringstream dump; core.dumpnut(dump); QVERIFY(dump.str().find("pc=") != std::string::npos);
	}
};
QTEST_GUILESS_MAIN(IsaTests)
#include "isa_tests.moc"
