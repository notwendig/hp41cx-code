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

HP41::HP41(qtio* parent)
	:NewT()
	,curSchablone_(0)
	,parent_(parent)
	,hp41txtDipl_(new HP41TextDisplay((NEWT::address_t)NEWT::LCD_DISPLAY,1))
	,hp41txtDiplhalfnut_(new HP41TextDisplay((NEWT::address_t)NEWT::HALFNUT,1))
	,key_(HPK_NONE)
	,keyf_(false)
	,poweron_(0)
	,cond_(PTHREAD_COND_INITIALIZER)
	,mutex_(PTHREAD_MUTEX_INITIALIZER)
	,keymutex_(PTHREAD_MUTEX_INITIALIZER)
{
	addRam((NEWT::address_t)0x000, new NEWT::NewTRam(0x000,   16)); /* status registers */
	addRam((NEWT::address_t)0x040, new NEWT::NewTRam(0x040,  128)); /* extended function module */
	addRam((NEWT::address_t)0x0c0, new NEWT::NewTRam(0x0c0, ram_size)); /* main RAM */
	addRam((NEWT::address_t)0x201, new NEWT::NewTRam(0x201,  239)); /* extended memory module 1 */
	addRam((NEWT::address_t)0x301, new NEWT::NewTRam(0x301,  239)); /* extended memory module 2 */

	addDev((NEWT::address_t)NEWT::LCD_DISPLAY, hp41txtDipl_);
	addDev((NEWT::address_t)NEWT::HALFNUT, hp41txtDiplhalfnut_);

	loadRom(ROMCODE);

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
}

HP41::~HP41()
{
}


void HP41::run ()
{
	pc_ = 0;
	carry_ = 1;
	run_ = true;
	do {
		step();
		QCoreApplication::processEvents();
	}while (run_);
	saveRam("ram.xml");
	emit sig_hpquit();
}

void HP41::poweron()
{
	pthread_mutex_lock(&mutex_);
	poweron_ = 1;
	pthread_cond_broadcast(&cond_);
	pthread_mutex_unlock(&mutex_);
}

#ifdef TKEYFAKE
int t = 0;
#endif // TKEYFAKE

void HP41::slot_onkey(NEWT::keycode_t key)
{
	qDebug() << key;
#ifdef TKEYFAKE
	if(key == HPK_NONE)
		return;
#endif // TKEYFAKE

	if(key == HPK_MODUL)
	{
		curSchablone_++;
		curSchablone_ %= 3;
		emit sig_schablone(schablone_[curSchablone_]);
		return;
	}

	if(key == HPK_ESC)
	{
		run_ = false;
		key_ = HPK_NONE;
	}

	pthread_mutex_lock(&keymutex_);
	key_ = key;
	keyf_= true;

#ifdef TKEYFAKE
	t = 0;
#endif // TKEYFAKE

	pthread_mutex_unlock(&keymutex_);
	poweron();
}

