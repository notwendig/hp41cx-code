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


namespace NEWT
{

#if 0
#define TRACE(opc) ___TRACE _t_(opc,__FUNCTION__, this)
#define FUCTRACE  TRACE(opc)
#else
#define TRACE(opc)
#define FUCTRACE
#endif

HP41	*php41tmp = 0;

void hpint()
{
	if(php41tmp)
		php41tmp->poweron();
}

using namespace std;

HP41::HP41(qtio* parent)
	:NewT()
	,curSchablone_(0)
	,parent_(parent)
	,hp41txtDipl_(new HP41TextDisplay((NEWT::address_t)NEWT::LCD_DISPLAY,1))
	,hp41txtDiplhalfnut_(new HP41TextHalfDisplay((NEWT::address_t)NEWT::HALFNUT,1))
	,phineas_(new NewTPhineas((NEWT::address_t)NEWT::PHINEAS,1))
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

	php41tmp = this;

	addRam((NEWT::address_t)0x000, 16);		/* status registers */
	addRam((NEWT::address_t)0x040, 128);	/* extended function module */
	addRam((NEWT::address_t)0x0c0, ram_size); /* main RAM */
	addRam((NEWT::address_t)0x201, 239);	/* extended memory module 1 */
	addRam((NEWT::address_t)0x301, 239);	/* extended memory module 2 */

	addRom(bank_, 0, 0x3000);
	addRom(bank_, 0x5000, 0x2000);

	addDev((NEWT::address_t)NEWT::LCD_DISPLAY, hp41txtDipl_);
	addDev((NEWT::address_t)NEWT::HALFNUT, hp41txtDiplhalfnut_);
	addDev((NEWT::address_t)NEWT::PHINEAS, phineas_);

	loadRom(romfile_);
	loadRam(ramfile_);

	qRegisterMetaType<NEWT::HP41TextDisplay::ann_t>("NEWT::HP41TextDisplay::ann_t");
	qRegisterMetaType<const unsigned short*>("const unsigned short*");
	qRegisterMetaType<const QBitmap*>("const QBitmap*");

	connect(hp41txtDipl_,SIGNAL(sig_display(const unsigned short*)),parent,SLOT(slot_display(const unsigned short*)));
	connect(hp41txtDipl_,SIGNAL(sig_mode(NEWT::HP41TextDisplay::ann_t)),parent,SLOT(slot_mode(NEWT::HP41TextDisplay::ann_t)));
	connect(this,SIGNAL(sig_schablone(const QPixmap*)),parent,SLOT(slot_schablone(const QPixmap*)));
	connect(this,SIGNAL(sig_hpquit()),parent,SLOT(slot_hpquit()));

	schablone_[0] = 0;
	for(int i = 1; i < 3; i++)
	{
		schablone_[i] = new QPixmap(QString(":/pictures/S%1.png") .arg(i-1));
	}

	connect(&timer_,SIGNAL(timeout()),this,SLOT(slot_clock()));
	timer_.setInterval(10);
	timer_.setSingleShot(false);
	timer_.start();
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
	hp41txtDipl_->off();
	hp41txtDipl_->toggle();
	hp41txtDiplhalfnut_->show();
	do {
		step();
		QCoreApplication::processEvents();
		usleep(60);
	}while (run_ == 1);
	hp41txtDipl_->off();
	hp41txtDiplhalfnut_->off();
	saveRam(ramfile_);
	if(	run_== -1)
		emit sig_hpquit();
	run_= 0;
}

void HP41::poweron()
{
	pthread_mutex_lock(&mutex_);
	poweron_ = 1;
	pthread_cond_broadcast(&cond_);
	pthread_mutex_unlock(&mutex_);
}

void HP41::slot_clock()
{
	if(phineas_->clock())
		poweron();
}

//! \brief called on Key-board or mouse-key presssed/released.
//! \param
void HP41::slot_onkey(NEWT::keycode_t key)
{
	qDebug() << key;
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
		run_ = 2;
		break;
	case HPK_NONE:
		key_ = key;
		break;
	case HPK_ESC:
		if(!run_)
			emit sig_hpquit();
		run_ = -1;
		break;
	default:
		pthread_mutex_lock(&keymutex_);
		if(key_ == HPK_NONE)
		{
			key_ = key;
			keyf_= true;
		}
		pthread_mutex_unlock(&keymutex_);
		break;
	}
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
	hram it;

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

