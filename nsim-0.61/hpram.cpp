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
 * hpram.cpp
 *
 *  Created on: 14.08.2014
 *      Author: juergen
 */

#include "hpram.h"
#include <assert.h>
#include <iomanip>
#include <cstring>

reg::reg(unsigned wsize)
:m_wsize(wsize)
{
	m_data = new digit[m_wsize]();
}
reg::~reg()
{
	delete [] m_data;
}

reg::reg(const digit *d, unsigned wsize)
:reg(wsize)
 {
	memcpy(m_data, d, m_wsize);
 }

reg::reg(const reg& op)
:reg((const digit*)op, op.size())
{
}

digit& reg::operator [] (unsigned i)
{
	assert(i<m_wsize);
	m_data[i] &= 0xF;
	return m_data[i];
}

reg& reg::operator = (const reg& src)
{
	assert ( m_wsize == src.size());
	memcpy(m_data, (const digit*)src, m_wsize);
	return *this;
}

void reg::zero(void)
{
	memset(m_data, 0, m_wsize);
}

ostream& operator << (ostream& os, const reg& reg)
{
	os << setfill('0');
	for(int i = reg.size()-1; i >= 0; i--)
		os << hex << setw(1) << (uint16_t)reg.m_data[i];
	return os;
}

istream& operator >> (istream& is, reg& reg)
{
	char c[2];

	assert( 2 == is.readsome(static_cast<char*>(c),2) && c[0] == ':' && c[1] == ' ');

	for(int i = reg.size()-1; i >= 0; i--)
		is >> hex >> setw(1) >> reg[i];
	return is;
}

ostream& operator << (ostream& os, const hpram& ram)
{
	os << setfill('0');
	for(address i = 0; i < ram.m_max; i++)
		if(ram.exists(i))
			os << hex << setw(3) << i << ram.m_ram[i] << endl;
	return os;
}

void reg::rot (direction_t dir)
{
	digit tmp;
	digit *src;
	digit *tgt;

	if (dir == LEFT)
	{
		tgt = m_data+size()-1;
		src = tgt -1;
		tmp = *tgt;
		do {
			*tgt-- = *src--;
		} while(tgt > m_data);
		*tgt = tmp;
	}
	else
	{
		tgt = m_data;
		src = tgt +1;
		tmp = *tgt;
		do {
			*tgt++ = *src++;
		} while(tgt < m_data+size());
		*tgt = tmp;
	}
}

bool reg::parse_reg(char *buf)
{
	unsigned i, t;
	char *s;

	s = strchr(buf, ':');	// skip label
	if (s)
		buf = s + 1;

	while (*buf == ' ')		// skip spaces
		buf++;

	if (strlen(buf) < size())	// no value
		return false;

	for (i = 0; i < size(); i++)
	{
		if (sscanf(buf, "%1x", &t) != 1)
			return (0);
		m_data[size() - 1 - i] = t;
		buf++;
	}

	return true;
}


hpram::hpram(address max)
:m_max(max)
{
	m_ram = new reg[m_max];
	m_exists = new uint8_t[m_max >> 3]();
}

hpram::~hpram()
{
	delete [] m_ram;
	delete [] m_exists;
}

bool hpram::exists(address addr) const
{
	assert(addr < m_max);
	return m_exists[addr>>3] & (1 << (addr&7));
}


reg& hpram::operator [] (address addr)
{
	assert(exists(addr));
	return m_ram[addr];
}

void hpram::reset(address first, address last)
{
	for (int i = first; i <= last; i++)
	{
		assert(i < m_max);
		m_exists[i>>3] |= (1 << (i & 7));
		m_ram[i].zero();
	}
}
