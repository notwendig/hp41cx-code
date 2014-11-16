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
 NSIM is m_a simulator for the processor used in the HP-41 (Nut) and in the HP
 Series 10 (Voyager) calculators.

 $Id: nsim.m_c 62 2003-11-07 02:54:58Z eric $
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

 You should have received m_a copy of the GNU General Public License along with
 this program (in the file "COPYING"); if not, write to the Free Software
 Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
 */

#include "hpram.h"
#include "nsim.h"
#include "hprom.h"
#include "phineas.h"

#include <cstring>
#include <unistd.h>
#include <cassert>

#include <iomanip>
#include <fstream>

#define EXIT_SAVE 1
#define EXIT_NOSAVE 2

/* map from high opcode bits to register index */
int nsim::tmap(int bits) const { assert(bits != 7 && bits != 15); return m_tmap[bits];}
const int nsim::m_tmap[16] =
//    00  01  02  03  04  05  06  07  08  09  10  11  12  13 14  15
	{  3,  4,  5, 10,  8,  6, 11, -1,  2,  9,  7, 13,  1, 12, 0, -1 };

/* map from register index to high opcode bits */
int nsim::itmap(int idx) const { assert( idx < 14); return m_itmap[idx];}
const int nsim::m_itmap[WSIZE] =
	// 00  01  02  03  04  05  06  07  08  09  10  11  12  13 14  15
	{  14, 12,  8,  0,  1,  2,  5, 10,  4,  9,  3,  6, 13, 11  }; // 7 15

const char *nsim::path_suffix(const char *s)
{
	const char *t;
	t = strrchr(s, '/');
	return t? t+1:s;
}

char *nsim::default_fn(char *buf, const char *suffix)
{
	char *home = NULL;

	home = getenv("HOME");

	strcpy(buf, home ? home : ".");
	strcat(buf, "/.");
	strcat(buf, path_suffix(m_progn));
	strcat(buf, suffix);
	return (buf);
}

/* generate fatal error message to stderr, doesn't return */
void nsim::fatal(int ret, const char *format, ...)
{
	va_list ap;
	char buf[PATH_MAX];

	if (format)
	{
		cerr << "fatal error: " << endl;
		va_start(ap, format);
		cerr << format << ap;
		va_end(ap);
	}
	if (ret == 1)
	{
		cerr << "usage: " << m_progn << " [options]" << endl
			<< "options:" << endl
			<< "  -rom <filename>  get ROM image from alternate file" << endl
			<< "                   (default is \""
			<< default_fn(buf, (char*) "_rom") << "\")" << endl
			<< "  -ram <filename>  get RAM image from alternate file" << endl
			<< "                   (default is \"" << default_fn(buf, (char*) "_ram") << "\")" << endl
			<< "  -c       configure for 41C RAM (64 registers)" << endl
			<< "  -cv      configure for 41CV RAM (320 registers)" << endl
			<< "  -stop    enter debugger immediately" << endl
			<< "  -trace   enter trace mode immediately" << endl
			<< "  -help    display this usage message" << endl;
	}
	exit(ret);
}

char *nsim::newstr(char *orig)
{
	char *r = new char[strlen(orig)+1];
	if (!r)
		fatal(2, (char*) "memory allocation failed\n");
	strcpy(r, orig);
	return (r);
}

void nsim::bad_op(int opcode)
{
	cerr << "illegal opcode " << hex << setw(2) << setfill('0') << opcode
		<< " at " << oct << setw(5) << m_prev_pc << endl;
}


digit nsim::do_add(digit x, digit y)
{
	int res;

	res = x + y + m_carry;
	m_carry = res >= m_arith_base;

	if (m_carry)
		res -= m_arith_base;

	return (res & 0xF);
}

digit nsim::do_sub(digit x, digit y)
{
	int res;

	res = x - y - m_carry;
	m_carry = res < 0;

	if (m_carry)
		res += m_arith_base;

	return (res & 0xF);
}


