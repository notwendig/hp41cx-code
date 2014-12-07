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
#ifndef __NEWTPHINEAS_
#define  __NEWTPHINEAS_

#include "NewTPeriphery.h"
#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>
#include <signal.h>
#include <time.h>
#include <sys/time.h>

namespace NEWT {

/*
 * Phineas clock chip in Time Module and 41CX
 */
#define CLOCKID CLOCK_REALTIME
#define SIG SIGALRM //SIGRTMIN
#define HZ10240 9765625LL		// periode 1/10240Hz in nanosec.

class NewTPhineas: public NewTPeriphery
{
public:

	NewTPhineas(address_t start, address_t size);
	~NewTPhineas();

	virtual const Register& get(address_t addr);
	virtual void  set(address_t addr, const Register& c);
	virtual pstatus_t st(bool seldev) const;

	typedef enum {
		ALMA	= 0x0001,	//  0 A valid compare flag. 1 on match.
		DTZA	= 0x0002,	//  1 Set on overflow (or decrement of 10's complement) Clock A
		ALMB	= 0x0004,	//  2 B valid compare flag. 1 on match.
		DTZB	= 0x0008,	//  3 Set on overflow (or decrement of 10's complement) Clock B
		DTZIT	= 0x0010,	//  4 Set by terminal count state of Interval Timer
		PUS		= 0x0020,	//  5 Low Power or Vcc applied

		CKAEN	= 0x0040,	//  6 Enables Clock A increment
		CKBEN	= 0x0080,	//  7 Enables Clock B increment
		ALAEN	= 0x0100,	//  8 Enable comparator locic between Alarm A and Clock A
		ALBEN	= 0x0200,	//  9 Enable comparator locic between Alarm B and Clock B
		ITEN	= 0x0400,	// 10 Enables interval Timer incrementing and comparator locic
		TESTA	= 0x0800,	// 11 Enable testmode A
		TESTB	= 0x1000,	// 12 Enable testmode B
		//-------------------------------------------------------
		ALM	    = 0x1000,	// 12	82182A	?ALM	Alarm
		SER		= 0x2000	// 13	all		?SER 	Service Request
	} PHINEASFLG_t;

	friend ostream& operator << (ostream& os, const PHINEASFLG_t flg);
	friend istream& operator >> (istream& is,       NewTPhineas& opj);
	friend ostream& operator << (ostream& os, const NewTPhineas& obj);

protected:
	typedef enum {TIMER_A , TIMER_B, TIMER_MAX } hptimer_t;
	hptimer_t timer_reg_sel;
	long long host_timer(void);
	regvalue_t bcd(long long val);
	long long dec(regvalue_t val);
	int sec_wakeup;
	int min_wakeup;
	unsigned	timer_status_;
	regvalue_t accuracy_factor;
	unsigned	interval_timer_;
	unsigned	interval_;

	long long  clock_decr   [TIMER_MAX];
	long long  clock_reg    [TIMER_MAX];
	regvalue_t alarm_reg    [TIMER_MAX];
	regvalue_t timer_scratch[TIMER_MAX];
private:

	void timer();			// increment interval timer 1/10sec timer
	void start_timer(void);	// start 1/10 sec interval timer
	void stop_timer(void);	// stop 1/10 sec interval timer
	static NewTPhineas* pPhineas_;	// self referenz for interrupt handler
	static void handler(int sig, siginfo_t *si, void *uc); // timer int.handler

	// pthread timer variables
	timer_t timerid_;		// pthread timer
	struct sigevent sev_;
	struct itimerspec its_;
	long long freq_nanosecs_;
	sigset_t mask_;
	struct sigaction sa_;
};

} // namespace NEWT

#endif /* __NEWTPHINEAS_ */
