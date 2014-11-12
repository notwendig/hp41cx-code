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

class NewTPhineas: public NewTPeriphery
{
public:
	NewTPhineas(address_t start, address_t size);

	virtual const Register& get(address_t addr);
	virtual void  set(address_t addr, const Register& c);

	void	clock(void);
protected:
	int timer_reg_sel;

	int clock_enable [TIMER_MAX];
	int alarm_enable [TIMER_MAX];
	int clock_decr [TIMER_MAX];  /* count up */
	int sec_wakeup;
	int min_wakeup;
	int interval_running;

	Register clock_reg [TIMER_MAX];
	Register alarm_reg [TIMER_MAX];
	Register timer_status;
	Register accuracy_factor;
	Register interval_timer;
	Register timer_scratch;
};

} // namespace NEWT
