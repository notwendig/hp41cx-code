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
 * hpram.h
 *
 *  Created on: 14.08.2014
 *      Author: juergen
 */

#ifndef HPRAM_H_
#define HPRAM_H_
#include <iostream>

using namespace std;
#define WSIZE 14

typedef uint16_t address;  /* 16-bit unsigned */
typedef uint8_t digit;


class reg
{
public:
	explicit reg(unsigned wsize=WSIZE);
	explicit reg(const digit *d, unsigned wsize);
	explicit reg(const reg&);
	~reg();

	digit& operator [] (unsigned i);
	operator const digit*(void) const { return m_data;}
	reg& operator = (const reg& from);
	void zero(void);
	bool isnull()const;
	unsigned size(void) const {return m_wsize;}
	friend ostream& operator << (ostream& os, const reg& reg);
	friend istream& operator >> (istream& is, reg& reg);

	typedef enum {
		LEFT,
		RIGHT
	}direction_t;
	void rot (direction_t dir);

	bool parse_reg(char *buf);

protected:
	unsigned m_wsize;
	digit *m_data;
};

class hpram
{
public:
	hpram(address max);
	virtual ~hpram();
	bool exists(address i) const;
	reg& operator [] (address addr);
	void reset(address first, address last);
	friend ostream& operator << (ostream& os, const hpram& ram);
protected:
	const address m_max;
	uint8_t	*m_exists;
	reg 	*m_ram;
};

#endif /* HPRAM_H_ */