void nsim::op_arith(int opcode)
{
	uchar op, field;
	int first, last;
	digit temp;
	int i;

	op = opcode >> 5;
	field = (opcode >> 2) & 7;

	switch (field)
	{
		case 0: /* p  */
			first = *m_pt;
			last = *m_pt;
			break;
		case 1: /* x  */
			first = 0;
			last = 2;
			break;
		case 2: /* wp */
			first = 0;
			last = *m_pt;
			break;
		case 3: /* w  */
			first = 0;
			last = WSIZE - 1;
			break;
		case 4: /* pq */
			first = m_p[0];
			last = m_q[0];
			if (first > last)
				last = WSIZE - 1;
			break;
		case 5: /* xs */
			first = 2;
			last = 2;
			break;
		case 6: /* m  */
			first = 3;
			last = WSIZE - 2;
			break;
		case 7: /* s  */
			first = WSIZE - 1;
			last = WSIZE - 1;
			break;
	}

	switch (op)
	{
		case 0x00: /* a=0 */
			for (i = first; i <= last; i++)
				m_a[i] = 0;
			break;
		case 0x01: /* b=0 */
			for (i = first; i <= last; i++)
				m_b[i] = 0;
			break;
		case 0x02: /* c=0 */
			for (i = first; i <= last; i++)
				m_c[i] = 0;
			break;
		case 0x03: /* ab ex */
			for (i = first; i <= last; i++)
			{
				temp = m_b[i];
				m_b[i] = m_a[i];
				m_a[i] = temp;
			}
			break;
		case 0x04: /* b=a */
			for (i = first; i <= last; i++)
				m_b[i] = m_a[i];
			break;
		case 0x05: /* ac ex */
			for (i = first; i <= last; i++)
			{
				temp = m_c[i];
				m_c[i] = m_a[i];
				m_a[i] = temp;
			}
			break;
		case 0x06: /* c=b */
			for (i = first; i <= last; i++)
				m_c[i] = m_b[i];
			break;
		case 0x07: /* bc ex */
			for (i = first; i <= last; i++)
			{
				temp = m_c[i];
				m_c[i] = m_b[i];
				m_b[i] = temp;
			}
			break;
		case 0x08: /* a=c */
			for (i = first; i <= last; i++)
				m_a[i] = m_c[i];
			break;
		case 0x09: /* a=a+b */
			for (i = first; i <= last; i++)
				m_a[i] = do_add(m_a[i], m_b[i]);
			break;
		case 0x0a: /* a=a+c */
			for (i = first; i <= last; i++)
				m_a[i] = do_add(m_a[i], m_c[i]);
			break;
		case 0x0b: /* a=a+1 */
			m_carry = 1;
			for (i = first; i <= last; i++)
				m_a[i] = do_add(m_a[i], 0);
			break;
		case 0x0c: /* a=a-b */
			for (i = first; i <= last; i++)
				m_a[i] = do_sub(m_a[i], m_b[i]);
			break;
		case 0x0d: /* a=a-1 */
			m_carry = 1;
			for (i = first; i <= last; i++)
				m_a[i] = do_sub(m_a[i], 0);
			break;
		case 0x0e: /* a=a-c */
			for (i = first; i <= last; i++)
				m_a[i] = do_sub(m_a[i], m_c[i]);
			break;
		case 0x0f: /* c=c+c */
			for (i = first; i <= last; i++)
				m_c[i] = do_add(m_c[i], m_c[i]);
			break;
		case 0x10: /* c=a+c */
			for (i = first; i <= last; i++)
				m_c[i] = do_add(m_a[i], m_c[i]);
			break;
		case 0x11: /* c=c+1 */
			m_carry = 1;
			for (i = first; i <= last; i++)
				m_c[i] = do_add(m_c[i], 0);
			break;
		case 0x12: /* c=a-c */
			for (i = first; i <= last; i++)
				m_c[i] = do_sub(m_a[i], m_c[i]);
			break;
		case 0x13: /* c=c-1 */
			m_carry = 1;
			for (i = first; i <= last; i++)
				m_c[i] = do_sub(m_c[i], 0);
			break;
		case 0x14: /* c=-c */
			for (i = first; i <= last; i++)
				m_c[i] = do_sub(0, m_c[i]);
			break;
		case 0x15: /* c=-c-1 */
			m_carry = 1;
			for (i = first; i <= last; i++)
				m_c[i] = do_sub(0, m_c[i]);
			break;
		case 0x16: /* ? b<>0 */
			for (i = first; i <= last; i++)
				m_carry |= (m_b[i] != 0);
			break;
		case 0x17: /* ? c<>0 */
			for (i = first; i <= last; i++)
				m_carry |= (m_c[i] != 0);
			break;
		case 0x18: /* ? a<c */
			for (i = first; i <= last; i++)
				/*t=*/do_sub(m_a[i], m_c[i]);
			break;
		case 0x19: /* ? a<b */
			for (i = first; i <= last; i++)
				/*t=*/do_sub(m_a[i], m_b[i]);
			break;
		case 0x1a: /* ? a<>0 */
			for (i = first; i <= last; i++)
				m_carry |= (m_a[i] != 0);
			break;
		case 0x1b: /* ? a<>c */
			for (i = first; i <= last; i++)
				m_carry |= (m_a[i] != m_c[i]);
			break;
		case 0x1c: /* a sr */
			for (i = first; i <= last; i++)
				m_a[i] = (i == last) ? 0 : m_a[i + 1];
			break;
		case 0x1d: /* b sr */
			for (i = first; i <= last; i++)
				m_b[i] = (i == last) ? 0 : m_b[i + 1];
			break;
		case 0x1e: /* a sr */
			for (i = first; i <= last; i++)
				m_c[i] = (i == last) ? 0 : m_c[i + 1];
			break;
		case 0x1f: /* a sl */
			for (i = last; i >= first; i--)
				m_a[i] = (i == first) ? 0 : m_a[i - 1];
			break;
	}
}

/*
 * stack operations
 */

address nsim::pop(void)
{
	address ret;

	ret = m_stack[m_stacktop];
	m_stack[m_stacktop++] = 0;
	m_stacktop %= STACK_DEPTH;
	return (ret);
}

void nsim::push(address a)
{
	m_stacktop--;
	m_stacktop %= STACK_DEPTH;
	m_stack[m_stacktop] = a;

}

void nsim::op_return(int opcode)
{
	m_pc = pop();
}

void nsim::op_return_if_carry(int opcode)
{
	if (m_prev_carry)
		m_pc = pop();
}

void nsim::op_return_if_no_carry(int opcode)
{
	if (!m_prev_carry)
		m_pc = pop();
}

void nsim::op_pop(int opcode)
{
	//address a;
	/*a =*/pop();
}

void nsim::op_pop_c(int opcode)
{
	address a;

	a = pop();
	m_c[6] = (a >> 12)& 0x0F;
	m_c[5] = (a >> 8) & 0x0f;
	m_c[4] = (a >> 4) & 0x0f;
	m_c[3] = a & 0x0f;
}

void nsim::op_push_c(int opcode)
{
	push((m_c[6] << 12) | (m_c[5] << 8) | (m_c[4] << 4) | m_c[3]);
}

/*
 * branch operations
 */

void nsim::op_short_branch(int opcode)
{
	int offset;

	offset = (opcode >> 3) & 0x3f;
	if (opcode & 0x200)
		offset = offset - 64;

	if (((opcode >> 2) & 1) == m_prev_carry)
		m_pc = m_pc + offset - 1;
}

void nsim::op_long_branch(int opcode)
{
	romword word2;
	address target;

	word2 = m_rom.get_ucode(m_pc++);
	target = (opcode >> 2) | ((word2 & 0x3fc) << 6);

	if ((word2 & 1) == m_prev_carry)
	{
		if (word2 & 0x002)
			m_pc = target;
		else
		{
			push(m_pc);
			m_pc = target;
			if (m_rom.get_ucode(m_pc) == 0)
				m_pc = pop();
		}
	}
}

