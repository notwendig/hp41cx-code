/**
 * @file
 * @brief Regressionstests und Testhilfen: register tests.
 * @ingroup tests
 */
#include "test_support.h"
#include <QtTest/QtTest>
#include <random>
using namespace TestSupport;

class RegisterTests : public QObject
{
	Q_OBJECT
private slots:
	void constructorsAndStreams()
	{
		QCOMPARE(regvalue_t(Register()), 0ULL);
		for(auto value : {0ULL, 1ULL, 0x123456789ABCDEULL, 0xFFFFFFFFFFFFFFULL, ~0ULL})
		{
			Register original(value), copy(original);
			QCOMPARE(regvalue_t(copy), value & Register::MAX_REG);
			std::istringstream input(state(original)); Register restored; input >> restored;
			QVERIFY(bool(input)); QCOMPARE(regvalue_t(restored), regvalue_t(original));
			copy = ~0ULL; QCOMPARE(regvalue_t(copy), Register::MAX_REG);
			copy.clr(); QCOMPARE(regvalue_t(copy), 0ULL);
			copy = original; QCOMPARE(regvalue_t(copy), regvalue_t(original));
		}
	}
	void fields_data()
	{
		QTest::addColumn<unsigned>("first"); QTest::addColumn<unsigned>("last");
		for(unsigned first = 0; first < 14; ++first)
			for(unsigned last = 0; last < 14; ++last)
				QTest::addRow("%u-%u", first, last) << first << last;
	}
	void fields()
	{
		QFETCH(unsigned, first); QFETCH(unsigned, last);
		unsigned end = last < first ? 13 : last;
		const uint64_t fieldMask = mask(first, end);
		Register reg(0x123456789ABCDE), aligned(0xFEDCBA98765432);
		QCOMPARE(reg.get(first, last), (regvalue_t(reg) & fieldMask) >> (4 * first));
		reg.set(first, last, aligned);
		QCOMPARE(regvalue_t(reg), (0x123456789ABCDEULL & ~fieldMask) |
			(0xFEDCBA98765432ULL & fieldMask));
		reg.set(first, last, uint64_t(0x456));
		QCOMPARE(reg.get(first, last), 0x456ULL & (fieldMask >> (4 * first)));
		for(unsigned digit = 0; digit < 14; ++digit)
		{
			Register single(0x123456789ABCDE);
			single.set(digit, 0xFF);
			QCOMPARE(single.get(digit), 15);
			QCOMPARE(regvalue_t(single), 0x123456789ABCDEULL | (15ULL << (4 * digit)));
		}
	}
	void arithmetic_data()
	{
		QTest::addColumn<unsigned>("first"); QTest::addColumn<unsigned>("last");
		QTest::addColumn<unsigned>("base"); QTest::addColumn<unsigned>("carry");
		for(unsigned first = 0; first < 14; ++first)
			for(unsigned last = first; last < 14; ++last)
				for(unsigned base : {10U, 16U})
					for(unsigned carry : {0U, 1U})
						QTest::addRow("%u-%u-base%u-carry%u", first,last,base,carry)
							<< first << last << base << carry;
	}
	void arithmetic()
	{
		QFETCH(unsigned, first); QFETCH(unsigned, last); QFETCH(unsigned, base); QFETCH(unsigned, carry);
		std::mt19937_64 random(0x41C0 + first * 14 + last);
		uint64_t modulus = power(base, last - first + 1);
		for(unsigned sample = 0; sample < 16; ++sample)
		{
			uint64_t left = sample == 0 ? 0 : sample == 1 ? modulus - 1 : random() % modulus;
			uint64_t right = sample == 0 ? modulus - 1 : sample == 1 ? 1 : random() % modulus;
			regvalue_t packed = replace(0xABCDEF12345678, left, first, last, base);
			Register operand(replace(0, right, first, last, base));
			NutRegister addition(packed), subtraction(packed);
			uint64_t sum = left + right + carry;
			QCOMPARE(addition.adc(first,last,operand,base,carry), unsigned(sum >= modulus));
			QCOMPARE(regvalue_t(addition), replace(packed,sum % modulus,first,last,base));
			bool borrow = left < right + carry;
			uint64_t difference = (left + modulus - right - carry) % modulus;
			QCOMPARE(subtraction.sbc(first,last,operand,base,carry), unsigned(borrow));
			QCOMPARE(regvalue_t(subtraction), replace(packed,difference,first,last,base));
		}
	}
	void shiftsLogicAndSwap()
	{
		for(unsigned first = 0; first < 14; ++first)
			for(unsigned last = first; last < 14; ++last)
			{
				const uint64_t bits = mask(first,last), value = 0x123456789ABCDE;
				NutRegister left(value), right(0xFEDCBA98765432);
				left.swap(first,last,right);
				QCOMPARE(regvalue_t(left), (value & ~bits) | (0xFEDCBA98765432ULL & bits));
				QCOMPARE(regvalue_t(right), (0xFEDCBA98765432ULL & ~bits) | (value & bits));
				left = NutRegister(value); left.sr(first,last);
				QCOMPARE(regvalue_t(left), (value & ~bits) | (((value & bits) >> 4) & bits));
				left = NutRegister(value); left.sl(first,last);
				QCOMPARE(regvalue_t(left), (value & ~bits) | (((value & bits) << 4) & bits));
				left = NutRegister(value); left.ored(first,last,Register(0xFEDCBA98765432));
				QCOMPARE(regvalue_t(left), value | (0xFEDCBA98765432ULL & bits));
				left = NutRegister(value); left.anded(first,last,Register(0xFEDCBA98765432));
				QCOMPARE(regvalue_t(left), (value & ~bits) | (value & 0xFEDCBA98765432ULL & bits));
			}
		NutRegister left(1), right(2); left.swap(right);
		QCOMPARE(regvalue_t(left), 2ULL); QCOMPARE(regvalue_t(right), 1ULL);
	}
};
QTEST_GUILESS_MAIN(RegisterTests)
#include "register_tests.moc"
