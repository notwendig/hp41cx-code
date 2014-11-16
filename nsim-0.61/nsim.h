// =============================================================================
// Qtnsim is a simulator for the processor used in the HP-41
// It is havily based on Eric Smith <eric@brouhaha.com> nsim-0.61 codes
// and was ported to c++ by Willi Sievers <notwendig@augenpunkte.de>
//
// Copyright 1995, 2014 Eric Smith <eric@brouhaha.com>
// Copyright 2014, ---- W.Sievers twitter @notwendig

// Qtnsim is free software; you can redistribute it and/or modify it under the
// terms of the GNU General Public License version 2 as published by the Free
// Software Foundation.  Note that I am not granting permission to redistribute
// or modify NSIM under the terms of any later version of the General Public
// License.
//
// This program is distributed in the hope that it will be useful (or at least
// amusing), but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General
// Public License for more details.
//
// You should have received a copy of the GNU General Public License along with
// this program (in the file "COPYING"); if not, write to the Free Software
// Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
// =============================================================================

/*
NSIM is a simulator for the processor used in the HP-41 (Nut) and in the HP
Series 10 (Voyager) calculators.

$Id: nsim.h 60 2003-11-07 02:53:26Z eric $
Copyright 1995, 2003 Eric Smith <eric@brouhaha.com>

NSIM is free software; you can redistribute it and/or modify it under the
terms of the GNU General Public License version 2 as published by the Free
Software Foundation.  Note that I am not granting permission to redistribute
or modify NSIM under the terms of any later version of the General Public
License.

This program is distributed in the hope that it will be useful (or at least
amusing), but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General
Public License for more details.

You should have received a copy of the GNU General Public License along with
this program (in the file "COPYING"); if not, write to the Free Software
Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
*/

#ifndef _NSIM_H
#define _NSIM_H

#include <iostream>
#include <cstdarg>
#include <iomanip>

#ifndef PATH_MAX
#define PATH_MAX 1024
#endif

#define SSIZE 14
#define STACK_DEPTH 4

#define MAX_RAM 1024
#define MAX_FCN 1024

//SIE: typedef char bool;               /* 1-bit value */
typedef unsigned char uchar;     /* 8-bit unsigned */
typedef unsigned short romword;  /* 10-bit unsigned */
typedef unsigned short address;

#include "hprom.h"
#include "hpram.h"
#include "hplcd.h"

using namespace std;

typedef enum{
	HP41C,
	HP41CV,
	HP41CX
} hpdev_t;



class nsim
{
public:
	nsim(int argc, char *argv[]);
	virtual ~nsim()
	{	}


	reg& get_c(void) {return m_c;}

	void fatal (int ret, const char *format, ...) __attribute__((noreturn));


	bool parse_hex (char **buf, address *v, int d);
	bool parse_stack(char *buf);
	int parse_flags(char *buf);
	bool parse_status(char *buf);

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

	friend ostream& operator << (ostream& os, const nsim& nut)
	{

		#define LINEBRK << ", "

		uint16_t st =
		((nut.m_s[13] ? 1 : 0) << 13)
		|((nut.m_s[12] ? 1 : 0) << 12)
		|((nut.m_s[11] ? 1 : 0) << 11)
		|((nut.m_s[10] ? 1 : 0) << 10)
		|((nut.m_s[9] ? 1 : 0) << 9)
		|((nut.m_s[8] ? 1 : 0) << 8)
		|((nut.m_s[7] ? 1 : 0) << 7)
		|((nut.m_s[6] ? 1 : 0) << 6)
		|((nut.m_s[5] ? 1 : 0) << 5)
		|((nut.m_s[4] ? 1 : 0) << 4)
		|((nut.m_s[3] ? 1 : 0) << 3)
		|((nut.m_s[2] ? 1 : 0) << 2)
		|((nut.m_s[1] ? 1 : 0) << 1)
		|((nut.m_s[0] ? 1 : 0) << 0);


		os
		   << "cy " << hex << setw(1) << (unsigned)(nut.m_carry)	LINEBRK
		   << "ra " << nut.m_a										LINEBRK
		   << "rb " << nut.m_b										LINEBRK
		   << "rc " << nut.m_c										LINEBRK
		   << "rm " << nut.m_m										LINEBRK
		   << "rn " << nut.m_n										LINEBRK
		   << "rg " << (unsigned)nut.m_g[0] << (unsigned)nut.m_g[1]	LINEBRK
		   << "ba " << dec << setw(2) << (unsigned) nut.m_arith_base LINEBRK
		   << "st " << hex << setw(4) << setfill('0') << st			LINEBRK

		   << "sp " << dec << nut.m_stacktop << ", "
		   << hex << setw(4) << setfill('0') << nut.m_stack[0] << ", "
		   << hex << setw(4) << setfill('0') << nut.m_stack[1] << ", "
		   << hex << setw(4) << setfill('0') << nut.m_stack[2] << ", "
		   << hex << setw(4) << setfill('0') << nut.m_stack[3]	LINEBRK


		   << "fo " << hex << setw(2) << setfill('0') << (unsigned)nut.m_fo		LINEBRK
		   << "pt " << (char)(nut.m_pt == &nut.m_q[0] ? 'q' : 'p')				LINEBRK
		   << "px " << dec << setw(2) << setfill(' ') << (unsigned)nut.m_p[0]	LINEBRK
		   << "qx " << dec << setw(2) << setfill(' ') << (unsigned)nut.m_q[0]
				LINEBRK;
		return os;
	}
protected:

	int mainloop(void);
	int hprun(void);
	void sim_inst(void);

