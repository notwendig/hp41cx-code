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

$Id: phineas.h 57 2003-10-29 03:09:15Z eric $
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

#include "NewTPeriphery.h"

namespace NEWT {
/*
 * Phineas clock chip in Time Module and 41CX
 */

#define TIMER_MAX 2
#define TIMER_A 0
#define TIMER_B 1

typedef enum {
	ALMA	= 0x0001,	// A valid compare flag. 1 on match.
	DTZA	= 0x0002,	// Set on overflow (or decrement of 10's complement) Clock A
	ALMB	= 0x0004,	// B valid compare flag. 1 on match.
	DTZB	= 0x0008,	// Set on overflow (or decrement of 10's complement) Clock B
	DTZIT	= 0x0010,	// Set by terminal count state of Interval Timer
	PUS		= 0x0020,	// Low Power or Vcc applied
	CKAEN	= 0x0040,	// Enables Clock A increment
	CKBEN	= 0x0080,	// Enables Clock B increment
	ALAEN	= 0x0100,	// Enable comparator locic between Alarm A and Clock A
	ALBEN	= 0x0200,	// Enable comparator locic between Alarm B and Clock B
	ITEN	= 0x0400,	// Enables interval Timer incrementing and comparator locic
	TESTA	= 0x0800,	// Enable testmode A
	TESTB	= 0x1000	// Enable testmode B
} PHINEASFLG_t;

class NewTPhineas: public NewTPeriphery
{
public:
	NewTPhineas(address_t start, address_t size);

	virtual const Register& get(address_t addr);
	virtual void  set(address_t addr, const Register& c);

	void	clock(void);
protected:
	Register bcd(int digits, regvalue_t val);
	int timer_reg_sel;

	int clock_enable [TIMER_MAX];
	int alarm_enable [TIMER_MAX];
	int clock_decr [TIMER_MAX];  /* count up */
	int sec_wakeup;
	int min_wakeup;
	int interval_running;

	regvalue_t clock_reg [TIMER_MAX];
	regvalue_t alarm_reg [TIMER_MAX];
	regvalue_t timer_status;
	regvalue_t accuracy_factor;
	regvalue_t interval_timer;
	regvalue_t timer_scratch;
};

} // namespace NEWT
