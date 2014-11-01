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

 $Id: lcd.c 57 2003-10-29 03:09:15Z eric $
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

#include <iomanip>
#include <assert.h>
#include <memory.h>

#include "hpram.h"
#include "hplcd.h"
#include "nsim.h"

hplcd::hplcd(nsim& nutcore)
: display_enable(0)
, lcd_ann(0)
, lcd_a(DSIZE)
, lcd_b(DSIZE)
, lcd_c(DSIZE)
, m_nutcore(nutcore)
{
}

void hplcd::lcd_rot(digit *reg, dir_t dir)
{
	int i, t = reg[dir];

	if (dir == LEFT)
	{
		for (i = LEFT; i > 0; i--)
			reg[i] = reg[i - 1];
		reg[RIGHT] = t;
	}
	else
	{
		for (i = 0; i < LEFT; i++)
			reg[i] = reg[i + 1];
		reg[LEFT] = t;
	}
}

void hplcd::lcd_rd(regid_t reg, int chars, dir_t dir)
{
	int i, j;
	j = 0;

	for (i = 0; i < chars; i++)
	{
		if (reg & A)
		{
			m_nutcore.get_c()[j++] = lcd_a[dir];
			lcd_rot(&lcd_a[0], dir);
		}
		if (reg & B)
		{
			m_nutcore.get_c()[j++] = lcd_b[dir];
			lcd_rot(&lcd_b[0], dir);
		}
		if (reg & C)
		{
			m_nutcore.get_c()[j++] = lcd_c[dir];
			lcd_rot(&lcd_c[0], dir);
		}
	}
}

void hplcd::lcd_wr(regid_t reg, int chars, dir_t dir)
{
	int i, j;
	j = 0;
	for (i = 0; i < chars; i++)
	{
		if (reg & A)
		{
			lcd_rot(&lcd_a[0], (dir_t)(LEFT - dir));
			lcd_a[dir] = m_nutcore.get_c()[j++];
		}
		if (reg & B)
		{
			lcd_rot(&lcd_b[0], (dir_t)(LEFT - dir));
			lcd_b[dir] = m_nutcore.get_c()[j++];
		}
		if (reg & C)
		{
			lcd_rot(&lcd_c[0], (dir_t)(LEFT - dir));
			lcd_c[dir] = m_nutcore.get_c()[j++] & 1;
		}
	}
}

void hplcd::lcd_rd_ann(void)
{
	m_nutcore.get_c()[2] = lcd_ann >> 8;
	m_nutcore.get_c()[1] = (lcd_ann >> 4) & 0x0f;
	m_nutcore.get_c()[0] = lcd_ann & 0x0f;
}

void hplcd::lcd_wr_ann(void)
{
	lcd_ann = (m_nutcore.get_c()[2] << 8) |
			(m_nutcore.get_c()[1] << 4) |
			m_nutcore.get_c()[0];
}

void hplcd::rd_n_fcn(int n)
{
	m_nutcore.get_c().zero();
	switch (n)
	{
	case 0x0:
		lcd_rd(A, 12, LEFT);
		break;
	case 0x1:
		lcd_rd(B, 12, LEFT);
		break;
	case 0x2:
		lcd_rd(C, 12, LEFT);
		break;
	case 0x3:
		lcd_rd(AB, 6, LEFT);
		break;
	case 0x4:
		lcd_rd(ABC, 4, LEFT);
		break;
	case 0x5:
		lcd_rd_ann();
		break;
	case 0x6:
		lcd_rd(C, 1, LEFT);
		break;
	case 0x7:
		lcd_rd(A, 1, RIGHT);
		break;
	case 0x8:
		lcd_rd(B, 1, RIGHT);
		break;
	case 0x9:
		lcd_rd(C, 1, RIGHT);
		break;
	case 0xa:
		lcd_rd(A, 1, LEFT);
		break;
	case 0xb:
		lcd_rd(B, 1, LEFT);
		break;
	case 0xc:
		lcd_rd(AB, 1, RIGHT);
		break;
	case 0xd:
		lcd_rd(AB, 1, LEFT);
		break;
	case 0xe:
		lcd_rd(ABC, 1, RIGHT);
		break;
	case 0xf:
		lcd_rd(ABC, 1, LEFT);
		break;
	}
}

void hplcd::wr_n_fcn(int n)
{
	switch (n)
	{
	case 0x0:
		lcd_wr(A, 12, LEFT);
		break;
	case 0x1:
		lcd_wr(B, 12, LEFT);
		break;
	case 0x2:
		lcd_wr(C, 12, LEFT);
		break;
	case 0x3:
		lcd_wr(AB, 6, LEFT);
		break;
	case 0x4:
		lcd_wr(ABC, 4, LEFT);
		break;
	case 0x5:
		lcd_wr(AB, 6, RIGHT);
		break;
	case 0x6:
		lcd_wr(ABC, 4, RIGHT);
		break;
	case 0x7:
		lcd_wr(A, 1, LEFT);
		break;
	case 0x8:
		lcd_wr(B, 1, LEFT);
		break;
	case 0x9:
		lcd_wr(C, 1, LEFT);
		break;
	case 0xa:
		lcd_wr(A, 1, RIGHT);
		break;
	case 0xb:
		lcd_wr(B, 1, RIGHT);
		break;
	case 0xc:
		lcd_wr(C, 1, RIGHT);
		break;
	case 0xd:
		lcd_wr(AB, 1, RIGHT);
		break;
	case 0xe:
		lcd_wr(ABC, 1, LEFT);
		break;
	case 0xf:
		lcd_wr(ABC, 1, RIGHT);
		break;
	}
}

