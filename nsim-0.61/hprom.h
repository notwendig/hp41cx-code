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

 $Id: rom.h 57 2003-10-29 03:09:15Z eric $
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
#ifndef _HPROM_H_
#define  _HPROM_H_

#define MAX_BANK 2
#define MAX_PAGE 16
#define PAGE_SIZE 4096
#define MAX_ROM 65536

class hprom
{
    class RomPage
    {
        friend hprom;
    public:
        RomPage();

    protected:
        romword ucode[PAGE_SIZE];
        bool bpt[PAGE_SIZE];
        char *source[PAGE_SIZE];
    };

public:
    hprom();
    ~hprom();
    void set_ucode(address a, int b, romword val);
    void set_bpt(address a, int b, bool val);
    void set_source(address a, int b, char *val);

    romword get_ucode(address a);
    romword get_ucode1(address a);
    int get_bpt(address a);
    char *get_source(address a);

    void select_bank(address a, int b);
protected:
    void alloc_page(int page, int bank);
    RomPage* rom[MAX_PAGE][MAX_BANK];
    int active_bank[MAX_PAGE];
private:
};

#endif /*  _HPROM_H_ */