void nsim::op_goto_c(int opcode)
{
	m_pc = (m_c[6] << 12) | (m_c[5] << 8) | (m_c[4] << 4) | m_c[3];
}

/*
 * Bank selection used in 41CX, Advantage ROM, and perhaps others
 */
void nsim::op_enbank1(int opcode)
{
	m_rom.select_bank(m_prev_pc, 0);
}

void nsim::op_enbank2(int opcode)
{
	m_rom.select_bank(m_prev_pc, 1);
}

/*
 * m operations
 */

void nsim::op_c_to_m(int opcode)
{
	m_m = m_c;
}

void nsim::op_m_to_c(int opcode)
{
	m_c = m_m;
}

void nsim::op_c_exch_m(int opcode)
{
	reg t(m_c);
	m_c = m_m;
	m_m = t;
}

/*
 * n operations
 */

void nsim::op_c_to_n(int opcode)
{
	m_n = m_c;
}

void nsim::op_n_to_c(int opcode)
{
	m_c = m_n;
}

void nsim::op_c_exch_n(int opcode)
{
	reg t(m_c);
	m_c = m_n;
	m_n = t;
}

/*
 * RAM and peripheral operations
 */

void nsim::op_c_to_dadd(int opcode)
{
	m_ram_addr = ((m_c[2] << 8) | (m_c[1] << 4) | m_c[0]) & 0x3ff;
}

void nsim::op_c_to_pfad(int opcode)
{
	m_pf_addr = (m_c[1] << 4) | m_c[0];
}
void nsim::op_selpf(int opcode)
{
	//m_pf_addr = opcode >> 6;
}

void nsim::op_read_reg_n(int opcode)
{
	int is_ram;
	if_pf* is_pf;

	if ((opcode >> 6) != 0)
		m_ram_addr = (m_ram_addr & ~0x0f) | (opcode >> 6);
	is_ram = m_ram.exists(m_ram_addr);
	is_pf = m_pf[m_pf_addr];

	if (is_ram && is_pf)
	{
		cout << "warning: conflicting read RAM " << hex << setw(2) << setfill('0') << m_ram_addr << " PF " << hex << setw(2)
			<< m_pf_addr << " reg " << hex << setw(1) << (opcode >> 6) << endl;
	}
	if (is_ram)
	{
		m_c = m_ram[m_ram_addr];
	}
	else if (is_pf)
	{
		is_pf->rd_n_fcn(opcode >> 6);
	}
	else
	{
		cout << "warning: stray read RAM " << hex << setw(2) << setfill('0') << m_ram_addr << " PF " << hex << setw(2) << m_pf_addr
			<< " reg " << hex << setw(1) << (opcode >> 6) << endl;
		m_c.zero();
	}
}

void nsim::op_write_reg_n(int opcode)
{

	int is_ram;
	if_pf *is_pf;

	m_ram_addr = (m_ram_addr & ~0x0f) | (opcode >> 6);
	is_ram = m_ram.exists(m_ram_addr);
	is_pf = m_pf[m_pf_addr];

	if (is_ram && is_pf)
	{
		cout << "warning: conflicting write RAM " << hex << setw(2) << setfill('0') << m_ram_addr << " PF " << hex << setw(2)
			<< m_pf_addr << " reg " << hex << setw(1) << (opcode >> 6) << endl;
	}
	else if ((!is_ram) && (!is_pf))
	{
#ifdef WARN_STRAY_WRITE
		cout << "warning: stray write RAM "
		<< hex << setw(2) << setfill('0') << m_ram_addr
		<< " PF " << hex << setw(2) << m_pf_addr
		<< " reg " << hex << setw(1) << (opcode >> 6) << endl;
#endif
	}
	if (is_ram)
	{
		m_ram[m_ram_addr] = m_c;
	}
	if (is_pf)
	{
		is_pf->wr_n_fcn(opcode >> 6);
	}
}

void nsim::op_c_to_data(int opcode)
{

	int is_ram;
	if_pf *is_pf;

	is_ram = m_ram.exists(m_ram_addr);
	is_pf = m_pf[m_pf_addr];

	if (is_ram && is_pf)
	{
		cout << "warning: conflicting write RAM " << hex << setw(2) << setfill('0') << m_ram_addr << " PF " << hex << setw(2)
			<< m_pf_addr << endl;
	}
	else if ((!is_ram) && (!is_pf))
	{
#ifdef WARN_STRAY_WRITE
		cout << "warning: stray write RAM "
		<< hex << setw(2) << setfill('0') << m_ram_addr
		<< " PF " << hex << setw(2) << m_pf_addr << endl;
#endif
	}
	if (is_ram)
	{
		m_ram[m_ram_addr] = m_c;
	}
	if (is_pf)
	{
		is_pf->wr_fcn();
	}
}

void nsim::op_test_ext_flag(int opcode)
{
	m_carry = 0; /* no periphs yet */
}

/*
 * s operations
 */

void nsim::op_set_s(int opcode)
{
	m_s[tmap(opcode >> 6)] = 1;
}

void nsim::op_clr_s(int opcode)
{
	m_s[tmap(opcode >> 6)] = 0;
}

void nsim::op_test_s(int opcode)
{
	m_carry = m_s[tmap(opcode >> 6)];
}

int nsim::get_s_bits(int first, int count)
{
	int i;
	int mask = 1;
	int r = 0;
	for (i = first; i < first + count; i++)
	{
		if (m_s[i])
			r = r + mask;
		mask <<= 1;
	}
	return (r);
}

void nsim::set_s_bits(int first, int count, int a)
{
	int i;
	int mask = 1;
	for (i = first; i < first + count; i++)
	{
		m_s[i] = (a & mask) != 0;
		mask <<= 1;
	}
}

void nsim::op_clear_all_s(int opcode)
{
	//s.zero();
	set_s_bits(0, 8, 0);
}

void nsim::op_c_to_s(int opcode)
{
	set_s_bits(0, 4, m_c[0]);
	set_s_bits(4, 4, m_c[1]);
}

