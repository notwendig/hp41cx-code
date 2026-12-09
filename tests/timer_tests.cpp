/**
 * @file
 * @brief Regressionstests und Testhilfen: timer tests.
 * @ingroup tests
 */
#include "NewTPhineas.h"
#include "test_support.h"
#include <QtTest/QtTest>
#include <chrono>
#include <thread>
using namespace TestSupport;

class Timer : public NewTPhineas
{
public:
	Timer() : NewTPhineas(0xFB,1) {}
	using NewTPhineas::addbcd; using NewTPhineas::bin2bcd;
	void select(unsigned clock) { set(clock ? 14 : 15,Register()); }
	unsigned status()
	{
		std::istringstream input(state(*this)); std::string line;
		while(std::getline(input,line)) if(line.rfind("st ",0)==0)
		{ unsigned value=0; std::istringstream(line.substr(3)) >> std::hex >> value; return value; }
		return ~0U;
	}
	uint64_t clock(unsigned index)
	{
		std::istringstream input(state(*this)); std::string line;
		while(std::getline(input,line)) if(line.rfind("cl ",0)==0)
		{
			uint64_t a=0,b=0; std::istringstream(line.substr(3)) >> std::hex >> a >> b;
			return index ? b : a;
		}
		return ~0ULL;
	}
};

