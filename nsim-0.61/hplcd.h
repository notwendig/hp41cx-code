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

 $Id: lcd.h 57 2003-10-29 03:09:15Z eric $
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

#ifndef _HPLCD_H_
#define  _HPLCD_H_

#define LCD_DISPLAY 0xfd
#define HALFNUT     0x10

#include "ifpf.h"

#define DSIZE 12

class nsim;

typedef enum {
        ann_NONE = 0,
		ann_BAT  = 0x800,
		ann_USER  = 0x400,
		ann_G = 0x200,
		ann_RAD  = 0x100,
		ann_SHIFT  = 0x080,
		ann_0 = 0x040,
		ann_1 = 0x020,
		ann_2 = 0x010,
		ann_3 = 0x008,
		ann_4 = 0x004,
		ann_PRGM = 0x002,
		ann_ALPHA = 0x001
	} ann_t;

class hplcd: public if_pf
{
public:
	hplcd(nsim& nutcore);
	void rd_n_fcn(int);
	void wr_n_fcn(int);
	void wr_fcn(void);
	void save_fcn(ostream &f);
    bool load_fcn(char *buf);

	bool enabled(void) const
	{
		return display_enable;
	}
	void enable(bool to)
	{
		display_enable = to;
	}

    ann_t ann_to_buf(void) const { return (ann_t) lcd_ann;}
    const char *ann_to_buf(char *buf);

    const unsigned short *display_to_buf(void);
    const char *display_to_buf(char *buf);

    void show_display(void);

protected:
	static int row_map[8];
	static int punct_map[4];

	typedef enum
	{
		RIGHT, LEFT = (DSIZE - 1)
	} dir_t;
	typedef enum
	{
		A = 1, B = 2, C = 4, AB = A | B, ABC = A | B | C
	} regid_t;

	char* append_ann(char *s, int b, const char *s2);

	void lcd_rd(regid_t reg, int chars, dir_t dir);
	void lcd_wr(regid_t reg, int chars, dir_t dir);
	void lcd_rot(digit *reg, dir_t dir);
	void lcd_rd_ann(void);
	void lcd_wr_ann(void);

	bool display_enable;
	address lcd_ann;
	reg lcd_a;
	reg lcd_b;
	reg lcd_c;
	nsim& m_nutcore;
};

class hplcd_halfnut: public if_pf
{
public:
	explicit hplcd_halfnut(nsim &nutcore);
	void rd_n_fcn(int);
	void wr_n_fcn(int);
	void wr_fcn(void);
	void save_fcn(ostream &f);
    bool load_fcn(char *buf);
private:
	nsim& m_nutcore;
};

#endif	/* _HPLCD_H */
