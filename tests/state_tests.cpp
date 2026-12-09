/**
 * @file
 * @brief Regressionstests und Testhilfen: state tests.
 * @ingroup tests
 */
#include "qtio.h"
#include "test_support.h"
#include "gui_test_support.h"
#include <QFile>
#include <QDir>
using namespace TestSupport;

class Machine : public HP41
{
public:
	Machine() : HP41(nullptr) {}
	using NewT::ram_; using NewT::c_; using NewT::a_; using NewT::rom;
};

class StateTests : public QObject
{
	Q_OBJECT
	static bool write(const QString &path,const QByteArray &data)
	{ QFile file(path); return file.open(QIODevice::WriteOnly) && file.write(data)==data.size(); }
private slots:
	void completeRoundTripClearsMissingRam()
	{
		QTemporaryDir directory; Machine machine;
		machine.ram_.at(0x40)=0x123; machine.ram_.at(0xC0)=0x456;
		machine.a_=NutRegister(0x123456789ABCDE);
		auto core=state(static_cast<NewT&>(machine));
		QString file=directory.filePath("zustand-ä.ram"); QVERIFY(machine.saveRam(file));
		machine.ram_.at(0x40)=0; machine.ram_.at(0xC1)=0x999; machine.a_.clr();
		QVERIFY(machine.loadRam(file)); QCOMPARE(state(static_cast<NewT&>(machine)),core);
		QCOMPARE(regvalue_t(machine.ram_.at(0x40)),0x123ULL);
		QCOMPARE(regvalue_t(machine.ram_.at(0xC0)),0x456ULL);
		QCOMPARE(regvalue_t(machine.ram_.at(0xC1)),0ULL);
		QVERIFY(!machine.loadRam(directory.filePath("missing")));
		QVERIFY(!machine.saveRam(directory.filePath("missing/folder/state")));
	}
	void malformedFiles_data()
	{
		QTest::addColumn<QByteArray>("mutation");
		for(const char *mutation : {"empty","unknown","no-end","unmapped-ram","oversized-ram","bad-core",
			"bad-lcd","bad-halfnut","bad-timer","missing-core","missing-ram","late-error"})
			QTest::addRow("%s",mutation) << QByteArray(mutation);
	}
	void malformedFiles()
	{
		QFETCH(QByteArray,mutation); QTemporaryDir directory; Machine machine;
		machine.a_=NutRegister(0x123); machine.ram_.at(0x40)=0x456;
		QString file=directory.filePath("state"); QVERIFY(machine.saveRam(file));
		QFile original(file); QVERIFY(original.open(QIODevice::ReadOnly)); QByteArray data=original.readAll(); original.close();
		if(mutation=="empty") data.clear();
		if(mutation=="unknown") data="UNKNOWN\n";
		if(mutation=="no-end") data=data.left(data.lastIndexOf("END"));
		if(mutation=="unmapped-ram") data.replace("RAM\n","RAM\nffff 1\n");
		if(mutation=="oversized-ram") data.replace("RAM\n","RAM\n40 ffffffffffffffff\n");
		if(mutation=="bad-core") data.replace("px  0","px 14");
		if(mutation=="bad-lcd") data.replace("an  0","an  1000");
		if(mutation=="bad-halfnut") data.replace("addr=0x0010, size=1\nEND","addr=0x0010, size=1\nBAD");
		if(mutation=="bad-timer") data.replace("sl 0","sl ff");
		if(mutation=="missing-core") data.remove(0,data.indexOf("NUT-LCDHALF"));
		if(mutation=="missing-ram") data=data.left(data.indexOf("RAM\n"));
		if(mutation=="late-error") { data.replace("0x00000000000123","0x00000000000999"); data+="BROKEN\n"; }
		QVERIFY(write(file,data));
		auto before=state(static_cast<NewT&>(machine));
		QVERIFY2(!machine.loadRam(file),mutation.constData());
		QCOMPARE(state(static_cast<NewT&>(machine)),before);
		QCOMPARE(regvalue_t(machine.ram_.at(0x40)),0x456ULL);
	}
	void firmwareValidation_data()
	{
		QTest::addColumn<QByteArray>("data"); QTest::addColumn<bool>("valid");
		QTest::newRow("valid-comment") << QByteArray(" # comment\n\n0 0 0 123\n0 5 0 234\n1 5 0 345\n") << true;
		QTest::newRow("empty") << QByteArray() << false;
		QTest::newRow("comment-only") << QByteArray("# comment\n") << false;
		for(const char *line : {"4 0 0 123","0 10 0 123","0 0 1000 123","0 0 0 400",
			"0 4 0 123","0 0 0 xyz","0 0","0 0 0 1\nINVALID"})
			QTest::addRow("%s",line) << QByteArray(line) << false;
	}
	void firmwareValidation()
	{
		QFETCH(QByteArray,data); QFETCH(bool,valid); Machine machine; QTemporaryDir directory;
		QString file=directory.filePath("rom-ä.hex"); QVERIFY(write(file,data));
		if(valid)
		{
			machine.loadRom(file);
			QCOMPARE(unsigned(machine.rom(NewT::Bank1,0)),0x123U);
			QCOMPARE(unsigned(machine.rom(NewT::Bank2,0x5000)),0x345U);
		}
		else QVERIFY_EXCEPTION_THROWN(machine.loadRom(file),std::runtime_error);
	}
	void runningStateGuardsAndShutdown()
	{
		QTemporaryDir directory; auto machine=std::make_unique<Machine>();
		machine->start(); QTRY_VERIFY(machine->isRunning());
		QVERIFY(!machine->loadRam(directory.filePath("state")));
		QVERIFY(!machine->saveRam(directory.filePath("state")));
		QVERIFY_EXCEPTION_THROWN(machine->loadRom(directory.filePath("rom")),std::runtime_error);
		QElapsedTimer elapsed; elapsed.start(); machine.reset(); QVERIFY(elapsed.elapsed()<2000);
	}
};
int main(int argc,char **argv) { StateTests tests; return runGuiTests(tests,argc,argv); }
#include "state_tests.moc"