void nsim::op_s_to_c(int opcode)
{
	m_c[0] = get_s_bits(0, 4);
	m_c[1] = get_s_bits(4, 4);
}

void nsim::op_c_exch_s(int opcode)
{
	int t;
	t = get_s_bits(0, 4);
	set_s_bits(0, 4, m_c[0]);
	m_c[0] = t;
	t = get_s_bits(4, 4);
	set_s_bits(4, 4, m_c[1]);
	m_c[1] = t;
}

void nsim::op_sb_to_f(int opcode)
{
	m_fo = get_s_bits(0, 8);
}

void nsim::op_f_to_sb(int opcode)
{
	set_s_bits(0, 8, m_fo);
}

void nsim::op_f_exch_sb(int opcode)
{
	int t;
	t = get_s_bits(0, 8);
	set_s_bits(0, 8, m_fo);
	m_fo = t;
}

/*
 * pointer operations
 */

void nsim::op_dec_pt(int opcode)
{
	(*m_pt)--;
	if (*m_pt >= WSIZE) /* can't be negative because it is unsigned */
		*m_pt = WSIZE - 1;
}

void nsim::op_inc_pt(int opcode)
{
	(*m_pt)++;
	if (*m_pt >= WSIZE)
		*m_pt = 0;
}

void nsim::op_set_pt(int opcode)
{
	*m_pt = tmap(opcode >> 6);
}

void nsim::op_test_pt(int opcode)
{
	m_carry = (*m_pt == tmap(opcode >> 6));
}

void nsim::op_sel_p(int opcode)
{
	m_pt = &m_p[0];
}

void nsim::op_sel_q(int opcode)
{
	m_pt = &m_q[0];
}

void nsim::op_test_pq(int opcode)
{
	if (m_p[0] == m_q[0])
		m_carry = 1;
}

void nsim::op_lc(int opcode)
{
	m_c[(*m_pt)--] = opcode >> 6;
	if (*m_pt >= WSIZE) /* unsigned, can't be negative */
		*m_pt = WSIZE - 1;
}

void nsim::op_c_to_g(int opcode)
{
	m_g[0] = m_c[*m_pt];
	if (*m_pt == (WSIZE - 1))
	{
		m_g[1] = 0;
#ifdef WARNING_G
		cerr << "warning: c to g transfer with pt=13" << endl;
#endif
	}
	else
		m_g[1] = m_c[*m_pt + 1];
}

void nsim::op_g_to_c(int opcode)
{
	m_c[*m_pt] = m_g[0];
	if (*m_pt == (WSIZE - 1))
	{
		;
#ifdef WARNING_G
		cerr << "warning: g to c transfer with pt=13" << endl;
#endif
	}
	else
	{
		m_c[*m_pt + 1] = m_g[1];
	}

}

void nsim::op_c_exch_g(int opcode)
{
	int t;
	t = m_g[0];
	m_g[0] = m_c[*m_pt];
	m_c[*m_pt] = t;
	if (*m_pt == (WSIZE - 1))
	{
		m_g[1] = 0;
#ifdef WARNING_G
		cerr << "warning: c exchange g with pt=13" << endl;
#endif
	}
	else
	{
		t = m_g[1];
		m_g[1] = m_c[*m_pt + 1];
		m_c[*m_pt + 1] = t;
	}
}


#ifdef OP_KEYS_TO_ROM_ADDR
void nsim::op_keys_to_rom_addr (int opcode)
{
	m_pc = (m_pc & 0xff00) | m_key_buf;
}
#endif

void nsim::op_keys_to_c(int opcode)
{
	m_c[4] = m_keycode >> 4;
	m_c[3] = m_keycode & 0x0f;
}

void nsim::op_test_kb(int opcode)
{
	m_carry = m_keyf;
}

extern int t;

void nsim::op_reset_kb(int opcode)
{
	if(m_keycode != HPK_NONE
#ifdef TKEYFAKE
			&& t++ > 5
#endif // TKEYFAKE
			)
	{
		m_keycode = HPK_NONE;
		m_keyf = false;
	}
}

/*
 * misc. operations
 */

void nsim::op_nop(int opcode)
{
}

void nsim::op_set_hex(int operand)
{
	m_arith_base = 16;
}

void nsim::op_set_dec(int operand)
{
	m_arith_base = 10;
}

void nsim::op_rom_to_c(int operand)
{
	address addr;
	addr = (m_c[6] << 12) | (m_c[5] << 8) | (m_c[4] << 4) | m_c[3];
	operand = m_rom.get_ucode(addr);
	m_c[2] = operand >> 8;
	m_c[1] = (operand >> 4) & 0x0f;
	m_c[0] = operand & 0x0f;
}

void nsim::op_clear_abc(int opcode)
{
	m_a.zero();
	m_b.zero();
	m_c.zero();
}

void nsim::op_ldi(int opcode)
{
	opcode = m_rom.get_ucode(m_pc++);
	m_c[2] = opcode >> 8;
	m_c[1] = (opcode >> 4) & 0x0f;
	m_c[0] = opcode & 0x00f;
}

void nsim::op_or(int opcode)
{
	int i;
	for (i = 0; i < WSIZE; i++)
		m_c[i] = m_c[i] | m_a[i];
}

void nsim::op_and(int opcode)
{
	int i;
	for (i = 0; i < WSIZE; i++)
		m_c[i] = m_c[i] & m_a[i];
}

void nsim::op_rcr(int opcode)
{
	int count, i, j;
	reg t;
	count = tmap(opcode >> 6);
	for (i = 0; i < WSIZE; i++)
	{
		j = (i + count) % WSIZE;
		t[i] = m_c[j];
	}
	m_c = t;
}

void nsim::op_lld(int opcode)
{
	m_carry = 0; /* "batteries" are fine */
}

