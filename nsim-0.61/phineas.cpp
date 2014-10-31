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

 $Id: phineas.c 57 2003-10-29 03:09:15Z eric $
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

/*
 * Phineas clock chip in Time Module and 41CX
 */

#include "hpram.h"
#include "nsim.h"
#include "phineas.h"

void pf_phineas::rd_n_fcn(int n)
{
	switch (n)
	{
	case 0x0: /* 038: RTIME */
		m_nutcore.get_c() = clock_reg[timer_reg_sel];
		break;
	case 0x1: /* 078: RTIMEST */
		m_nutcore.get_c() = clock_reg[timer_reg_sel];
		/* start correction count ??? */
		break;
	case 0x2: /* 0b8: RALM */
		m_nutcore.get_c() = alarm_reg[timer_reg_sel];
		break;
	case 0x3: /* 0f8: RSTS */
		m_nutcore.get_c() = timer_reg_sel ? accuracy_factor : timer_status;
		break;
	case 0x4: /* 138: RSCR */
		m_nutcore.get_c() = timer_scratch;
		break;
	case 0x5: /* 178: RINT */
		m_nutcore.get_c() = interval_timer;
		break;
	case 0x6: /* 1b8: ??? */
	case 0x7: /* 1f8: ??? */
	case 0x8: /* 238: ??? */
	case 0x9: /* 278: ??? */
	case 0xa: /* 2b8: ??? */
	case 0xb: /* 2f8: ??? */
	case 0xc: /* 338: ??? */
	case 0xd: /* 378: ??? */
	case 0xe: /* 3b8: ??? */
	case 0xf: /* 3f8: ??? */
		m_nutcore.get_c().zero();
		break;
	}
}

void pf_phineas::wr_n_fcn(int n)
{
	switch (n)
	{
	case 0x0: /* 028: WTIME   write C to clock register */
		clock_reg[timer_reg_sel] = m_nutcore.get_c();
		clock_decr[timer_reg_sel] = 0;
		break;
	case 0x1: /* 068: WTIME-  write C to clock register and set to decr */
		clock_reg[timer_reg_sel] = m_nutcore.get_c();
		clock_decr[timer_reg_sel] = 1;
		break;
	case 0x2: /* 0a8: WALM    write C to alarm register */
		alarm_reg[timer_reg_sel] = m_nutcore.get_c();
		break;
	case 0x3: /* 0e8: WSTS */
		timer_reg_sel ? accuracy_factor : timer_status = m_nutcore.get_c();
		break;
	case 0x4: /* 128: WSCR    write C to scratch register */
		timer_scratch = m_nutcore.get_c();
		break;
	case 0x5: /* 168: WINTST  write C to interval timer and start */
		interval_timer = m_nutcore.get_c();
		interval_running = 1;
		break;
	case 0x6: /* 1a8: ??? */
		break;
	case 0x7: /* 1e8: STPINT  stop interval timer */
		interval_running = 0;
		break;
	case 0x8: /* 228: WKUPOFF */
		if (timer_reg_sel == TIMER_A)
			sec_wakeup = 0;
		else
			min_wakeup = 0;
		break;
	case 0x9: /* 268: WKUPON */
		//todo: ??? break;
		if (timer_reg_sel == TIMER_A)
			sec_wakeup = 1;
		else
			min_wakeup = 1;
		break;
	case 0xa: /* 2a8: ALMOFF */
		alarm_enable[timer_reg_sel] = 0;
		break;
	case 0xb: /* 2e8: ALMON */
		alarm_enable[timer_reg_sel] = 1;
		break;
	case 0xc: /* 328: STOPC */
		clock_enable[timer_reg_sel] = 0;
		break;
	case 0xd: /* 368: STARTC */
		clock_enable[timer_reg_sel] = 1;
		break;
	case 0xe: /* 3a8: TIMER=A */
		timer_reg_sel = TIMER_A;
		break;
	case 0xf: /* 3e8: TIMER=B */
		timer_reg_sel = TIMER_B;
		break;
	}
}

void pf_phineas::wr_fcn(void)
{
	/* don't do anything?  write selected register? */
}

pf_phineas::pf_phineas(nsim &nutcore)
:m_nutcore(nutcore)
,timer_reg_sel(TIMER_A), sec_wakeup(0), min_wakeup(0), interval_running(0)
{
	int t;

	for (t = 0; t < TIMER_MAX; t++)
	{
		clock_enable[t] = 0;
		alarm_enable[t] = 0;
		clock_decr[t] = 0;
		clock_reg[t].zero();
		alarm_reg[t].zero();
	}
	timer_status.zero();
	accuracy_factor.zero();
	interval_timer.zero();
	timer_scratch.zero();
}