//NEWT::regvalue_t HP41::ram(address_t addr)
//{
//	return ram_.at(addr)
//}

NewTPeriphery* 	HP41::dev(address_t addr)
{
	map<address_t, NewTPeriphery* >::iterator it;

	it = dev_.find(addr);
	return it != dev_.end() ? it->second : 0;
}

uint16_t HP41::getst(void) const
{
	uint16_t res = 0;
	map<address_t, NewTPeriphery* >::const_iterator it;
	for(it = dev_.begin(); it != dev_.end(); it++)
		res |= it->second->st();
	return res;
}

/*res |= p.second->st();*/

#define EMBED_BREAKPOINT  asm volatile ("int3;")

opcode 	HP41::rom(address_t bank, address_t addr)
{
	map<address_t, opcode>::const_iterator cit = rom_[bank&3].find(addr);
	return cit != rom_[bank&3].end() ? cit->second : opcode(0);
}


void HP41::loadRom(const QString& file) throw()
{

	opcode code;
	address_t addr, amax=0;

	ifstream f(file.toAscii().constData());
	map<address_t, opcode>::iterator it;

	while(f)
	{
		f >> skipws >> hex >> addr >> skipws >> code;
		if(f && (unsigned)code <= 1024 /* && addr < MAX_ROM */)
		{
			it = rom_[bank_&3].find(addr);
			if( it != rom_[bank_&3].end())
			{
				rom_[bank_&3][addr] = code;
				if(addr > amax)
					amax = addr;
			}
			else
				cerr << "Rom (bank " << bank_ << ", addr " << addr << ") does not exist";
		}
		else
			if(f.eof())
				break;
			else
				throw;
		f.ignore ( numeric_limits<streamsize>::max(), '\n');
	}
//	addr = 0;
//	while( addr <= amax)
//	{
//		cout << dec << setw(4) << addr << ": " << setw(3) << rom(0, addr) << " | ";
//		cout << disassemble(bank_, addr).c_str() << endl;
//	}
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


/*
Note: This instruction is a NOP for the processor, but is interpreted by peripheral devices
to perform the chip select function. The peripheral chip select remains active until another
PFAD=C instruction selects a different peripheral. Peripheral devices decode the least-sig-
nificant byte on the data_bus according to the following table:
dev_addr_
	  0xF0 NEWT On-chip Port
	  0xFB Timer
	  0xFC Card Reader
	  0xFD LCD Display Driver
	  0xFE Wand
*/
bool HP41::op_PFAD_equ_C(const opcode& opc) // PFAD=C
{
	FUCTRACE;
	devinterator_t dit = dev_.find(c_.get(0, 1));
	device_ = dit != dev_.end() ? dit->second : 0;
	return false;
}

/* \brief REGN=C
																			 Load Register from C
REGN=C

\paramopc opcode included register number
	reg_addr <= {reg_addr[11:4], nnnn}
	REG[reg_addr] <= C
\return	 false  => (carry)
\remarks	Dec/Hex 	Independent
			Independent for valid register address; fetched and executed at bus speed for an unimple-
\remarks	Turbo
			   mented register or a peripheral register.

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
REGN=C n        | nnnn_1010_00 | 1

\note	Bits 11-4 of the register address must have been previously loaded into reg_addr by
a DADD=C instruction. The data is actually written to the parallel memory bus using the
RAM chip select.
The value nnnn replaces the least significant four bits of the current value in the latched
register address reg_addr.
*/
bool HP41::op_REGN_equ_C(const opcode& opc) // REGN=C
{
	FUCTRACE;
	unsigned n = opc.row();
	reg_addr_ = (reg_addr_ & ~0xF) | n;
	hram      pRam = ram(reg_addr_);

	if (pRam != ram_.end() && device_)
		cerr << "warning: conflicting write RAM " << reg_addr_
			 << " PF " << device_
			 << " reg " << n;

#ifdef WARN_STRAY_WRITE
	else
		if (!pRam && !device_)
			cerr << "warning: stray write RAM " << reg_addr_
				 << " PF " << device_
				 << " reg " << n;
#endif

	if(pRam != ram_.end())
		pRam->second = c_;

	if( device_)
		device_->set(n, c_);

	return false;
}

/* \brief C=REGN
																		   Load C From Register
C=REGN

\paramopc opcode included register number
	reg_addr <= {reg_addr[11:4], nnnn}
			   C <= REG[reg_addr]
\return	 false  => (carry)
\remarks	Dec/Hex 	Independent
			Independent for valid register address; fetched and executed at bus speed for an unimple-
\remarks	Turbo
			   mented register or a peripheral register.

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
C=REGN n     | nnnn_1110_00 | 1
\note	Bits 11-4 of the register address must have been previously loaded into reg_addr by
a DADD=C instruction. The data is actually loaded from the parallel memory bus using
the RAM chip select.
As discussed in the Memory Organization chapter, there are unimplemented areas in the
register map in 41C mode. Accessing an unimplemented register causes the data_bus to
remain floating, allowing an external device to drive the data_bus.
Only fifteen encodings are valid for nnnn. The all zeros case is the C=DATA instruction,
with indirect register addressing.
*/
bool HP41::op_C_equ_REGN(const opcode& opc) // C=REGN
{
	FUCTRACE;
	unsigned n = opc.row();
	reg_addr_ = (reg_addr_ & ~0xF) | n;

	hram            pRam = ram(reg_addr_);

	if (pRam != ram_.end() && device_)
	{
		cerr << "warning: conflicting read RAM " << reg_addr_
			 << " PF " << device_
			 << " reg " << n;
	}

	if(pRam != ram_.end())
		c_ = pRam->second;
	if( device_)
		c_ = device_->get(n);

	return false;
}

/* \brief C=DATA
	C=DATA Load C From Register (Indirect)

\paramopc opcode
	C <= REG[reg_addr]
\return	 false  => (carry)
\remarks	Dec/Hex	Independent
\remarks	Turbo  	Independent for valid register address; fetched and executed at bus speed for an unimplemented register or a peripheral register.


Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
	 C=DATA     | 0000_1110_00 |      1

\note	The register address must have been previously loaded into reg_addr by a
DADD=C instruction. The data is actually loaded from the parallel memory bus using the
RAM chip select.
As discussed in the Memory Organization chapter, there are unimplemented areas in the
register map in 41C mode. Accessing an unimplemented register causes the data_bus to
remain floating, allowing an external device to drive the data_bus.
*/
bool HP41::op_C_equ_DATA(const opcode& opc) // C=DATA
{
	FUCTRACE;

	hram            pRam = ram(reg_addr_);

	if (pRam != ram_.end() && device_)
	{
		cerr << "warning: conflicting read RAM " << reg_addr_
			 << " PF " << device_;
	}

	if(pRam != ram_.end())
		c_ = pRam->second;
	if( device_)
		c_ = device_->get(0x10);

	return false;
}


/* \brief DADD=C
Load Register address from C
DADD=C

\paramopc opcode included
	reg_addr <= C<2:0>
\return	 false  => (carry)
\remarks	Dec/Hex	Independent
\remarks	Turbo  	Independent

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
DADD=C     | 1001_1100_00 | 1
*/
//bool NewT:: op_DADD_equ_C(const opcode& opc) // DADD=C
//{
//}

bool HP41::op_DADD_equ_C(const opcode& opc) // DADD=C
{
	FUCTRACE;
	reg_addr_ = c_.get(0,2);
	return false;
}

/* \brief DATA=C
																		   Load Register from C
DATA=C

\paramopc opcode included
	REG[reg_addr] <= C
\return	 false  => (carry)
\remarks	Dec/Hex	Independent
\remarks	Turbo  	Independent for valid register address; fetched and executed at bus speed for an unimple-
			  mented register or a peripheral register.

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
DATA=C     | 1011_1100_00 | 1
\note	The register address must have been previously loaded into reg_addr by a
DADD=C instruction. The data is actually written to the parallel memory bus using the
RAM chip select.
*/
bool HP41::op_DATA_equ_C(const opcode& opc) // DATA=C
{
	FUCTRACE;
	hram            pRam = ram(reg_addr_);


	if (pRam != ram_.end() && device_)
		cerr << "warning: conflicting write RAM " << reg_addr_
			 << " PF " << device_;

#ifdef WARN_STRAY_WRITE
	else
		if (!pRam && !device_)
			cerr << "warning: stray write RAM " << reg_addr_
				 << " PF " << device_;
#endif

	if(pRam != ram_.end())
		pRam->second =  c_;

	if( device_)
		device_->set(0x10, c_);

	return false;
}

/* \brief DISOFF
																			   Display off
DISOFF

\paramopc opcode included
	No operation
\return	 false  => (carry)
\remarks	Dec/Hex 	Independent
\remarks	Turbo         Automatically fetched and executed at bus speed

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
DISOFF     | 1011_1000_00 | 1
*/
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

/* \brief C=KEYS
Load C From KEYS
C=KEYS

\paramopc opcode included
	C<4:3> <= KEYS
\return	 false  => (carry)
\remarks	Dec/Hex     Independent
\remarks	Turbo       Automatically executed at bus speed

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
C=KEYS     | 1000_1000_00 | 1
*/

bool HP41:: op_C_equ_KEYS(const opcode& opc) // C=KEYS
{
	FUCTRACE;
	yieldCurrentThread();
	pthread_mutex_lock(&keymutex_);
	c_.set(3,4,key_);
	pthread_mutex_unlock(&keymutex_);
	return false;
}

/* \brief GOKEYS
																	  Branch to Keys
GOKEYS

\paramopc opcode included
	PC <= {PC[15:8], KEYS}
\return	 false  => (carry)
\remarks	Dec/Hex     Independent
\remarks	Turbo       Automatically executed at bus speed

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
GOKEYS     | 1000_1100_00 | 1
*/
bool HP41:: op_GOKEYS(const opcode& opc) // GOKEYS
{
	FUCTRACE;
	pthread_mutex_lock(&keymutex_);
	pc_ = (pc_ & ~0xFF ) | key_;
	pthread_mutex_unlock(&keymutex_);
	return false;
}

/* \brief RST KB
Reset Keyboard
RST KB

\paramopc opcode included
	KYF <= 0
\return	 false  => (carry)
\remarks	Dec/Hex 	Independent
\remarks	Turbo         Automatically executed at bus speed

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
RSTKB     | 1111_0010_00 | 1
\note	The keyboard flag is only cleared if the key has been released before this instruction
is executed. If the key is still down while this instruction is executed the flag will remain
set.
*/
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
/* \brief CHKKB
Check Keyboard
CHKKB

\paramopc opcode included
	CY <= KYF
\return	 Set/Cleared  => (carry) according to the state of the keyboard flag
\remarks	Dec/Hex     Independent
\remarks	Turbo       Automatically executed at bus speed

Assembly Syntax | Encoding     | Machine Cycle
:--------------:|:------------:|:-----------:
CHKKB     | 1111_0011_00 | 1
*/
bool HP41:: op_CHKKB(const opcode& opc) // CHKKB
{
	FUCTRACE;
	return keyf_;
}

bool HP41:: op_invalid(const opcode& opc)
{
	FUCTRACE;
	return false;
}

/* \brief POWOFF
 *
	POWOFF Power Down
 *
\paramopc opcode included
 * \return	 false  => (carry)
 * \remarks	Dec/Hex  	Independent
 * \remarks	Turbo          Automatically fetched and executed at bus speed
 *
 * Assembly Syntax | Encoding     | Machine Cycle
 * :--------------:|:------------:|:-----------:
 *      POWOFF     | 0001_1000_00 | 2
 *                 | 0000_0000_00 |
 *
 * \note This instruction is unique in that the sync signal is active during the fetch of the
 * second word of the instruction. This does not cause problem with other devices on the bus
 * because the system is now in the process of powering down.
 */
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

	if(key_ == HPK_NONE)
	{
		qDebug() << "POWEROFF";
		do {
		timeToWait.tv_sec = time(NULL) + 90;
		timeToWait.tv_nsec = 0ULL;

		pthread_mutex_lock(&mutex_);
		rc = pthread_cond_timedwait(&cond_, &mutex_, &timeToWait);

		if(rc == ETIMEDOUT)
			hp41txtDipl_->off();

		pthread_mutex_unlock(&mutex_);

		} while( rc == ETIMEDOUT);
	}
	qDebug() << "POWERON";
	return false;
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
