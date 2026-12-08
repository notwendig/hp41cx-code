/*
 * HP41.cpp
 *
 *  Created on: 18.10.2014
 *      Author: juergen
 */

#include "HP41.h"
#include "qtio.h"
#include "ModuleConfiguration.h"
#include <sys/time.h>
#include <limits>
#include <fstream>
#include <unistd.h>
#include <QCoreApplication>
#include <cstring>
#include <sstream>
#include <stdexcept>
#include <QDir>
#include <QFile>
#include <QSaveFile>
#include <QScopeGuard>
#include <chrono>

namespace NEWT
{

#if DEBUG && defined(OPCTRACE)
#define TRACE(opc) ___TRACE _t_(opc,__FUNCTION__, this)
#define FUCTRACE  TRACE(opc)
#else
#define TRACE(opc)
#define FUCTRACE
#endif

using namespace std;


HP41::HP41(qtio* parent)
	:NewT()
	,curSchablone_(0)
	,parent_(parent)
	,hp41txtDipl_(new HP41TextDisplay((NEWT::address_t)NEWT::PF_DISPLAY,1))
	,hp41txtDiplhalfnut_(new HP41TextHalfDisplay((NEWT::address_t)NEWT::PF_HNDDISPLAY,1))
	,phineas_(new NewTPhineas((NEWT::address_t)NEWT::PF_TIMER,1))
	,key_(HPK_NONE)
	,keyf_(false)
	,poweron_(0)
	,cond_(PTHREAD_COND_INITIALIZER)
	,mutex_(PTHREAD_MUTEX_INITIALIZER)
	,keymutex_(PTHREAD_MUTEX_INITIALIZER)
	,run_(true)
#ifdef 	TRACEFILE
	,traceout(TRACEFILE)
#endif
{
	QString home = QDir::homePath();
	QString aname = QCoreApplication::applicationName ();
	romfile_ = home + "/." + aname + "_rom";
	ramfile_ = home + "/." + aname + "_ram";

	addRam((NEWT::address_t)0x000, 16);		/* status registers */
	addRam((NEWT::address_t)0x040, 128);	/* extended function module */
	addRam((NEWT::address_t)0x0c0, ram_size); /* main RAM */
	addRam((NEWT::address_t)0x201, 239);	/* extended memory module 1 */
	addRam((NEWT::address_t)0x301, 239);	/* extended memory module 2 */

	addRom(Bank1, 0,      0x3000);	// 0-0000-2FFF HP41 CX OS
	addRom(Bank1, 0x3000, 0x1000);	// 0-3000-3FFF FUNS3-2D
	addRom(Bank1, 0x5000, 0x1000);	// 0-5000-5FFF TIMER-2C
	addRom(Bank2, 0x5000, 0x1000);	// 1-5000-5FFF FUNS5-2D

	addDev((NEWT::address_t)NEWT::PF_DISPLAY, hp41txtDipl_.get());
//	addDev((NEWT::address_t)NEWT::PF_HNDDISPLAY, hp41txtDiplhalfnut_);
	addDev((NEWT::address_t)NEWT::PF_TIMER, phineas_.get());

	loadRom(romfile_);
	try
	{
		QSettings moduleSettings;
		auto modules=prepareModules(readModuleConfiguration(moduleSettings));
		for(const auto &page : modules.pages)
		{
			for(unsigned offset=0;offset<PAGESIZE;++offset)
				rom_[page.page][page.bank][offset]=opcode(page.words[offset]);
			setRomBankGroup(page.page,page.bankGroup);
		}
	}
	catch(const std::runtime_error &error)
	{
		moduleLoadError_=QString::fromUtf8(error.what());
		cerr << "Modulkonfiguration nicht geladen: " << error.what() << endl;
	}
	if(QFile::exists(ramfile_) && !loadRam(ramfile_))
		throw runtime_error("Ungueltiger gespeicherter Rechnerzustand: " + ramfile_.toStdString());

	qRegisterMetaType<NEWT::HP41TextDisplay::ann_t>("NEWT::HP41TextDisplay::ann_t");
	qRegisterMetaType<NEWT::DisplayBuffer>("NEWT::DisplayBuffer");
	qRegisterMetaType<const QBitmap*>("const QBitmap*");

	if(parent)
	{
		connect(hp41txtDipl_.get(),SIGNAL(sig_display(NEWT::DisplayBuffer)),parent,SLOT(slot_display(NEWT::DisplayBuffer)));
		connect(hp41txtDipl_.get(),SIGNAL(sig_mode(NEWT::HP41TextDisplay::ann_t)),parent,SLOT(slot_mode(NEWT::HP41TextDisplay::ann_t)));
		connect(this,SIGNAL(sig_schablone(const QPixmap*)),parent,SLOT(slot_schablone(const QPixmap*)));
		connect(this,SIGNAL(sig_hpquit()),parent,SLOT(slot_hpquit()));
	}

	schablone_[0] = 0;
	for(int i = 1; i < 3; i++)
	{
		schablone_[i] = new QPixmap(QString(":/pictures/S%1.png") .arg(i-1));
	}

	QSettings settings;
	settings.beginGroup("HP41");
	curSchablone_ = settings.value("schablone",0).toUInt() % 3;
	settings.endGroup();
	initLabel_();
	emit sig_schablone(schablone_[curSchablone_]);
}

HP41::~HP41()
{
	run_ = false;
	poweron();
	wait();
	for(int i = 1; i < 3; ++i) delete schablone_[i];
	pthread_cond_destroy(&cond_);
	pthread_mutex_destroy(&mutex_);
	pthread_mutex_destroy(&keymutex_);
}

void HP41::run ()
{
	pc_ = 0;
	cerr << "POWERON";
	do {
		step();
		usleep(10);
	} while (run_);
	cerr << "POWEROFF";
	saveRam(ramfile_);

	QSettings settings;
	settings.beginGroup("HP41");
	settings.setValue("schablone", curSchablone_);
	emit sig_hpquit();
}

void HP41::poweron()
{
	pthread_mutex_lock(&mutex_);
	poweron_ = 1;
	pthread_cond_broadcast(&cond_);
	pthread_mutex_unlock(&mutex_);
}

//! \brief called on Key-board or mouse-key presssed/released.
//! \param
void HP41::slot_onkey(NEWT::keycode_t key)
{
	cerr << "key " << key << endl;

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wswitch"

	switch(key)
	{
	case HPK_MODUL:
		curSchablone_++;
		curSchablone_ %= 3;
		emit sig_schablone(schablone_[curSchablone_]);
		return;
	case HPK_ON:
		if(!run_)
		{
			parent_->start();
			return;
		}
		break;
	case HPK_ESC:
		run_ = 0;
		key_ = HPK_ON;
		break;
	case HPK_NONE:
		key_ = HPK_NONE;
		return;
	}

#pragma GCC diagnostic pop

	pthread_mutex_lock(&keymutex_);
	key_ = key;
	keyf_= true;
	pthread_mutex_unlock(&keymutex_);
	poweron();

}

void HP41::slot_setclock(bool checked)
{
	if(phineas_)
		phineas_->set2host();
}

bool HP41::loadRam(const QString& file)
{
	if(isRunning()) return false;
	ifstream f(QFile::encodeName(file).constData());
	if(!f) return false;
	// Restore all devices if a later section is invalid, not just the RAM map.
	ostringstream coreState, lcdState, timerState;
	coreState << *static_cast<NewT*>(this);
	lcdState << *hp41txtDipl_;
	timerState << *phineas_;
	auto rollback = qScopeGuard([&] {
		istringstream core(coreState.str()), lcd(lcdState.str()), timer(timerState.str());
		core >> *static_cast<NewT*>(this);
		lcd >> *hp41txtDipl_;
		timer >> *phineas_;
	});
	unsigned sections = 0;
	auto memory = ram_;
	for(auto &entry : memory) entry.second = 0;
	string line;
	while(getline(f, line))
	{
		if(line.empty()) continue;
		if(line == "RAM")
		{
			sections |= 8;
			bool end = false;
			while(getline(f, line))
			{
				if(line == "END") { end = true; break; }
				istringstream row(line);
				unsigned addr = 0;
				regvalue_t value = 0;
				if(!(row >> hex >> addr >> value) || addr > 0xFFFF ||
					value > Register::MAX_REG || ram_.find(addr) == ram_.end())
					return false;
				memory.at(addr) = value;
			}
			if(!end) return false;
		}
		else if(line == "NUT-CORE") { sections |= 1; f >> *static_cast<NewT*>(this); }
		else if(line == "NUT-LCD") { sections |= 2; f >> *hp41txtDipl_; }
		else if(line == "NUT-LCDHALF") f >> *hp41txtDiplhalfnut_;
		else if(line == "PHINEAS") { sections |= 4; f >> *phineas_; }
		else return false;
		if(f.fail()) return false;
	}
	if(f.bad() || sections != 15) return false;
	ram_.swap(memory);
	rollback.dismiss();
	return true;
}

bool HP41::saveRam(const QString&file)
{
	if(isRunning() && QThread::currentThread() != this) return false;
	QSaveFile output(file);
	if(!output.open(QIODevice::WriteOnly)) return false;
	ostringstream f;
	hram_t it;

	f << "NUT-CORE" << endl
	  << *(NewT*)this << endl;

	f << "NUT-LCDHALF" << endl
	  << *hp41txtDiplhalfnut_ << endl;

	f << "NUT-LCD" << endl
	  << *hp41txtDipl_ << endl;

	f << "PHINEAS" << endl
	  << *phineas_ << endl;

	f << "RAM" << endl;
	for( it = ram_.begin(); it != ram_.end(); it++)
	{
		if((regvalue_t) it->second)
			f << "0x" << hex << noshowbase << setw(6) << it->first << ' '
			  << "0x" << hex << noshowbase << setw(16) << (regvalue_t) it->second << endl;
	}
	f << "END" << endl << endl;

	const string data = f.str();
	return output.write(data.data(), data.size()) == qint64(data.size()) && output.commit();
}

void HP41::loadRom(const QString& file)
{
	if(isRunning()) throw runtime_error("ROM kann nur bei gestopptem Prozessor geladen werden");
	QFile input(file);
	QByteArray data;
	if(input.exists())
	{
		if(!input.open(QIODevice::ReadOnly))
			throw runtime_error("ROM-Datei kann nicht gelesen werden: " + file.toStdString());
		data = input.readAll();
	}
	else
	{
		const char *files[] = {"NUTCX.HEX", "XFUNS3-2D.HEX", "TIME-2C.HEX", "XFUNS5-2D.HEX"};
		for(const char *name : files)
		{
			QFile firmware(QString(":/roms/") + name);
			if(!firmware.open(QIODevice::ReadOnly))
				throw runtime_error("Mitgelieferte Firmware fehlt");
			data += firmware.readAll();
			data += '\n';
		}
	}
	istringstream firmware(data.toStdString());
	string line;
	unsigned count = 0;
	while(getline(firmware, line))
	{
		if(line.find_first_not_of(" \t\r") == string::npos) continue;
		if(line[line.find_first_not_of(" \t\r")] == '#') continue;
		istringstream row(line);
		unsigned bank, page, addr, code;
		if(!(row >> hex >> bank >> page >> addr >> code) || code > 0x3FF ||
			bank >= MAX_BANK || page >= MAX_PAGE || addr >= PAGESIZE ||
			rom_[page][bank].find(addr) == rom_[page][bank].end())
			throw runtime_error("Ungueltige ROM-Zeile: " + line);
		rom_[page][bank][addr] = opcode(code);
		++count;
	}
	if(!count) throw runtime_error("ROM-Datei ist leer");
}

void HP41::addDev(address_t addr, NewTPeriphery* dev)
{
	if(dev_[addr])
		cerr << "Warning device overwrite" << endl;
	dev_[addr] = dev;
}

void HP41::addRam(address_t addr, address_t size)
{
	for( address_t i = addr; i < (addr+size); i++)
		ram_[i] = 0;
}

void HP41::addRom(bank_t bank, address_t addr, address_t size)
{
	for(address_t n = addr; n < addr+size; n++)
	{
		unsigned page = n / PAGESIZE;
		unsigned a = n % PAGESIZE;
		assert( page < MAX_PAGE);
		rom_[page][bank][a] = opcode(0);
	}
}

bool HP41::op_POWOFF(const opcode& opc) // POWOFF
{
	FUCTRACE;
	mcycles_++;
	opcode opc2 = romActive(pc_++);
	if( 0 != (int)opc2)
		cerr << "Warning Poweroff not followed by " << hex << (int) opc2 << endl;
	struct timespec timeToWait;
	pc_ = 0;
	resetRomBanks();

	pthread_mutex_lock(&mutex_);
	const auto displayTimeout = std::chrono::steady_clock::now() + std::chrono::minutes(11);
	while(key_ == HPK_NONE && run_ && !poweron_ && !(unsigned(phineas_->st(false)) & NewTPhineas::SER))
	{
		// Timer service requests wake the NUT even when no key is pressed.
		clock_gettime(CLOCK_REALTIME,&timeToWait);
		timeToWait.tv_nsec += 10000000;
		if(timeToWait.tv_nsec >= 1000000000)
		{
			++timeToWait.tv_sec;
			timeToWait.tv_nsec -= 1000000000;
		}
		pthread_cond_timedwait(&cond_, &mutex_, &timeToWait);
		if(std::chrono::steady_clock::now() >= displayTimeout) hp41txtDipl_->off();
	}
	poweron_ = 0;
	pthread_mutex_unlock(&mutex_);

	// The reset vector distinguishes light sleep from power-off using carry.
	return !hp41txtDipl_->status();
}

bool HP41::op_DISOFF(const opcode& opc) // DISOFF
{
	FUCTRACE;
	hp41txtDiplhalfnut_->off();
	hp41txtDipl_->off();
	return false;
}

bool HP41::op_DISTOG(const opcode& opc)
{
	FUCTRACE;
	hp41txtDiplhalfnut_->toggle();;
	hp41txtDipl_->toggle();
	return false;
}

bool HP41:: op_C_equ_KEYS(const opcode& opc) // C=KEYS
{
	FUCTRACE;
	yieldCurrentThread();
	pthread_mutex_lock(&keymutex_);
	c_.set(3,4,key_.load());
	pthread_mutex_unlock(&keymutex_);
	return false;
}

bool HP41:: op_GOKEYS(const opcode& opc) // GOKEYS
{
	FUCTRACE;
	pthread_mutex_lock(&keymutex_);
	pc_ = (pc_ & ~0xFF ) | key_.load();
	pthread_mutex_unlock(&keymutex_);
	return false;
}

bool HP41:: op_RSTKB(const opcode& opc) // RSTKB
{
	FUCTRACE;
	yieldCurrentThread();
	pthread_mutex_lock(&keymutex_);
	if(key_ == HPK_NONE)
	{
		key_ = HPK_NONE;
		keyf_ = false;
	}
	pthread_mutex_unlock(&keymutex_);
	return false;
}

bool HP41:: op_CHKKB(const opcode& opc) // CHKKB
{
	FUCTRACE;
	return keyf_;
}

} /* namespace NEWT */