bool HP41::loadRam(const char* file)
{
//	ifstream f(file);
//	address_t addr;
//	int t;
	bool ok = false;
//	char buf[81];

//	if (!f)
//	{
//		cerr << "Error opening RAM file " << file << endl;
//		return ok;
//	}
//	do
//	{
//		f.getline(buf, sizeof(buf));
//		if (!f)
//			break;
//		switch (buf[0])
//		{
//			case '0':
//			case '1':
//			case '2':
//			case '3':
//				if (sscanf(buf, "%3hx: ", &addr) != 1)
//					cerr << "badly formatted line" << endl;
//				else if ((addr >= MAX_RAM) || !m_ram.exists(addr))
//					cerr << "Non-existent RAM address " << hex << setfill('0') << setw(3) << addr << endl;
//				else
//					ok = m_ram[addr].parse_reg(buf);
//				break;
//			case 'f':
//				ok = parse_flags(buf);
//				break;
//			case 'g':
//				ok = m_g.parse_reg(buf);
//				break;
//			case 'p':
//				ok = m_p.parse_reg(buf);
//				break;
//			case 'q':
//				ok = m_q.parse_reg(buf);
//				break;
//			case 's':
//				ok = parse_status(buf);
//				break;
//			case 'P':
//				if (sscanf(buf, "P: %4x", &t) == 1)
//				{
//					m_pc = t;
//					ok = true;
//				}
//				break;
//			case 'S':
//				ok = nsim::parse_stack(buf);
//				break;
//			case 'a':
//				ok = m_a.parse_reg(buf);
//				break;
//			case 'b':
//				ok = m_b.parse_reg(buf);
//				break;
//			case 'c':
//				ok = m_c.parse_reg(buf);
//				break;
//			case 'm':
//				ok = m_m.parse_reg(buf);
//				break;
//			case 'n':
//				ok = m_n.parse_reg(buf);
//				break;
//			case 'x':
//				if (sscanf(buf, "x%2hx-", &addr) == 1)
//				{
//					if (m_pf[addr])
//						ok = m_pf[addr]->load_fcn(buf + 4);
//					else
//					{
//						cerr << "error reading \'" << buf << "\'" << endl;
//						ok = true;
//					}
//				}
//				break;
//		}
//		if (!ok)
//			cerr << "error parsing \'" << buf << "\'" << endl;
//	} while (f);
//	f.close();
	return ok;
}

bool HP41::saveRam(const char* file)
{
	ofstream f(file);
	//address_t addr;
	map<address_t, NewTRam* >::iterator it;

	if (!f)
		return false;
	f << *(NewT*)this << endl;


	for( it = ram_.begin(); it != ram_.end(); it++)
		if(it->second)
			f << *it->second << endl;
	f.close();
	return true;
}

NewTRam* 	HP41::ram(address_t addr)
{
	map<address_t, NewTRam* >::iterator it;

	for( it = ram_.begin(); it != ram_.end(); it++)
	{
		address_t raddr = it->first;
		NewTRam*   ram = it->second;
		unsigned n = addr - raddr;
		if(ram && (raddr <= addr) && (n < ram->size()))
			break;
	}

	return it != ram_.end() ? it->second : 0;

}

NewTPeriphery* 	HP41::dev(address_t addr)
{
	map<address_t, NewTPeriphery* >::iterator it;

	for( it = dev_.begin(); it != dev_.end(); it++)
	{
		if(it->second && (it->first <= addr) && ((it->first + it->second->size()) > addr))
			break;
	}

	return it != dev_.end() ? it->second : 0;
}

#define EMBED_BREAKPOINT  asm volatile ("int3;")

opcode 	HP41::rom1(unsigned long addr)
{
	const NewTRom *rom = rom_[addr/DEF_PAGE_SIZE];
	opcode ret = rom ? (*const_cast<NewTRom*>(rom))[addr%DEF_PAGE_SIZE]:0;
	return ret;
}

static ofstream trf("/tmp/NewT.txt");
//static ofstream trf("/dev/null");
opcode 	HP41::rom(unsigned long addr)
{
	static int cur = 0;
	opcode ret = rom1(addr);

#ifdef BREAK
	if(cur == BREAK)
		EMBED_BREAKPOINT;
#endif

	if(!nop_ret_ || (int)ret)
	{
		trf << dec << setw(6) << cur << ", a=" << hex << setw(4) << addr << ", o=" << hex << setw(3) << (int)ret << ", r=" << *this << endl;
		cur++;
	}
	return ret;
}

void HP41::loadRom(const char* file) throw()
{

	romdata_t code;
	unsigned long addr;

	ifstream f(file);

	while(f)
	{
		f >> skipws >> hex >> addr >> skipws >> hex >> code;
		if(f && code <= 1024 && addr < MAX_ROM)
		{
			NewTRom *rom = rom_[addr / DEF_PAGE_SIZE];
			if(!rom)
				rom = rom_[addr / DEF_PAGE_SIZE] = new NewTRom(DEF_PAGE_SIZE);
			rom->setRom(addr%DEF_PAGE_SIZE,code);
		}
		else
			if(f.eof())
				break;
			else
				throw;
		f.ignore ( numeric_limits<streamsize>::max(), '\n');
	};
}