void nsim::op_powoff(int opcode)
{
	m_awake = 0;
	m_pc = 0;
	int    rc;
	struct timespec timeToWait;

	do {
		timeToWait.tv_sec = time(NULL) + 30;
		timeToWait.tv_nsec = 0ULL;

		pthread_mutex_lock(&mutex_);
		rc = pthread_cond_timedwait(&cond_, &mutex_, &timeToWait);
		if(rc != ETIMEDOUT)
			poweron_ = 0;

		pthread_mutex_unlock(&mutex_);

		//hp41txtDipl_->off();
	} while(rc == ETIMEDOUT);
	m_carry = 0;
}

void nsim::op_display_off(int opcode)
{
	m_lcd.enable(0);
	m_io_count = 2;
	/*
	 * Don't immediately turn off display because the very next instruction
	 * might be m_a display_toggle to turn it on.  This happens in the HP-45
	 * stopwatch.
	 */
}

void nsim::op_display_toggle(int opcode)
{
	m_lcd.enable(!m_lcd.enabled());
	m_io_count = 0; /* force immediate display update */
}
/*
 * initialization
 */

void nsim::init_ops(void)
{
	int i;
	for (i = 0; i < 1024; i += 4)
	{
		m_op_fcn[i + 0] = &nsim::bad_op;
		m_op_fcn[i + 1] = &nsim::op_long_branch;
		m_op_fcn[i + 2] = &nsim::op_arith;
		m_op_fcn[i + 3] = &nsim::op_short_branch;
	}

	m_op_fcn[0x000] = &nsim::op_nop;

	/*  op_fcn [0x040] = &nsim::op_write_mldl; */

	m_op_fcn[0x100] = &nsim::op_enbank1;
	m_op_fcn[0x180] = &nsim::op_enbank2; //  0110 0000 00

	/*  for (i = 0; i < 8; i++)
	 op_fcn [0x200 + (i << 6)] = &nsim::op_write_pil; */ // 1000 0000 00

	for (i = 0; i < WSIZE; i++)
	{
		// sie add nnnn_1001_00
		m_op_fcn[0x024 + (itmap(i) << 6)] = &nsim::op_selpf;      // 0-13 0001 00 selpf
		m_op_fcn[0x004 + (itmap(i) << 6)] = &nsim::op_clr_s;      // 0-13 0001 00 clr_s
		m_op_fcn[0x008 + (itmap(i) << 6)] = &nsim::op_set_s;      // 0-13 0010 00 set_s
		m_op_fcn[0x00c + (itmap(i) << 6)] = &nsim::op_test_s;     // 0-13 0011 00 chk_s
		m_op_fcn[0x014 + (itmap(i) << 6)] = &nsim::op_test_pt;    // 0-13 0101 00 tst_pt
		m_op_fcn[0x01c + (itmap(i) << 6)] = &nsim::op_set_pt;     // 0-13 0111 00 set_pt dddd 011100
		m_op_fcn[0x02c + (itmap(i) << 6)] = &nsim::op_test_ext_flag;//-13 1011 00 tst_ext
		m_op_fcn[0x03c + (itmap(i) << 6)] = &nsim::op_rcr;        // 0-13 1111 00 rcr
	}
	m_op_fcn[0x3c4] = &nsim::op_clear_all_s;
	m_op_fcn[0x3c8] = &nsim::op_reset_kb;
	m_op_fcn[0x3cc] = &nsim::op_test_kb;
	m_op_fcn[0x3d4] = &nsim::op_dec_pt;
	m_op_fcn[0x3dc] = &nsim::op_inc_pt;

	for (i = 0; i < 16; i++)
	{
		m_op_fcn[0x010 + (i << 6)] = &nsim::op_lc;
		/* op_fcn [0x024 + (i << 6)] = &nsim::op_selprf; */
		m_op_fcn[0x028 + (i << 6)] = &nsim::op_write_reg_n;
		m_op_fcn[0x038 + (i << 6)] = &nsim::op_read_reg_n;
	}

	m_op_fcn[0x058] = &nsim::op_c_to_g;
	m_op_fcn[0x098] = &nsim::op_g_to_c;
	m_op_fcn[0x0d8] = &nsim::op_c_exch_g;

	m_op_fcn[0x158] = &nsim::op_c_to_m;
	m_op_fcn[0x198] = &nsim::op_m_to_c;
	m_op_fcn[0x1d8] = &nsim::op_c_exch_m;

	m_op_fcn[0x258] = &nsim::op_sb_to_f;
	m_op_fcn[0x298] = &nsim::op_f_to_sb;
	m_op_fcn[0x2d8] = &nsim::op_f_exch_sb;

	m_op_fcn[0x358] = &nsim::op_c_to_s;
	m_op_fcn[0x398] = &nsim::op_s_to_c;
	m_op_fcn[0x3d8] = &nsim::op_c_exch_s;

	m_op_fcn[0x020] = &nsim::op_pop;
	m_op_fcn[0x060] = &nsim::op_powoff;
	m_op_fcn[0x0a0] = &nsim::op_sel_p;
	m_op_fcn[0x0e0] = &nsim::op_sel_q;
	m_op_fcn[0x120] = &nsim::op_test_pq;
	m_op_fcn[0x160] = &nsim::op_lld;
	m_op_fcn[0x1a0] = &nsim::op_clear_abc;
	m_op_fcn[0x1e0] = &nsim::op_goto_c;
	m_op_fcn[0x220] = &nsim::op_keys_to_c;
	m_op_fcn[0x260] = &nsim::op_set_hex;
	m_op_fcn[0x2a0] = &nsim::op_set_dec;
	m_op_fcn[0x2e0] = &nsim::op_display_off;
	m_op_fcn[0x320] = &nsim::op_display_toggle;
	m_op_fcn[0x360] = &nsim::op_return_if_carry;
	m_op_fcn[0x3a0] = &nsim::op_return_if_no_carry;
	m_op_fcn[0x3e0] = &nsim::op_return;

	m_op_fcn[0x070] = &nsim::op_c_to_n;
	m_op_fcn[0x0b0] = &nsim::op_n_to_c;
	m_op_fcn[0x0f0] = &nsim::op_c_exch_n;
	m_op_fcn[0x130] = &nsim::op_ldi;
	m_op_fcn[0x170] = &nsim::op_push_c;
	m_op_fcn[0x1b0] = &nsim::op_pop_c;
#ifdef OP_KEYS_TO_ROM_ADDR
	m_op_fcn [0x230] = &nsim::op_keys_to_rom_addr;
#endif
	m_op_fcn[0x270] = &nsim::op_c_to_dadd;
	/* op_fcn [0x2b0] = &nsim::op_clear_regs; */
	m_op_fcn[0x2f0] = &nsim::op_c_to_data;
	m_op_fcn[0x330] = &nsim::op_rom_to_c;
	m_op_fcn[0x370] = &nsim::op_or;
	m_op_fcn[0x3b0] = &nsim::op_and;
	m_op_fcn[0x3f0] = &nsim::op_c_to_pfad;
}