class TimerTests : public QObject
{
	Q_OBJECT
private slots:
	void bcdModel()
	{
		Timer timer;
		for(unsigned digits=1; digits<=14; ++digits)
		{
			uint64_t modulus=power(10,digits);
			for(uint64_t a : std::array<uint64_t,5>{0,1,9,modulus-1,modulus/2})
				for(uint64_t b : std::array<uint64_t,5>{0,1,9,modulus-1,modulus/3})
				{
					QCOMPARE(timer.bin2bcd(a),encode(a,14,10));
					QCOMPARE(timer.addbcd(encode(a,digits,10),encode(b,digits,10),digits),
						a+b>=modulus ? 0ULL : encode(a+b,digits,10));
				}
		}
	}
	void registersAndCommands()
	{
		Timer timer;
		QCOMPARE(timer.status(),unsigned(Timer::PUS));
		for(unsigned clock=0;clock<2;++clock)
		{
			timer.select(clock);
			timer.set(0,Register(0x123456)); QCOMPARE(regvalue_t(timer.get(0)),0x123400ULL);
			timer.set(1,Register(0x456789)); QCOMPARE(regvalue_t(timer.get(1)),0x456700ULL);
			timer.set(2,Register(0x1234+clock)); QCOMPARE(regvalue_t(timer.get(2)),0x1234ULL+clock);
			timer.set(4,Register(0xABC+clock)); QCOMPARE(regvalue_t(timer.get(4)),0xABCULL+clock);
			timer.set(9,Register()); QVERIFY(timer.status() & (clock ? Timer::TESTB : Timer::TESTA));
			timer.set(8,Register()); QVERIFY(!(timer.status() & (Timer::TESTA|Timer::TESTB)));
			timer.set(11,Register()); QVERIFY(timer.status() & (clock ? Timer::ALBEN : Timer::ALAEN));
			timer.set(10,Register()); QVERIFY(!(timer.status() & (clock ? Timer::ALBEN : Timer::ALAEN)));
			timer.set(13,Register()); QVERIFY(timer.status() & (clock ? Timer::CKBEN : Timer::CKAEN));
			timer.set(12,Register()); QVERIFY(!(timer.status() & (clock ? Timer::CKBEN : Timer::CKAEN)));
			for(unsigned command=6;command<16;++command) QCOMPARE(regvalue_t(timer.get(command)),0ULL);
			timer.set(6,Register());
		}
		timer.select(0); timer.set(3,Register()); QVERIFY(!(timer.status() & Timer::PUS));
		for(unsigned accuracy : {1U,999U,0x1123U,0U})
		{ timer.select(1); timer.set(3,Register(uint64_t(accuracy)<<4)); QCOMPARE(regvalue_t(timer.get(3)),uint64_t(accuracy)); }
	}
	void clocksStopAndStart()
	{
		Timer timer;
		for(unsigned clock=0;clock<2;++clock)
		{
			timer.select(clock); timer.set(0,Register()); timer.set(13,Register());
			QTRY_VERIFY_WITH_TIMEOUT(timer.clock(clock)!=0,2000);
			timer.set(12,Register()); uint64_t stopped=timer.clock(clock);
			QTest::qWait(35); QCOMPARE(timer.clock(clock),stopped);
		}
	}
	void alarmsOverflowAndStatus()
	{
		for(unsigned clock=0;clock<2;++clock)
		{
			Timer timer; timer.select(clock); timer.set(0,Register());
			timer.set(2,Register(2)); timer.set(11,Register()); timer.set(13,Register());
			unsigned alarm=clock ? Timer::ALMB : Timer::ALMA;
			QTRY_VERIFY_WITH_TIMEOUT(timer.status() & alarm,2000);
			QVERIFY(unsigned(timer.st(true)) & Timer::ALM);
			QVERIFY(!(unsigned(timer.st(false)) & Timer::ALM));
			QVERIFY(unsigned(timer.st(false)) & Timer::SER);
			timer.set(12,Register()); timer.select(0); timer.set(3,Register());
			QVERIFY(!(timer.status() & 0x3F));
			timer.select(clock); timer.set(0,Register(0x99999999999999)); timer.set(13,Register());
			QTRY_VERIFY_WITH_TIMEOUT(timer.status() & (clock ? Timer::DTZB : Timer::DTZA),2000);
		}
	}
	void intervalTimer()
	{
		Timer timer; timer.set(3,Register()); timer.set(5,Register(3));
		QCOMPARE(regvalue_t(timer.get(5)),3ULL); QVERIFY(timer.status() & Timer::ITEN);
		QTRY_VERIFY_WITH_TIMEOUT(timer.status() & Timer::DTZIT,2000);
		QVERIFY(unsigned(timer.st(true)) & Timer::ALM);
		QVERIFY(!(unsigned(timer.st(false)) & Timer::ALM));
		timer.set(7,Register()); QVERIFY(!(timer.status() & Timer::ITEN));
		QVERIFY(unsigned(timer.st(false)) & Timer::SER);
	}
	void restorationAndInvalidStates()
	{
		Timer timer; timer.select(1); timer.set(4,Register(0x1234));
		std::string saved=state(timer);
		Timer restored; std::istringstream valid(saved); valid >> restored;
		QVERIFY(bool(valid)); QCOMPARE(state(restored).substr(0,state(restored).find("tm ")),saved.substr(0,saved.find("tm ")));
		for(const char *line : {"sl ff","st ffff","ac ffff","it ffffff 0", "it 0 ffffff",
			"cl ffffffffffffffff 0","al 0 ffffffffffffffff","ts ffffffffffffffff 0","unknown 1","cl no"})
		{
			std::string before=state(restored);
			std::istringstream invalid(std::string("addr=0x00fb, size=1\n")+line+"\nEND\n");
			invalid >> restored; QVERIFY2(invalid.fail(),line);
			// Ignore the timestamp, which can legitimately cross a second boundary.
			QCOMPARE(state(restored).substr(0,state(restored).find("tm ")),before.substr(0,before.find("tm ")));
		}
		for(time_t age : {-2,2})
		{
			std::ostringstream input;
			input << "addr=0x00fb, size=1\ncl 1000 1000\nst c0\ntm " << std::hex << time(nullptr)-age << "\nEND\n";
			std::istringstream stream(input.str()); stream >> restored; QVERIFY(bool(stream));
			QVERIFY(restored.clock(0) >= (age>0 ? 0x1200ULL : 0x1000ULL));
		}
	}
	void hostClockAndLifecycle()
	{
		Timer timer; timer.set2host(); QVERIFY(timer.clock(0) > 0);
		QVERIFY(timer.status() & Timer::CKAEN);
		QElapsedTimer elapsed; elapsed.start();
		for(unsigned i=0;i<50;++i) { Timer shortLived; }
		QVERIFY(elapsed.elapsed() < 5000);
	}
};
QTEST_GUILESS_MAIN(TimerTests)
#include "timer_tests.moc"
