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

 $Id: rom.c 59 2003-11-07 02:48:10Z eric $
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



#include "hpram.h"
#include "nsim.h"
#include "hprom.h"
//#include "hpnsim.h"

#include <memory.h>
#include <assert.h>
#include <fstream>

#ifndef NULL
#define NULL ((void *) 0)
#endif

hprom::RomPage::RomPage()
{
	memset(ucode, 0, sizeof(ucode));
	memset(bpt, 0, sizeof(bpt));
	memset(source, 0, sizeof(source));
}

hprom::hprom(void)
{
	int b, p;
	for (p = 0; p < MAX_PAGE; p++)
	{
		active_bank[p] = 0; /* all ROMs start with bank 0 selected */
		for (b = 0; b < MAX_BANK; b++)
		{
			rom[p][b] = 0;
		}
	}
}

hprom::~hprom(void)
{
	int p, b;
	for (p = 0; p < MAX_PAGE; p++)
		for (b = 0; b < MAX_BANK; b++)
		{
			if(rom[p][b])
				delete rom[p][b];
		}
}

void hprom::alloc_page(int page, int bank)
{
	int o;
	assert(rom[page][bank] == 0);
	rom[page][bank] = new RomPage;

	if (!rom[page][bank])
		throw("fatal(2, \"memory allocation failed\n");

	for (o = 0; o < PAGE_SIZE; o++)
		rom[page][bank]->bpt[o] = 1;
}

void hprom::set_ucode(address a, int b, romword val)
{
	int p = a / PAGE_SIZE; /* counting on the compiler to do this efficiently */
	if (!rom[p][b])
		alloc_page(p, b);
	rom[p][b]->ucode[a % PAGE_SIZE] = val & 0x3FF;
}

void hprom::set_bpt(address a, int b, bool val)
{
	int p = a / PAGE_SIZE; /* counting on the compiler to do this efficiently */
	if (!rom[p][b])
		alloc_page(p, b);
	rom[p][b]->bpt[a % PAGE_SIZE] = val;
}

void hprom::set_source(address a, int b, char *val)
{
	int p = a / PAGE_SIZE; /* counting on the compiler to do this efficiently */
	if (!rom[p][b])
		alloc_page(p, b);
	rom[p][b]->source[a % PAGE_SIZE] = val;
}

static ofstream tr("/tmp/Nsim.txt");

#define EMBED_BREAKPOINT  asm volatile ("int3;")

class  HPThread;
extern HPThread *hp41;

romword hprom::get_ucode(address a)
{
	static int cur = 0;

	romword ret = 0;
	int p = a / PAGE_SIZE; /* counting on the compiler to do this efficiently */
	RomPage *page = rom[p][active_bank[p]];
	if (page)
		ret = (page->ucode[a % PAGE_SIZE]);
#ifdef BREAK
	if(cur == BREAK)
		EMBED_BREAKPOINT;
#endif
	tr  << dec << setw(6) << cur << ", a=" << hex << setw(4) << a << ", o=" << hex << setw(3) << (int)ret << /*", r="<< *hp41 <<*/ endl;
	cur++;
	cerr << "a=" << hex << a << ", o=" << hex << ret << endl;

	return ret;
}

romword hprom::get_ucode1(address a)
{

	romword ret = 0;
	int p = a / PAGE_SIZE; /* counting on the compiler to do this efficiently */
	RomPage *page = rom[p][active_bank[p]];
	if (page)
		ret = (page->ucode[a % PAGE_SIZE]);
	return ret;
}
int hprom::get_bpt(address a)
{
	int p = a / PAGE_SIZE; /* counting on the compiler to do this efficiently */
	RomPage *page = rom[p][active_bank[p]];
	if (page)
		return (page->bpt[a % PAGE_SIZE]);
	else
		return (1);
}

char *hprom::get_source(address a)
{
	int p = a / PAGE_SIZE; /* counting on the compiler to do this efficiently */
	RomPage *page = rom[p][active_bank[p]];
	if (page)
		return (page->source[a % PAGE_SIZE]);
	else
		return (NULL);
}

void hprom::select_bank(address a, int b)
{
	/* change active bank only if requested bank actually exists */
	int p = a / PAGE_SIZE; /* counting on the compiler to do this efficiently */
	if (rom[p][b])
		active_bank[p] = b;
}
