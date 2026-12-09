/**
 * @file
 * @brief Regressionstests und Testhilfen: module tests.
 * @ingroup tests
 */
#include "ModuleConfiguration.h"
#include "ModuleDialog.h"
#include "qtio.h"
#include "test_support.h"
#include "module_fixtures.h"
#include "gui_test_support.h"
#include <QFile>
#include <QAction>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTemporaryDir>
using namespace NEWT;

class ModuleCore : public TestSupport::Core
{
public:
	using NewT::romActive; using NewT::activeBank; using NewT::setRomBankGroup; using NewT::resetRomBanks;
};
class ModuleMachine : public HP41
{
public:
	ModuleMachine() : HP41(nullptr) {}
	using NewT::romActive; using NewT::pc_; using NewT::c_;
};

class ModuleTests : public QObject
{
	Q_OBJECT
	static QString write(const QTemporaryDir &directory,const QString &name,const std::vector<uint8_t> &data)
	{
		QString path=directory.filePath(name); QFile file(path);
		if(!file.open(QIODevice::WriteOnly) || file.write(reinterpret_cast<const char*>(data.data()),data.size())!=qint64(data.size()))
			throw std::runtime_error("Testdatei konnte nicht geschrieben werden");
		return path;
	}
private slots:
	void init() { QSettings settings; settings.clear(); }
	void binaryRomFormats()
	{
		for(unsigned count : {1U,2U,8U})
		{
			auto module=RomModule::parse(ModuleFixtures::rom(count),"ROM"); QCOMPARE(module.pages.size(),size_t(count));
			auto placed=placeModule(module,1); QCOMPARE(placed.size(),size_t(count));
			for(unsigned page=0;page<count;++page) for(unsigned word=0;word<4096;++word)
				QCOMPARE(module.pages[page].words[word],(word*37+page*19)&1023);
			QCOMPARE(placed.back().page,7+count);
		}
		ModulePage page; page.words[0]=0; page.words[1]=0x155; page.words[2]=0x2AA; page.words[3]=0x3FF;
		auto packed=ModuleFixtures::packed(page.words);
		QCOMPARE(std::vector<uint8_t>(packed.begin(),packed.begin()+5),std::vector<uint8_t>({0,0x54,0xA5,0xEA,0xFF}));
		auto module=RomModule::parse(packed,".rom"); QCOMPARE(module.pages[0].words,page.words);
		std::vector<uint8_t> eightPages;
		page.words.fill(0x3FF); packed=ModuleFixtures::packed(page.words);
		for(unsigned i=0;i<8;++i) eightPages.insert(eightPages.end(),packed.begin(),packed.end());
		module=RomModule::parse(eightPages,"41r"); QCOMPARE(module.pages.size(),size_t(8));
		QCOMPARE(module.pages.back().words,page.words);
	}
	void modFormats_data()
	{
		QTest::addColumn<bool>("v2"); QTest::newRow("MOD1") << false; QTest::newRow("MOD2") << true;
	}
	void modFormats()
	{
		QFETCH(bool,v2); ModulePage page;
		for(unsigned i=0;i<4096;++i) page.words[i]=(i*73+11)&1023;
		auto module=RomModule::parse(ModuleFixtures::mod(v2,{page}),".MOD");
		QCOMPARE(module.title,std::string("Synthetic test module")); QCOMPARE(module.version,std::string("T1"));
		QCOMPARE(module.author,std::string("Tests")); QCOMPARE(module.license,std::string("Test fixture"));
		QCOMPARE(module.pages[0].words,page.words); QCOMPARE(placeModule(module,4)[0].page,14U);
	}
	void modValidation_data()
	{
		QTest::addColumn<int>("offset"); QTest::addColumn<int>("value");
		for(auto [offset,value] : {std::pair{0,int('X')},std::pair{4,int('X')},std::pair{690,8},std::pair{691,5},
			std::pair{692,1},std::pair{693,1},std::pair{694,2},std::pair{695,2},std::pair{696,0},std::pair{696,33},
			std::pair{758,7},std::pair{758,0x20},std::pair{758,0x7F},std::pair{759,9},
			std::pair{760,0},std::pair{760,5},std::pair{761,9},std::pair{762,1},std::pair{762,2},
			std::pair{763,2},std::pair{764,2},std::pair{758,0x2F},std::pair{759,1},std::pair{765,4}})
			QTest::addRow("byte%d=%d",offset,value) << offset << value;
	}
	void modValidation()
	{
		QFETCH(int,offset); QFETCH(int,value);
		auto data=ModuleFixtures::mod(true,{ModulePage()}); data[offset]=value;
		QVERIFY_EXCEPTION_THROWN(RomModule::parse(data,"mod"),std::runtime_error);
	}
	void malformedFiles()
	{
		for(size_t length : {0U,4U,728U,729U,730U,5916U})
		{
			auto data=ModuleFixtures::mod(false,{ModulePage()}); data.resize(length);
			QVERIFY_EXCEPTION_THROWN(RomModule::parse(data,"mod"),std::runtime_error);
		}
		QVERIFY_EXCEPTION_THROWN(RomModule::parse(std::vector<uint8_t>(4*1024*1024+1),"rom"),std::runtime_error);
		QVERIFY_EXCEPTION_THROWN(RomModule::parse({1,2,3},"zip"),std::runtime_error);
		QVERIFY_EXCEPTION_THROWN(RomModule::parse({1,2,3},"rom"),std::runtime_error);
		auto data=ModuleFixtures::rom(); data[0]=4;
		QVERIFY_EXCEPTION_THROWN(RomModule::parse(data,"rom"),std::runtime_error);
	}
	void hexFiles()
	{
		auto parse=[](const std::string &text) { return RomModule::parse(std::vector<uint8_t>(text.begin(),text.end()),"hex"); };
		auto module=parse("# test\n0 0 0 123\n0 1 fff 3ff\n1 1 0 155\n");
		auto pages=placeModule(module,2,2); QCOMPARE(pages.size(),size_t(3));
		QCOMPARE(pages[0].page,10U); QCOMPARE(pages[0].words[0],0x123);
		QCOMPARE(pages[1].page,11U); QCOMPARE(pages[1].words[4095],0x3FF);
		QCOMPARE(pages[2].bank,1U);
		QCOMPARE(placeModule(parse("0 e 0 123\n"),4)[0].page,14U);
		for(const char *text : {"","# only comment","0 0 0 400","4 0 0 1","0 10 0 1","0 0 1000 1",
			"0 0 0 1 trailing","0 0 0 1\n0 0 0 2","0 0 0 1\n0 8 0 2","0 0 0 nope","0 0"})
			QVERIFY_EXCEPTION_THROWN(parse(text),std::runtime_error);
	}
	void placementGroupsAndLimits()
	{
		RomModule module; ModulePage lower,upper,bank2;
		lower.position=0x2F; lower.pageGroup=1;
		upper.position=0x3F; upper.pageGroup=1; upper.bankGroup=1;
		bank2=upper; bank2.bank=2; module.pages={upper,lower,bank2};
		auto placed=placeModule(module,2,2);
		QCOMPARE(placed[0].page,11U); QCOMPARE(placed[1].page,10U); QCOMPARE(placed[2].page,11U);
		QCOMPARE(placed[0].bankGroup,33U); QCOMPARE(placed[2].bank,1U);
		module.pages={lower,lower}; QVERIFY_EXCEPTION_THROWN(placeModule(module,1),std::runtime_error);
		lower.position=0x4F; upper.position=0x5F; upper.bankGroup=0;
		module.pages={upper,lower}; placed=placeModule(module,3,3);
		QCOMPARE(placed[0].page,13U); QCOMPARE(placed[1].page,12U);
		module.pages={ModulePage(),ModulePage()}; module.pages[1].bank=2;
		placed=placeModule(module,4); QCOMPARE(placed[0].page,placed[1].page);
		module.pages={bank2}; QVERIFY_EXCEPTION_THROWN(placeModule(module,1),std::runtime_error);
		module=RomModule::parse(ModuleFixtures::rom(3),"rom");
		QVERIFY_EXCEPTION_THROWN(placeModule(module,4),std::runtime_error);
		QVERIFY_EXCEPTION_THROWN(placeModule(module,0),std::runtime_error);
		QVERIFY_EXCEPTION_THROWN(placeModule(module,3,2),std::runtime_error);
		module.pages[0].bank=0; QVERIFY_EXCEPTION_THROWN(placeModule(module,1),std::runtime_error);
		ModulePage ordered; ordered.position=0x6F; ordered.pageGroup=1;
		module.pages={ordered,ordered,ordered}; placed=placeModule(module,1,2);
		QCOMPARE(placed[2].page,10U);
		module.pages={ordered,lower}; QVERIFY_EXCEPTION_THROWN(placeModule(module,1),std::runtime_error);
	}
	void pageScopedBankSwitching()
	{
		ModuleCore core;
		for(unsigned page : {8U,9U,10U})
		{
			core.put(page*4096,0x180); core.put(page*4096+1,0x130,NewT::Bank2);
			core.put(page*4096+2,0x2AA,NewT::Bank2); core.setRomBankGroup(page,page==10?33:17);
		}
		core.put(0,0x130); core.put(1,0x123); core.pc_=0x8000; core.step();
		QCOMPARE(core.activeBank(0x8000),NewT::Bank2); QCOMPARE(core.activeBank(0x9000),NewT::Bank2);
		QCOMPARE(core.activeBank(0xA000),NewT::Bank1); QCOMPARE(core.activeBank(0),NewT::Bank1);
		core.step(); QCOMPARE(core.c_.get(0,2),0x2AAULL);
		core.pc_=0; core.step(); QCOMPARE(core.c_.get(0,2),0x123ULL);
		core.put(0x3000,0x180); core.put(0x5000,0x123); core.put(0x5000,0x234,NewT::Bank2);
		core.pc_=0x3000; core.step(); QCOMPARE(core.activeBank(0x5000),NewT::Bank2);
		QCOMPARE(core.activeBank(0x3000),NewT::Bank1);
		core.resetRomBanks(); QCOMPARE(core.activeBank(0x8000),NewT::Bank1);
		core.put(0x8000,0x180); core.pc_=0x8000; core.step();
		core.setRomBankGroup(9,18); core.put(0x9000,0x2AB,NewT::Bank3);
		core.pc_=0x9001; core.process(opcode(0x140));
		core.put(0x8FFF,0x130,NewT::Bank2); core.pc_=0x8FFF; core.step();
		QCOMPARE(core.c_.get(0,2),0x2ABULL);
		QVERIFY_EXCEPTION_THROWN(core.setRomBankGroup(16,0),std::out_of_range);
	}
	void configurationPersistenceAndStartup()
	{
		QTemporaryDir directory; auto bytes=ModuleFixtures::rom(); bytes[0]=1; bytes[1]=0x30; bytes[2]=2; bytes[3]=0xAB;
		ModuleFiles files{}; files[0]=write(directory,"modul-ä.rom",bytes);
		QSettings settings; saveModuleConfiguration(settings,files); QCOMPARE(readModuleConfiguration(settings),files);
		ModuleMachine machine; QVERIFY(machine.moduleLoadError().isEmpty());
		QVERIFY(machine.loadedModuleNames().contains("modul-ä"));
		QCOMPARE(unsigned(machine.romActive(0x8000)),0x130U);
		machine.pc_=0x8000; machine.step(); QCOMPARE(machine.c_.get(0,2),0x2ABULL);
		auto invalid=files; invalid[1]=directory.filePath("missing.rom");
		QVERIFY_EXCEPTION_THROWN(saveModuleConfiguration(settings,invalid),std::runtime_error);
		QCOMPARE(readModuleConfiguration(settings),files);
		settings.setValue("Modules/port2",invalid[1]); settings.sync();
		ModuleMachine recovered; QVERIFY(!recovered.moduleLoadError().isEmpty());
		QCOMPARE(recovered.loadedModuleNames(),QStringList{"TIME"});
		QCOMPARE(unsigned(recovered.romActive(0x8000)),0U); QCOMPARE(unsigned(recovered.romActive(0)),0x201U);
	}
	void dialogSaveCancelAndConflicts()
	{
		QTemporaryDir directory; QString first=write(directory,"large.rom",ModuleFixtures::rom(3));
		QString second=write(directory,"other.rom",ModuleFixtures::rom());
		{
			ModuleDialog dialog; dialog.findChild<QLineEdit*>("moduleFile1")->setText(first); dialog.reject();
			QSettings settings; QVERIFY(readModuleConfiguration(settings)[0].isEmpty());
		}
		ModuleDialog dialog; dialog.show(); auto *save=dialog.findChild<QPushButton*>("moduleSave");
		dialog.findChild<QLineEdit*>("moduleFile1")->setText(first); QVERIFY(save->isEnabled());
		QVERIFY(dialog.findChild<QLabel*>("moduleSummary1")->text().contains("ROM"));
		dialog.findChild<QLineEdit*>("moduleFile2")->setText(second); QVERIFY(!save->isEnabled());
		QTest::mouseClick(dialog.findChild<QPushButton*>("moduleRemove2"),Qt::LeftButton); QVERIFY(save->isEnabled());
		QTest::mouseClick(save,Qt::LeftButton); QCOMPARE(dialog.result(),int(QDialog::Accepted));
		QSettings settings; QCOMPARE(readModuleConfiguration(settings)[0],first);
		ModuleDialog invalid; invalid.findChild<QLineEdit*>("moduleFile1")->setText(directory.filePath("missing.mod"));
		QVERIFY(!invalid.findChild<QPushButton*>("moduleSave")->isEnabled());
		QVERIFY(invalid.findChild<QLabel*>("moduleStatus")->text().contains("Steckplatz 1"));
	}
	void symlinkRetainsFormatExtension()
	{
		QTemporaryDir directory;
		QString target=write(directory,"image.data",ModuleFixtures::rom());
		QString link=directory.filePath("image.rom"); QVERIFY(QFile::link(target,link));
		ModuleFiles files{}; files[0]=link; QSettings settings;
		saveModuleConfiguration(settings,files);
		QCOMPARE(readModuleConfiguration(settings),files);
		QCOMPARE(prepareModules(readModuleConfiguration(settings)).pages.size(),size_t(1));
	}
	void menuOpensManager()
	{
		QFile::remove(QDir::homePath()+"/.qtnewt_ram");
		qtio window;
		auto *action=window.findChild<QAction*>("manageModulesAction"); QVERIFY(action);
		QCOMPARE(action->shortcut(),QKeySequence(Qt::Key_F2));
		bool opened=false;
		QTimer::singleShot(0,&window,[&] {
			auto *dialog=window.findChild<ModuleDialog*>("moduleDialog");
			opened=dialog && dialog->isVisible(); if(dialog) dialog->reject();
		});
		action->trigger(); QVERIFY(opened);
	}
};
int main(int argc,char **argv) { ModuleTests tests; return runGuiTests(tests,argc,argv); }
#include "module_tests.moc"