void nsim::disassemble_instruction(int p, int opcode)
{
	cout << "adr=" << hex << setfill('0') << setw(4) << p << ", opc=" << setw(3) << opcode;
}

void nsim::create_ram(int first, int last)
{
	m_ram.reset(first, last);
}

bool nsim::parse_hex(char **buf, address *v, int d)
{
	int t, n;
	char *s;

	s = strchr(*buf, ':');
	if (s)
		*buf = s + 1;

	while (**buf == ' ')
		(*buf)++;

	if ((int) strlen(*buf) < d)
		return (0);

	if (sscanf(*buf, "%x%n", &t, &n) == 1)
	{
		*v = t;
		(*buf) += n;
		return (1);
	}
	return (0);
}

int nsim::parse_flags(char *buf)
{
	char *s;

	m_awake = 0;
	m_carry = 0;
	m_arith_base = 16;
	m_pt = &m_p[0];

	s = strchr(buf, ':');
	if (s)
		buf = s + 1;

	while (*buf)
		switch (*buf++)
		{
			case ' ':
				case '\n':
				break;
			case 'a':
				m_awake = 1;
				break;
			case 'c':
				m_carry = 1;
				break;
			case 'd':
				m_arith_base = 10;
			case 'q':
				m_pt = &m_q[0];
			default:
				return (0);
		}
	return (1);
}

bool nsim::parse_stack(char *buf)
{
	char *tmp =  strchr(buf,':');
	if(tmp) buf = tmp+1;

	if (!parse_hex(&buf, &m_stacktop, 4))
		return false;

	for (int i = 0; i < STACK_DEPTH; i++)
	{
		if (!parse_hex(&buf, &m_stack[i], 4))
			return (false);
	}
	return true;
}

bool nsim::parse_status(char *buf)
{
	int i;
	char *p;

	p = strchr(buf, ':');
	if (p)
		buf = p + 1;

	while (*buf == ' ')
		buf++;

	if (strlen(buf) < SSIZE)
		return (0);

	for (i = SSIZE - 1; i >= 0; i--)
	{
		switch (*buf)
		{
			case '*':
				m_s[i] = 1;
				break;
			case '.':
				m_s[i] = 0;
				break;
			case ' ':
				case '\n':
				break;
			default:
				return (0);
		}
		buf++;
	}

	return (1);
}

bool nsim::read_ram_file(void)
{

	ifstream f(m_ramfn);
	address addr;
	int t;
	bool ok = false;
	char buf[81];

	if (!f)
	{
		cerr << "Error opening RAM file " << m_ramfn << endl;
		return ok;
	}
	do
	{
		f.getline(buf, sizeof(buf));
		if (!f)
			break;
		switch (buf[0])
		{
			case '0':
			case '1':
			case '2':
			case '3':
				if (sscanf(buf, "%3hx: ", &addr) != 1)
					cerr << "badly formatted line" << endl;
				else if ((addr >= MAX_RAM) || !m_ram.exists(addr))
					cerr << "Non-existent RAM address " << hex << setfill('0') << setw(3) << addr << endl;
				else
					ok = m_ram[addr].parse_reg(buf);
				break;
			case 'f':
				ok = parse_flags(buf);
				break;
			case 'g':
				ok = m_g.parse_reg(buf);
				break;
			case 'p':
				ok = m_p.parse_reg(buf);
				break;
			case 'q':
				ok = m_q.parse_reg(buf);
				break;
			case 's':
				ok = parse_status(buf);
				break;
			case 'P':
				if (sscanf(buf, "P: %4x", &t) == 1)
				{
					m_pc = t;
					ok = true;
				}
				break;
			case 'S':
				ok = nsim::parse_stack(buf);
				break;
			case 'a':
				ok = m_a.parse_reg(buf);
				break;
			case 'b':
				ok = m_b.parse_reg(buf);
				break;
			case 'c':
				ok = m_c.parse_reg(buf);
				break;
			case 'm':
				ok = m_m.parse_reg(buf);
				break;
			case 'n':
				ok = m_n.parse_reg(buf);
				break;
			case 'x':
				if (sscanf(buf, "x%2hx-", &addr) == 1)
				{
					if (m_pf[addr])
						ok = m_pf[addr]->load_fcn(buf + 4);
					else
					{
						cerr << "error reading \'" << buf << "\'" << endl;
						ok = true;
					}
				}
				break;
		}
		if (!ok)
			cerr << "error parsing \'" << buf << "\'" << endl;
	} while (f);
	f.close();
	return ok;
}

void nsim::write_flags(ostream &f)
{
	if (m_awake)
		f << 'a';
	if (m_carry)
		f << 'c';
	if (m_arith_base == 10)
		f << 'd';
	if (m_pt == &m_q[0])
		f << 'q';
	f << endl;
}

void nsim::write_stack(ostream &f)
{
	int i;
	f << ' ' << hex << setw(4) << setfill('0') << m_stacktop;
	for (i = 0; i < STACK_DEPTH; i++)
		f << ' ' << hex << setw(4) << setfill('0') << m_stack[i];
	f << endl;
}