void hplcd::wr_fcn(void)
{

	lcd_wr_ann();
}

bool hplcd::load_fcn(char *buf)
{
	bool ok = true;

	switch (buf[0])
	{
	case 'e':
		display_enable = (buf[3] == 'e');
		break;
	case 'a':
		ok = lcd_a.parse_reg(buf);
		break;
	case 'b':
		ok = lcd_b.parse_reg(buf);
		break;
	case 'c':
		ok = lcd_c.parse_reg(buf);
		break;
	case 'f':
		ok = m_nutcore.parse_hex(&buf, &lcd_ann, 3);
		break;
	default:
		ok = false;
	}

	return ok;//todo: (1);
}

void hplcd::save_fcn(ostream &f)
{
	f << prefix << "-e: " << (char)(display_enable ? 'e' : 'd') << endl
	  << prefix << "-a:" << lcd_a << endl
	  << prefix << "-b:" << lcd_b << endl
	  << prefix << "-c:" << lcd_c << endl
	  << prefix << "-f: " << hex << setw(3) << setfill('0') << (unsigned)lcd_ann << endl;
}

hplcd_halfnut::hplcd_halfnut(nsim& nutcore)
:m_nutcore(nutcore)
{

}

void hplcd_halfnut::rd_n_fcn(int n)
{
}

void hplcd_halfnut::wr_n_fcn(int n)
{
}

void hplcd_halfnut::wr_fcn(void)
{
}

bool hplcd_halfnut::load_fcn(char *buf)
{
	return (0);
}

void hplcd_halfnut::save_fcn(ostream &f)
{
}

int hplcd::row_map[8] = { 0x40, 0x50, 0x20, 0x30, 0x60, -1, -1, -1 };

int hplcd::punct_map[4] = { ' ', '.', ':', ',' };

const unsigned short* hplcd::display_to_buf(void)
{
	static unsigned short buf[DSIZE];
	int i,b;
	int row;

	if (display_enable)
	{
		for (b=0, i = DSIZE - 1; i >= 0; i--, b++)
		{
			row = (lcd_b[i] & 3) | (lcd_c[i] << 2); // 0-7
			buf[b] =  (row << 4) + lcd_a[i];

			if(buf[b] > 0x3F)
			{
				if(buf[b] > 0x100 && buf[i] < 0x110)
					buf[b] -= 0xC0;
			}

			 buf[b] += ((lcd_b[i] >> 2) << 8);
		}
	} else for (i = 0; i < DSIZE; i++) buf[i] = 0x20;
	return buf;
}

// ###################################################

char *hplcd::append_ann(char *s, int b, const char *s2)
{
	while (*s2)
	{
		*s++ = b ? *s2 : ' ';
		s2++;
	}
	return (s);
}

const char* hplcd::ann_to_buf(char *buf)
{
	char *s = buf;
	*s=0;
	if (display_enable)
	{
		s = append_ann(s, lcd_ann & ann_BAT, "BAT ");
		s = append_ann(s, lcd_ann & ann_USER, "USER ");
		s = append_ann(s, lcd_ann & ann_G, "G");
		s = append_ann(s, lcd_ann & ann_RAD, "RAD ");
		s = append_ann(s, lcd_ann & ann_SHIFT, "SHIFT ");
		s = append_ann(s, lcd_ann & ann_0, "0");
		s = append_ann(s, lcd_ann & ann_1, "1");
		s = append_ann(s, lcd_ann & ann_2, "2");
		s = append_ann(s, lcd_ann & ann_3, "3");
		s = append_ann(s, lcd_ann & ann_4, "4");
		s = append_ann(s, lcd_ann & ann_PRGM, " PRGM");
		s = append_ann(s, lcd_ann & ann_ALPHA, " ALPHA");
	}
	*s++ = '\0';
	return (buf);
}

const char *hplcd::display_to_buf(char *buf)
{
	int i;
	int row;
	char *s = buf;

	if (display_enable)
	{
		for (i = DSIZE - 1; i >= 0; i--)
		{
			row = (lcd_b[i] & 3) | (lcd_c[i] << 2);
			if (row_map[row] == -1)
				*s++ = ' ';
			else
				*s++ = row_map[row] + lcd_a[i];
			*s++ = punct_map[lcd_b[i] >> 2];
		}
	}
	*s++ = '\0';
	return (buf);
}



void hplcd::show_display(void)
{
	char buf[80];

	cout << "LCD " << (enabled() ? "on" : "off")
		 << " ["<< display_to_buf(buf) << "], ";
	cout << "ann"
		 << " [" << ann_to_buf(buf) << ']' << endl;
}