void HP41::addDev(address_t addr, NewTPeriphery* dev)
{
	if(dev_[addr])
		cerr << "Warning device overwrite" << endl;
	dev_[addr] = dev;
}

void HP41::addRam(address_t addr, NewTRam* ram)
{
	if(ram_[addr])
		cerr << "Warning device overwrite" << endl;
	ram_[addr] = ram;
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
	pfadc_ = c_.get(0, 1);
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
REGN=C n     | nnnn_1010_00 | 1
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
	address_t addr = reg_addr_ = (reg_addr_ & ~0xF) | n;
	NewTRam*        pRam = ram(addr);
	NewTPeriphery * pDev = dev(pfadc_);

	if (pRam && pDev)
		cerr << "warning: conflicting write RAM " << reg_addr_
			 << " PF " << pfadc_
			 << " reg " << n;

#ifdef WARN_STRAY_WRITE
	else
		if (!pRam && !pDev)
			cerr << "warning: stray write RAM " << reg_addr_
				 << " PF " << pfadc_
				 << " reg " << n;
#endif

	if(pRam)
		pRam->set(addr - pRam->start(), c_);

	if( pDev)
		pDev->set(n, c_);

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
	address_t addr = reg_addr_ = (reg_addr_ & ~0xF) | n;

	NewTRam*        pRam = ram(addr);
	NewTPeriphery*  pDev = dev(pfadc_);

	if (pRam && pDev)
	{
		cerr << "warning: conflicting read RAM " << reg_addr_
			 << " PF " << pfadc_
			 << " reg " << n;
	}

	if(pRam)
		c_ = pRam->get(addr - pRam->start());
	if( pDev)
		c_ = pDev->get(n);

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

	NewTRam*        pRam = ram(reg_addr_);
	NewTPeriphery*  pDev = dev(pfadc_);

	if (pRam && pDev)
	{
		cerr << "warning: conflicting read RAM " << reg_addr_
			 << " PF " << pfadc_;
	}

	if(pRam)
		c_ = pRam->get(reg_addr_ - pRam->start());
	if( pDev)
		c_ = pDev->get(0x10);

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
	NewTRam*        pRam = ram(reg_addr_);
	NewTPeriphery * pDev = dev(pfadc_);

	if (pRam && pDev)
		cerr << "warning: conflicting write RAM " << reg_addr_
			 << " PF " << pfadc_;

#ifdef WARN_STRAY_WRITE
	else
		if (!pRam && !pDev)
			cerr << "warning: stray write RAM " << reg_addr_
				 << " PF " << pfadc_;
#endif

	if(pRam)
		pRam->set(reg_addr_ - pRam->start(), c_);

	if( pDev)
		pDev->set(0x10, c_);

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
	pthread_mutex_lock(&keymutex_);
	if(key_ != HPK_NONE
#ifdef TKEYFAKE
			&& t++ > 5
#endif //TKEYFAKE
			)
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

	opcode opc2 = rom1(bank_ | pc_++);
	if( 0 != (int)opc2)
		cerr << "Warning Poweroff not followed by " << hex << (int) opc2 << endl;
	int    rc;
	struct timespec timeToWait;
	pc_ = 0;
	do {
		timeToWait.tv_sec = time(NULL) + 30;
		timeToWait.tv_nsec = 0ULL;

		pthread_mutex_lock(&mutex_);
		rc = pthread_cond_timedwait(&cond_, &mutex_, &timeToWait);
		if(rc != ETIMEDOUT)
			poweron_ = 0;

		pthread_mutex_unlock(&mutex_);

		hp41txtDipl_->off();
	} while(rc == ETIMEDOUT);
	hp41txtDipl_->off();
	hp41txtDipl_->toggle();

	qDebug() << "POWERON";
	return false;
}



} /* namespace NEWT */