void nsim::write_status(ostream &f)
{
	int i;

	f << "s: ";
	for (i = SSIZE - 1; i >= 0; i--)
		f << (char) (m_s[i] ? '*' : '.');
	f << endl;
}

bool nsim::write_ram_file()
{
	ofstream f(m_ramfn);
	address addr;

	if (!f)
		return false;
	f << "f: ";
	write_flags(f);
	f << "a:" << m_a << endl;
	f << "b:" << m_b << endl;
	f << "c:" << m_c << endl;
	f << "m:" << m_m << endl;
	f << "n:" << m_n << endl;
	f << "g:" << m_g << endl;
	f << "p:" << m_p << endl;
	f << "q:" << m_q << endl;
	write_status(f);
	f << "P: " << setw(4) << hex << setfill('0') << m_pc << endl;
	f << "S:";
	write_stack(f);
	for (addr = 0; addr < MAX_PFAD; addr++)
		if (m_pf[addr] /*&& save_fcn [addr]*/)
		{
			char buf[20];
			sprintf(buf, "x%02x", addr);
			m_pf[addr]->prefix = buf;
			f << m_pf[addr];
		}
	f << m_ram;
	f.close();
	return true;
}

void nsim::init_periphs(void)
{
	memset(m_pf,0,sizeof(m_pf));
}

int nsim::read_rom_file(const char *objfn, int keep_src)
{
	int x1, x2;
	address p;
	romword opcode;
	int count = 0;
	int verbose = 1;
	ifstream f(objfn);
	char buf[80];

	if (verbose)
		cerr << "ROM file \'" << objfn << '\'' << endl;

	if (!f)
		return (0);

	do
	{
		f.getline(buf, sizeof(buf));
		if (!f)
			break;

		if (sscanf(buf, "%x %x", &x1, &x2) == 2)
		{
			p = x1;
			opcode = x2;
			if (!m_rom.get_bpt(p))
			{
				cerr << "duplicate listing line for address " << hex << setw(4) << setfill('0') << p << endl;
				cerr << "orig: " << m_rom.get_source(p) << endl;
				cerr << "dup:  " << buf << endl;
			}
			else
			{
				m_rom.set_ucode(p, 0, opcode);
				m_rom.set_bpt(p, 0, 0);
				if (keep_src)
					m_rom.set_source(p, 0, newstr(&buf[0]));
				count++;
			}
		}
	} while (f);

	if (verbose)
		cerr << "read \'" << count << "\' words from " << objfn << endl;

	f.close();
	return (1);
}

void nsim::handle_display(void)
{
	update_display(m_lcd.ann_to_buf(), m_lcd.display_to_buf());
}

void nsim::sim_inst(void)
{
	int opcode;
//    static NEWT::NewT newT;

	opcode = get_ucode(m_pc);

	m_prev_pc = m_pc;
	m_prev_carry = m_carry;
	m_carry = 0;
	m_pc++;

//    NEWT::opcode op1(opcode);
//    NEWT::opcode op2(m_rom.get_ucode(m_pc));
//    newT.process(op1, op2);

	(this->*m_op_fcn[opcode])(opcode);
	m_cycle++;
}

void nsim::show_trace(void)
{
	char *s;
	int opcode;

	opcode = m_rom.get_ucode(m_pc);
	cout << "cycle=" << dec << setw(5) << setfill('0') << m_cycle
		<< (char*) ((m_pt == &m_p[0]) ? " P=" : " p=") << hex << setw(2) << setfill('0') << (unsigned) m_p[0]
		<< (char*) ((m_pt == &m_q[0]) ? " Q=" : " q=") << hex << setw(2) << setfill('0') << (unsigned) m_q[0]
		<< " carry=" << dec << setw(4) << setfill('0') << m_carry
		<< " state=" << m_s << endl
		<< " stack=" << dec << setw(1) << m_stacktop << endl
					 << "x " << hex << setw(4) << m_stack[m_stacktop]  << endl
					 << "y " << hex << setw(4) << m_stack[(m_stacktop-1) % STACK_DEPTH] << endl
					 << "0 " << hex << setw(4) << m_stack[(m_stacktop-2) % STACK_DEPTH] << endl
					 << "1 " << hex << setw(4) << m_stack[(m_stacktop-3) % STACK_DEPTH] << endl
		<< "a=" << m_a << "  b=" << m_b << "  c=" << m_c << endl;
	if ((s = m_rom.get_source(m_pc)))
		cout << s;
	else
		disassemble_instruction(m_pc, opcode);
	cout << endl;
	m_lcd.show_display();
}

const char nsim::debugger_help[] = "Debugger commands:\n"
	"b <addr>  set breakpoint\n"
	"c <addr>  clear breakpoint\n"
	"g         go\n"
	"h         help\n"
	"s         step\n"
	"t         trace\n"
	"q         quit (save state)\n"
	"x         exit (don't save state)\n";

void nsim::dbg_cmd(void)
{
	int a, b;
	char buf[80];

	cout << "> ";
	cin.getline(buf, sizeof(buf));

	if (!cin)
		return;

	switch (buf[0])
	{
		case 'b':
			case 'c':
			if (sscanf(&buf[1], "%x", &a) == 1)
			{
				b = 0;
				m_rom.set_bpt(a, b, (buf[0] == 'b'));
			}
			else
				cout << "missing or bad address" << endl;
			break;
		case 'g':
			m_run = true;
			m_step = 0;
			m_trace = false;
			break;
		case 'h':
			case '?':
			cout << debugger_help;
			break;
		case 's':
			m_run = false;
			m_step = 1;
			m_trace = true;
			break;
		case 't':
			m_run = true;
			m_step = 0;
			m_trace = true;
			break;
		case 'q':
			write_ram_file();
			m_run = false;
			m_step = 0;
			m_trace = false;
			break;
		case 'x':
			m_run = false;
			break;
		default:
			cout << "unrecognized debugger command, type 'h' for help" << endl;
	}
}

