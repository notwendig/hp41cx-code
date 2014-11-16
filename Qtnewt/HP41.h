/*
 * HP41.h
 *
 *  Created on: 18.10.2014
 *      Author: juergen
 */

#ifndef HP41_H_
#define HP41_H_

#include "register.h"
#include "NewTPhineas.h"
#include "HP41TextDisplay.h"
#include "NewTCore.h"

#include <QThread>
#include <QBitmap>
#include <QTimer>

#include <map>
#include <stdexcept>

class qtio;

namespace NEWT
{

enum {
	LCD_DISPLAY  = 0xfd
	,HALFNUT     = 0x10
	,PHINEAS 	 = 0xfb
};

const unsigned ram_size = 320;

/* HP Key code definition
 * This table maps logical keycodes from the I/O system into the actual
 * keycodes returned by the m_c=key microinstruction.  -1 entries are
 * invalid key codes.
 */
typedef enum {
	HPK_NONE= 0x00,     // Display
	HPK_ESC = 0x01,     // Escape
	HPK_MODUL=0x02,     // Schablone or Module

	HPK_A   = 0x10,  // SUM
	HPK_F   = 0x11,  // X<=>Y
	HPK_2nd = 0x12,  // 2nd
	HPK_N   = 0x13,  // ENTER
	HPK_Q   = 0x14,  // -
	HPK_U   = 0x15,  // +
	HPK_Y   = 0x16,  // *
	HPK_DIV = 0x17,  // /
	HPK_ON  = 0x18,  // ON

	HPK_B   = 0x30,  // 1_X
	HPK_G   = 0x31,  // R-down
	HPK_K   = 0x32,  // XEQ
	//HPK_N   = 0x13,  // ENTER-BAR
	HPK_R   = 0x34,  // 7
	HPK_V   = 0x35,  // 4
	HPK_Z   = 0x36,  // 1
	HPK_SPC = 0x37,  // 0

	HPK_C   = 0x70,  // SQR
	HPK_H   = 0x71,  // SIN
	HPK_L   = 0x72,  // STO
	HPK_O   = 0x73,  // CHS
	HPK_S   = 0x74,  // 8
	HPK_W   = 0x75,  // 5
	HPK_EQU = 0x76,  // 2
	HPK_DOT = 0x77,  // .

	HPK_D   = 0x80,  // LOG
	HPK_I   = 0x81,  // COS
	HPK_M   = 0x82,  // RCL
	HPK_P   = 0x83,  // EEX
	HPK_T   = 0x84,  // 9
	HPK_X   = 0x85,  // 6
	HPK_QUE = 0x86,  // 3
	HPK_RS  = 0x87,  // R/S

	HPK_E   = 0xC0,  // LN
	HPK_J   = 0xC1,  // TAN
	HPK_SST = 0xC2,  // SST
	HPK_BACK= 0xC3,  // <--
	HPK_ALPHA=0xC4,  // ALPHA
	HPK_USER= 0xC6,  // USER
	HPK_PRGM= 0xC5,  // PRGM
 } keycode_t;

class HP41:public QThread, public  NewT
{
	Q_OBJECT

public:
	HP41(qtio* parent);
	virtual ~HP41();

	void loadRom(const QString&file) throw();
	bool loadRam(const QString& file);
	bool saveRam(const QString& file);

	void addDev(address_t addr, NewTPeriphery* dev);
	void addRam(address_t addr, address_t size);
	void addRom(address_t bank, address_t addr, address_t size);
	void onkey(keycode_t key);

	void poweron();

public slots:
	void slot_onkey(NEWT::keycode_t key);
	void slot_clock();

signals:
	void sig_schablone(const QPixmap* schablone);
	void sig_hpquit(void);

protected:
	void run ();

	void	trace(address_t addr, const opcode& opc)
	{
		address_t oaddr = addr;
		//if(addr > 0x5000)
		{
			string dis = disassemble(bank_, oaddr);

			cerr << hex << setw(4) << addr;
			cerr << " "  << opc;
			if(++addr < oaddr)
			{
				opcode arg = rom(bank_, addr);
				cerr << " " << arg;
			}
			else
				cerr << " ... ...._...._..";
			cerr <<	" : " << dis.c_str() << endl;
		}
	};

	NewTPeriphery *dev(address_t addr);
	virtual opcode rom(address_t bank, address_t addr);
	typedef map<address_t, Register>::iterator hram;

	hram ram(address_t addr)
	{
		return ram_.find(addr);
	}

	const QPixmap *schablone_[3];
	unsigned curSchablone_;

private:
	qtio* parent_;
	HP41TextDisplay *hp41txtDipl_;
	HP41TextHalfDisplay *hp41txtDiplhalfnut_;
	NewTPhineas *phineas_;
	NewTPeriphery* device_;
	address_t reg_addr_;

	virtual uint16_t getst(void)const;

	virtual bool op_invalid(const opcode& opc);
	virtual bool op_DISOFF(const opcode& opc); // DISOFF
	virtual bool op_DISTOG(const opcode& opc); // DISTOG

	virtual bool op_PFAD_equ_C(const opcode& opc); // PFAD=C
	virtual bool op_REGN_equ_C(const opcode& opc); // REGN=C
	virtual bool op_C_equ_REGN(const opcode& opc); // C=REGN
	virtual bool op_C_equ_DATA(const opcode& opc); // C=DATA
	virtual bool op_DADD_equ_C(const opcode& opc); // DADD=C
	virtual bool op_DATA_equ_C(const opcode& opc); // DATA=C

	virtual bool op_C_equ_KEYS(const opcode& opc); // C=KEYS
	virtual bool op_GOKEYS(const opcode& opc); // GOKEYS
	virtual bool op_RSTKB(const opcode& opc); // RSTKB
	virtual bool op_CHKKB(const opcode& opc); // CHKKB

	virtual bool op_POWOFF(const opcode& opc); // POWOFF

	keycode_t key_;
	bool      keyf_;

	map<address_t, NewTPeriphery* > dev_;
	typedef map<address_t, NewTPeriphery* >::iterator devinterator_t;
	map<address_t, opcode> rom_[CSROM_MAX];
	map<address_t, Register > ram_;

	int                 poweron_;
	pthread_cond_t      cond_;
	pthread_mutex_t     mutex_;
	pthread_mutex_t     keymutex_;
	volatile int		run_;

	QString romfile_;
	QString ramfile_;
	QTimer	timer_;

#ifdef 	TRACEFILE
	ofstream traceout;
	virtual void	trace(address_t addr, const opcode& opc);
#endif

};

} /* namespace NEWT */

#endif /* HP41_H_ */
