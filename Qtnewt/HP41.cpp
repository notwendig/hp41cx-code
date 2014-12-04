/*
 * HP41.cpp
 *
 *  Created on: 18.10.2014
 *      Author: juergen
 */

#include "HP41.h"
#include "qtio.h"
#include <sys/time.h>
#include <limits>
#include <fstream>
#include <unistd.h>
#include <QCoreApplication>
#include <QProcessEnvironment>
#include <cstring>
#include <sys/types.h> /* See NOTES */
#include <sys/socket.h>


namespace NEWT
{

#if 0
#define TRACE(opc) ___TRACE _t_(opc,__FUNCTION__, this)
#define FUCTRACE  TRACE(opc)
#else
#define TRACE(opc)
#define FUCTRACE
#endif

using namespace std;

int HP41::wakeupFd_[2] = {0,0};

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
#ifdef 	TRACEFILE
	,traceout(TRACEFILE)
#endif
{
	QProcessEnvironment env(QProcessEnvironment::systemEnvironment ());
	QString home = env.value ( QString("HOME"), QString("~/"));
	QString aname = QCoreApplication::applicationName ();
	romfile_ = home + "/." + aname + "_rom";
	ramfile_ = home + "/." + aname + "_ram";

	addRam((NEWT::address_t)0x000, 16);		/* status registers */
	addRam((NEWT::address_t)0x040, 128);	/* extended function module */
	addRam((NEWT::address_t)0x0c0, ram_size); /* main RAM */
	addRam((NEWT::address_t)0x201, 239);	/* extended memory module 1 */
	addRam((NEWT::address_t)0x301, 239);	/* extended memory module 2 */

	addRom(0, 0, 0x3000);		// 0-0000-2FFF HP41 CX OS
	addRom(0, 0x3000, 0x1000);	// 0-3000-3FFF FUNS3-2D
	addRom(0, 0x5000, 0x1000);	// 0-5000-5FFF TIMER-2C
	addRom(1, 0x5000, 0x1000);	// 1-5000-5FFF FUNS5-2D

	addDev((NEWT::address_t)NEWT::PF_DISPLAY, hp41txtDipl_);
//	addDev((NEWT::address_t)NEWT::PF_HNDDISPLAY, hp41txtDiplhalfnut_);
	addDev((NEWT::address_t)NEWT::PF_TIMER, phineas_);

	loadRom(romfile_);
	loadRam(ramfile_);

	qRegisterMetaType<NEWT::HP41TextDisplay::ann_t>("NEWT::HP41TextDisplay::ann_t");
	qRegisterMetaType<const unsigned short*>("const unsigned short*");
	qRegisterMetaType<const QBitmap*>("const QBitmap*");

	int res = ::socketpair(AF_UNIX, SOCK_STREAM, 0, wakeupFd_);
	if(res)
		perror("socket");
	wakeup_ = new QSocketNotifier(wakeupFd_[1], QSocketNotifier::Read, this);


	connect(wakeup_, SIGNAL(activated(int)), this, SLOT(slot_clock()));

	connect(hp41txtDipl_,SIGNAL(sig_display(const unsigned short*)),parent,SLOT(slot_display(const unsigned short*)));
	connect(hp41txtDipl_,SIGNAL(sig_mode(NEWT::HP41TextDisplay::ann_t)),parent,SLOT(slot_mode(NEWT::HP41TextDisplay::ann_t)));
	connect(this,SIGNAL(sig_schablone(const QPixmap*)),parent,SLOT(slot_schablone(const QPixmap*)));
	connect(this,SIGNAL(sig_hpquit()),parent,SLOT(slot_hpquit()));

	schablone_[0] = 0;
	for(int i = 1; i < 3; i++)
	{
		schablone_[i] = new QPixmap(QString(":/pictures/S%1.png") .arg(i-1));
	}
}

HP41::~HP41()
{
	if(isRunning())
		quit();
}

void HP41::run ()
{
	pc_ = 0;
	run_= 1;
	pow_= 1;
	cerr << "POWERON";
	do {
		QCoreApplication::processEvents();
		step();
		usleep(60);
	} while (pow_);
	cerr << "POWEROFF";
	saveRam(ramfile_);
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
	key_ = (NEWT::keycode_t)(key_ | key);
	keyf_= true;
	pthread_mutex_unlock(&keymutex_);
	poweron();

}

void HP41::slot_clock()
{
	char tmp;
	wakeup_->setEnabled(false);
	int x = ::read(wakeupFd_[1], &tmp, sizeof(tmp));
	x++;
	wakeup_->setEnabled(true);
	poweron();
}


bool HP41::loadRam(const QString& file)
{
	bool ok = false;
	char buffer[80];
	ifstream f(file.toAscii().constData());

	if(f)
	{
		while(f) {
			f.getline(buffer,sizeof buffer);
			int n  = strlen(buffer);
			if(n == 3 && !strcasecmp(buffer, "RAM"))
			{
				address_t addr;
				regvalue_t val;

				while(f)
				{
					f >> hex >> showbase >> addr
					  >> hex >> showbase >> val;
					if( f.fail())
					{
						char tmp[4];
						f.clear();
						f.getline(tmp,3);
						if(!f || !strcasecmp(tmp,"END"))
							throw;
						break;
					}
					ram_.at(addr) = val;
				}
			}
			else if(n == 8 && !strcasecmp("NUT-CORE", buffer))
			{
				f >> *(NewT*) this;
			}
			else if(n == 7 && !strcasecmp("NUT-LCD", buffer))
			{
				f >> *hp41txtDipl_;
			}
			else if(n == 11 && !strcasecmp("NUT-LCDHALF", buffer))
			{
				f >> *hp41txtDiplhalfnut_;
			}
			else if(n == 7 && !strcasecmp("PHINEAS", buffer))
			{
				f >> *phineas_;
			}
		}
	}

	f.close();
	return ok;
}

bool HP41::saveRam(const QString&file)
{
	ofstream f(file.toAscii().constData());
	hram_t it;

	if (!f)
		return false;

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

	f.close();
	return true;
}



uint16_t HP41::getst(void) const
{
	uint16_t res = 0;
	map<address_t, NewTPeriphery* >::const_iterator it;
	for(it = dev_.begin(); it != dev_.end(); it++)
		res |= it->second->st(device_);
	return res;
}


void HP41::loadRom(const QString& file) throw()
{

	opcode code;
	address_t addr, bank, amax=0;

	ifstream f(file.toAscii().constData());
	map<address_t, opcode>::iterator it;

	if(!f)
	{
		cerr << "Rom-file " << file.data() << " can't open for reading." << endl;
		throw;
	}

	while(f)
	{
		f >> skipws >> hex >> bank >> skipws >> addr >> skipws >> code;
		if(f && (unsigned)code <= 0x3FF && bank < MAX_BANK )
		{
			it = rom_[bank].find(addr);
			if( it != rom_[bank].end()) // check rom installed
			{
				rom_[bank][addr] = code;
				if(addr > amax)
					amax = addr;
			}
			else
			{
				cerr << file.data() << "Rom (bank " << bank << ", addr " << addr << ") does not exist";
				throw;
			}
		}
		else
			if(f.eof())
				break;
			else
			{
				cerr << file.data() << "Rom (bank " << bank << ", addr " << addr << ") syntax error";
				throw;
			}
		f.ignore ( numeric_limits<streamsize>::max(), '\n');
	}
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

void HP41::addRom(address_t bank, address_t addr, address_t size)
{

	for(address_t n = addr; n < addr+size; n++)
		rom_[bank&3][n] = opcode(0);
}

bool HP41::op_POWOFF(const opcode& opc) // POWOFF
{
	FUCTRACE;
	mcycles_++;
	opcode opc2 = rom(bank_,  pc_++);
	if( 0 != (int)opc2)
		cerr << "Warning Poweroff not followed by " << hex << (int) opc2 << endl;
	int    rc;
	struct timespec timeToWait;
	pc_ = 0;
	pow_ = run_;

	if(key_ == HPK_NONE && run_)
	{
		qDebug() << "SLEEP";
		do {
		timeToWait.tv_sec = time(NULL) + 660;
		timeToWait.tv_nsec = 0ULL;

		pthread_mutex_lock(&mutex_);
		rc = pthread_cond_timedwait(&cond_, &mutex_, &timeToWait);

		if(rc == ETIMEDOUT)
		{
			qDebug() << "DEEPSLEEP";
			hp41txtDipl_->off();
		}

		pthread_mutex_unlock(&mutex_);

		} while( rc == ETIMEDOUT);
		qDebug() << "RUNNING";
	}

	return false;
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
	c_.set(3,4,key_);
	pthread_mutex_unlock(&keymutex_);
	return false;
}

bool HP41:: op_GOKEYS(const opcode& opc) // GOKEYS
{
	FUCTRACE;
	pthread_mutex_lock(&keymutex_);
	pc_ = (pc_ & ~0xFF ) | key_;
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


#ifdef 	TRACEFILE

ofstream HP41::traceout;

void HP41::trace(address_t add, const opcode& opc)
{
	static unsigned cur = 0;

	const NewT& nut = *this;

	traceout << dec << setw(6) << cur++
			 << ", a=" << hex << setw(4) << addr
			 << ", o=" << hex << setw(3) << (int)opc
			 << "cy " << hex << setw(1) << (unsigned)(nut.carry_) << ", "
			 << "ra " << nut.a_									<< ", "
			 << "rb " << nut.b_									<< ", "
			 << "rc " << nut.c_									<< ", "
			 << "rm " << nut.m_									<< ", "
			 << "rn " << nut.n_									<< ", "
			 << "rg " << (unsigned)nut.g_[0] << (unsigned)nut.g_[1] << ", "
			 << "ba " << dec << setw(2) << (unsigned) nut.numbase_ << ", "
			 << "st " << hex << setw(4) << setfill('0') << nut.st_ << ", "

			 << "sp " << dec << nut.stacktop_ << ", "
			 << hex << setw(4) << setfill('0') << nut.stack_[0] << ", "
			 << hex << setw(4) << setfill('0') << nut.stack_[1] << ", "
			 << hex << setw(4) << setfill('0') << nut.stack_[2] << ", "
			 << hex << setw(4) << setfill('0') << nut.stack_[3]	<< ", "

			 << "fo " << hex << setw(2) << setfill('0') << (unsigned)nut.fo_ << ", "
			 << "pt " << (char)(nut.pqsel_ ? 'q' : 'p')			<< ", "
			 << "px " << dec << setw(2) << setfill(' ') << (unsigned)nut.p()	<< ", "
			 << "qx " << dec << setw(2) << setfill(' ') << (unsigned)nut.q()
			 << endl;
	return os;
}
#endif


} /* namespace NEWT */