int nsim::hprun()
{
	m_run = true;
	m_awake=true;

	while (m_run)
	{
			/* running */
			if (m_trace)
				show_trace();
			sim_inst();
			usleep(100);

			handle_display();
	}
	write_ram_file();
	update_display(ann_NONE,0);
	return m_io_count;
}

void nsim::debugger(void)
{
	m_io_count = 0;
	m_run = true;

	while (1)
	{
		while (m_run || m_step--)
		{
			if (m_awake)
			{
				/* running */
				if (m_trace)
					show_trace();
				sim_inst();
				usleep(200);

			}
			else if (m_lcd.enabled())
			{
				/* light sleep */
#ifdef AUTO_POWER_OFF
				/* m_run display timer if LCD chip is enabled */
				if ((m_pf_addr == LCD_DISPLAY) && (--display_timer == 0))
				{
					/* go to deep sleep */
					m_lcd.enable(0);
					m_carry = 1;
				}
#endif /* AUTO_POWER_OFF */
				m_io_count = 0;
				usleep(50000);
			}
			else
			{
				/* deep sleep */
				m_io_count = 0;
			}
			m_step = 0;
			m_io_count--;
			if (m_io_count <= 0)
			{
				handle_display();
				m_io_count = 67; /* nominal 380 KHz oscillator */
				usleep(2000);
			}

		}
		show_trace();
		dbg_cmd();
	}
}

int nsim::read_rc_file(const char *m_rcfn)
{
	return (0);
}

void nsim::init_cpu_registers(void)
{
	m_cycle = 0;

	/* wake from deep sleep */
	m_awake = 1;
	m_pc = 0;
	m_carry = 1;

	m_a.zero();
	m_b.zero();
	m_c.zero();
	m_m.zero();
	m_n.zero();

	m_g.zero();
	m_fo = 0;

	op_clear_all_s(0);

	m_p.zero();
	m_q.zero();
	m_pt = &m_p[0];

	m_arith_base = 10;
}

nsim::nsim(int argc, char **argv)
	: m_ram(MAX_RAM)
	, m_lcd(*this)
	, m_lcd_halfnut(*this), m_p(1)
	, m_q(1), m_g(2)
	, m_s(SSIZE)
	, m_carry(0)
	, m_prev_carry(0)
	, m_stack{0,0,0,0}
	, m_stacktop(0)
	, m_pf_addr(0)
	, m_run(false)
	, m_step(0)
	, m_trace(0)
	, m_ramfn(0)
	, m_ram_size(320)
	, m_progn(argv[0])
	, m_devtype(HP41CX)
	,m_keycode(HPK_NONE)
	,m_keyf(false)
	,poweron_(0)
	,cond_(PTHREAD_COND_INITIALIZER)
	,mutex_(PTHREAD_MUTEX_INITIALIZER)
	,keymutex_(PTHREAD_MUTEX_INITIALIZER)
{

	char buf[PATH_MAX];
	const char *romfn = 0;
	const char *rcfn = 0;

	while (--argc)
	{
		argv++;
		if (*argv[0] == '-')
		{
			if (strcasecmp(argv[0], "-stop") == 0)
				m_run = false;
			else if (strcasecmp(argv[0], "-trace") == 0)
				m_trace = true;
			else if (strcasecmp(argv[0], "-c") == 0)
			{
				m_ram_size = 64;
				m_devtype = HP41C;
			}
			else if (strcasecmp(argv[0], "-cv") == 0)
			{
				m_ram_size = 320;
				m_devtype = HP41CV;
			}
			else if (strcasecmp(argv[0], "-cx") == 0)
			{
				m_ram_size = 320;
				m_devtype = HP41CX;
			}
			else if (strcasecmp(argv[0], "-rom") == 0)
			{
				argc--;
				argv++;
				romfn = argv[0];
				if (!read_rom_file(romfn, m_trace))
					fatal(2, "unable to read ROM file '%s'\n", romfn);
			}
			else if (strcasecmp(argv[0], "-m_ram") == 0)
			{
				argc--;
				argv++;
				if (m_ramfn)
					fatal(1, "only one RAM file may be specified\n");
				m_ramfn = argv[0];
			}
			else if ((strcasecmp(argv[0], "-help") == 0) || (strcasecmp(argv[0], "--help") == 0) || (strcasecmp(argv[0], "-?") == 0)
				|| (strcasecmp(argv[0], "--?") == 0))
				fatal(1, NULL);
			else
				fatal(1, "unrecognized option '%s'\n", argv[0]);
		}
		else
		{
			if (rcfn)
				fatal(1, "only one profile may be specified\n");
			rcfn = argv[0];
		}
	}

	if (!rcfn)
	{
		rcfn = default_fn(buf, "rc");
		if (!read_rc_file(rcfn))
			cerr << "unable to read profile \'" << rcfn << '\'' << endl;
	}

	if (!romfn)
	{
		romfn = default_fn(buf, "_rom");
		if (!read_rom_file(romfn, m_trace))
			fatal(2, "unable to read ROM file '%s'\n", romfn);
	}

	init_ops();

	create_ram(0x000, 0x00f); /* status registers */
	create_ram(0x040, 0x0bf); /* extended function module */
	create_ram(0x0c0, 0x0c0 + m_ram_size - 1); /* main RAM */
	create_ram(0x201, 0x2ef); /* extended memory module 1 */
	create_ram(0x301, 0x3ef); /* extended memory module 2 */

	init_periphs();

	m_pf[LCD_DISPLAY] = &m_lcd;
	m_pf[HALFNUT] = &m_lcd_halfnut;
	m_pf[PHINEAS] = new pf_phineas(*this);

	init_cpu_registers();

	if (!m_ramfn)
	{
		m_ramfn = strdup(default_fn(buf, "_ram"));
		if (!read_ram_file())
			cerr << "unable to read RAM file \'" << m_ramfn << '\'' << endl;
	}

	m_io_count = 0;
}

int nsim::mainloop()
{
	m_run = true;
	debugger();
	return (0);
}