	virtual romword get_ucode(address a)=0;
	virtual void update_display (ann_t mode, const unsigned short *bin)=0;

	char *newstr(char *orig);
	int read_rom_file(const char *objfn, int keep_src);
	int read_ram_file(char *ramfn);

	void handle_keyboard(void);
	void handle_display(void);

	void disassemble_instruction(int p, int opcode);
	void create_ram(int first, int last);


	int get_s_bits(int first, int count);
	void set_s_bits(int first, int count, int a);

	int read_rc_file(const char *rcfn);

	void write_flags(ostream &f);
	void write_stack(ostream &f);
	void write_status(ostream &f);

	bool write_ram_file(void);
	bool read_ram_file(void);

	void print_stat(void);
	void show_trace(void);
	void dbg_cmd(void);
	void debugger(void);

	void init_periphs(void);
	void init_cpu_registers(void);

	void bad_op(int opcode);

	digit do_add(digit x, digit y);
	digit do_sub(digit x, digit y);

	address pop(void);
	void push(address a);

	void op_selpf(int opcode);

	void init_ops(void);
	void op_display_off(int opcode);
	void op_display_toggle(int opcode);
	void op_arith(int opcode);
	void op_return(int opcode);
	void op_return_if_carry(int opcode);
	void op_return_if_no_carry(int opcode);
	void op_pop(int opcode);
	void op_pop_c(int opcode);
	void op_push_c(int opcode);
	void op_short_branch(int opcode);
	void op_long_branch(int opcode);
	void op_goto_c(int opcode);
	void op_enbank1(int opcode);
	void op_enbank2(int opcode);
	void op_c_to_m(int opcode);
	void op_m_to_c(int opcode);
	void op_c_exch_m(int opcode);
	void op_c_to_n(int opcode);
	void op_n_to_c(int opcode);
	void op_c_exch_n(int opcode);
	void op_c_to_dadd(int opcode);
	void op_c_to_pfad(int opcode);
	void op_read_reg_n(int opcode);
	void op_write_reg_n(int opcode);
	void op_c_to_data(int opcode);
	void op_test_ext_flag(int opcode);
	void op_set_s(int opcode);
	void op_clr_s(int opcode);
	void op_test_s(int opcode);
	void op_clear_all_s(int opcode);
	void op_c_to_s(int opcode);
	void op_s_to_c(int opcode);
	void op_c_exch_s(int opcode);
	void op_sb_to_f(int opcode);
	void op_f_to_sb(int opcode);
	void op_f_exch_sb(int opcode);
	void op_dec_pt(int opcode);
	void op_inc_pt(int opcode);
	void op_set_pt(int opcode);
	void op_test_pt(int opcode);
	void op_sel_p(int opcode);
	void op_sel_q(int opcode);
	void op_test_pq(int opcode);
	void op_lc(int opcode);
	void op_c_to_g(int opcode);
	void op_g_to_c(int opcode);
	void op_c_exch_g(int opcode);
	#ifdef OP_KEYS_TO_ROM_ADDR
	void op_keys_to_rom_addr (int opcode);
	#endif
	void op_keys_to_c(int opcode);
	void op_test_kb(int opcode);
	void op_reset_kb(int opcode);
	void op_nop(int opcode);
	void op_set_hex(int operand);
	void op_set_dec(int operand);
	void op_rom_to_c(int operand);
	void op_clear_abc(int opcode);
	void op_ldi(int opcode);
	void op_or(int opcode);
	void op_and(int opcode);
	void op_rcr(int opcode);
	void op_lld(int opcode);
	void op_powoff(int opcode);

	const char *path_suffix(const char *s);
	char *default_fn(char *buf, const char *suffix);

	/* map from high opcode bits to register index */
	int tmap(int bits) const;
	static const int m_tmap[16];

	/* map from register index to high opcode bits */
	int itmap(int ifx) const;
	static const int m_itmap[WSIZE];

	static const char debugger_help[];


	int m_ram_addr;

	hprom	m_rom;
	hpram	m_ram;
	hplcd   m_lcd;
	hplcd_halfnut m_lcd_halfnut;



	reg m_a, m_b, m_c, m_m, m_n;

	reg m_p;
	reg m_q;
	reg m_g;

	digit *m_pt;

	reg m_s;
	//bool m_s[SSIZE];

	uchar m_fo;

	digit m_arith_base; /* 10 or 16 */
	int m_carry, m_prev_carry;

	bool m_awake;

	address m_pc, m_prev_pc;

	address m_stack[STACK_DEPTH];
	address m_stacktop;

	#ifdef AUTO_POWER_OFF
	int m_display_timer; /* display time out in 1/100 of seconds */
	#define DISPLAY_TIMEOUT 66000 /* nominal 11 minutes */
	#endif /* AUTO_POWER_OFF */

	int m_io_count;

	int m_pf_addr;
	if_pf* m_pf[MAX_PFAD];

	void (nsim::*m_op_fcn[MAX_FCN])(int);

	bool m_run;
	int m_step;
	bool m_trace;

	const char *m_ramfn;
	address m_ram_size;
	const char *m_progn;
	unsigned int m_cycle;
	hpdev_t m_devtype;

	keycode_t m_keycode;  // Actuel Key-code vrom Qt-GUI
	bool m_keyf;

	int                 poweron_;
	pthread_cond_t      cond_;
	pthread_mutex_t     mutex_;
	pthread_mutex_t     keymutex_;

private:
	static void interrupt_handler(int signo);

};

#endif /* _NSIM_H */
