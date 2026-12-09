/**
 * @file
 * @brief Regressionstests und Testhilfen: display tests.
 * @ingroup tests
 */
#include "HP41TextDisplay.h"
#include "test_support.h"
#include "gui_test_support.h"
#include <QSignalSpy>
#include <algorithm>
using namespace TestSupport;

class TestDisplay : public HP41TextDisplay
{
public:
	TestDisplay() : HP41TextDisplay(0xFD,1) {}
	using HP41TextDisplay::lcd_a; using HP41TextDisplay::lcd_b; using HP41TextDisplay::lcd_c;
	using HP41TextDisplay::display_to_buf; using HP41TextDisplay::ann_to_buf;
	using HP41TextDisplay::lcd_ann;
};

class DisplayTests : public QObject
{
	Q_OBJECT
	using Ring = std::array<unsigned,12>;
	using Model = std::array<Ring,3>;
	static Model seed(TestDisplay &display)
	{
		Model model;
		for(unsigned i=0;i<12;++i)
		{
			model[0][i]=i; model[1][i]=15-i; model[2][i]=i%2;
			display.lcd_a.set(i,model[0][i]); display.lcd_b.set(i,model[1][i]); display.lcd_c.set(i,model[2][i]);
		}
		display.lcd_ann=0xABC;
		return model;
	}
private slots:
	void busCommands_data()
	{
		QTest::addColumn<unsigned>("command"); QTest::addColumn<bool>("write");
		for(unsigned command=0;command<=16;++command) for(bool write : {false,true})
			QTest::addRow("%s-%02x",write?"write":"read",command) << command << write;
	}
	void busCommands()
	{
		QFETCH(unsigned,command); QFETCH(bool,write);
		TestDisplay display; Model expected=seed(display);
		// Command descriptions: selected A/B/C rings, character count, right end.
		struct Command {unsigned registers, count; bool right;};
		const Command reads[]={{1,12,0},{2,12,0},{4,12,0},{3,6,0},{7,4,0},{0,0,0},{4,1,0},
			{1,1,1},{2,1,1},{4,1,1},{1,1,0},{2,1,0},{3,1,1},{3,1,0},{7,1,1},{7,1,0},{0,0,0}};
		const Command writes[]={{1,12,0},{2,12,0},{4,12,0},{3,6,0},{7,4,0},{3,6,1},{7,4,1},
			{1,1,0},{2,1,0},{4,1,0},{1,1,1},{2,1,1},{4,1,1},{3,1,1},{7,1,0},{7,1,1},{0,0,0}};
		Command description=write?writes[command]:reads[command];
		Register data(0x123456789ABCDE); unsigned position=0; uint64_t result=0;
		for(unsigned character=0;character<description.count;++character)
			for(unsigned reg=0;reg<3;++reg) if(description.registers & (1<<reg))
			{
				Ring &ring=expected[reg]; unsigned end=description.right?0:11;
				if(write)
				{
					if(description.right) std::rotate(ring.rbegin(),ring.rbegin()+1,ring.rend());
					else std::rotate(ring.begin(),ring.begin()+1,ring.end());
					ring[end]=unsigned((0x123456789ABCDEULL>>(4*position++)) & (reg==2?1:15));
				}
				else
				{
					result|=uint64_t(ring[end])<<(4*position++);
					if(description.right) std::rotate(ring.begin(),ring.begin()+1,ring.end());
					else std::rotate(ring.rbegin(),ring.rbegin()+1,ring.rend());
				}
			}
		QSignalSpy updates(&display,&TestDisplay::sig_display);
		if(write) display.set(command,data);
		else QCOMPARE(regvalue_t(display.get(command)),description.registers?result:0xABCULL);
		for(unsigned i=0;i<12;++i)
		{
			QCOMPARE(display.lcd_a.get(i),expected[0][i]); QCOMPARE(display.lcd_b.get(i),expected[1][i]);
			QCOMPARE(display.lcd_c.get(i),expected[2][i]);
		}
		if(write && command==16) QCOMPARE(display.lcd_ann,0xCDE);
		if(write) QVERIFY(!updates.isEmpty());
	}
	void charactersPunctuationAndAnnunciators()
	{
		TestDisplay display; char text[80]; char annunciators[80];
		for(unsigned row=0;row<8;++row) for(unsigned punctuation=0;punctuation<4;++punctuation)
		{
			display.lcd_a = 0x111111111111;
			display.lcd_b = encode(row&3,1,16); display.lcd_c = row>>2;
			display.lcd_b.set(0,(row&3)|(punctuation<<2));
			QCOMPARE(display.display_to_buf()[11],(row<<4)+1+(punctuation<<8));
			display.display_to_buf(text); QVERIFY(std::strlen(text)==24);
		}
		for(unsigned bit=0;bit<12;++bit)
		{
			display.set(16,Register(1U<<bit)); QCOMPARE(unsigned(display.ann_to_buf()),1U<<bit);
			display.ann_to_buf(annunciators); QVERIFY(std::strlen(annunciators)>0);
		}
		display.off(); QVERIFY(!display.status()); QCOMPARE(unsigned(display.ann_to_buf()),0U);
		for(unsigned i=0;i<12;++i) QCOMPARE(display.display_to_buf()[i],0x20);
		QCOMPARE(std::string(display.display_to_buf(text)),std::string());
		QCOMPARE(std::string(display.ann_to_buf(annunciators)),std::string());
		display.toggle(); QVERIFY(display.status()); display.show();
	}
	void invalidStates_data()
	{
		QTest::addColumn<QString>("body");
		for(const char *body : {"st 2\nEND\n","an 1000\nEND\n","rc 2\nEND\n","ra nope\nEND\n",
			"rb\nEND\n","unknown 1\nEND\n","st 0\n",""})
			QTest::addRow("%s",body) << QString(body);
	}
	void invalidStates()
	{
		QFETCH(QString,body); TestDisplay display; seed(display); auto before=state(display);
		std::istringstream input("addr=0x00fd, size=1\n"+body.toStdString()); input >> display;
		QVERIFY(input.fail()); QCOMPARE(state(display),before);
	}
	void halfnutStub()
	{
		HP41TextHalfDisplay stub(0x10,1); QVERIFY(!stub.status());
		stub.off(); stub.toggle(); stub.show(); stub.set(0,Register(123)); QCOMPARE(regvalue_t(stub.get(0)),0ULL);
		std::istringstream input(state(stub)); input >> stub; QVERIFY(bool(input));
		std::istringstream invalid("addr=0x0010, size=1\nNOT-END\n"); invalid >> stub;
		QVERIFY(invalid.fail());
	}
};
int main(int argc,char **argv) { DisplayTests tests; return runGuiTests(tests,argc,argv); }
#include "display_tests.moc"
