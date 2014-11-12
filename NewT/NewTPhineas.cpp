/*
 * Phineas clock chip in Time Module and 41CX
 */

#include "NewTPhineas.h"
namespace NEWT {

/*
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
*/

void	NewTPhineas::clock(void)
{
	if(timer_status & CKAEN)
	{
		clock_reg[0]++;

	}
	if(timer_status & CKBEN)
	{
		clock_reg[1]++;

	}
}

Register NewTPhineas::bcd(int digits, regvalue_t val)
{
	Register res;
	int cy = 0;
	for(int i = 0; i < digits; i++)
	{
		uint8_t d = (val & 0xF) + cy;
		val >>= 4;
		if( d >= 10)
		{
			cy = 1;
			d -= 10;
		}
		res.set(i,d);
	}
	return res;
}

//void pf_phineas::rd_n_fcn(int n)
const Register& NewTPhineas::get(address_t addr)
{

	int n = addr & 0xF;
	static Register c;

	switch (n)
	{
	case 0x0: /* 038: RTIME */
		c = bcd(5,clock_reg[timer_reg_sel]);
		break;
	case 0x1: /* 078: RTIMEST */
		c = clock_reg[timer_reg_sel];
		/* start correction count ??? */
		break;
	case 0x2: /* 0b8: RALM */
		c = alarm_reg[timer_reg_sel];
		break;
	case 0x3: /* 0f8: RSTS */
		c = timer_reg_sel ? accuracy_factor : timer_status;
		break;
	case 0x4: /* 138: RSCR */
		c = timer_scratch;
		break;
	case 0x5: /* 178: RINT */
		c = bcd(5,interval_timer);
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
		c = 0;
		break;
	}
	return c;
}

void  NewTPhineas::set(address_t addr, const Register& c)
{
	int n = addr & 0xF;
	switch (n)
	{
	case 0x0: /* 028: WTIME   write C to clock register */
		clock_reg[timer_reg_sel] = c;
		clock_decr[timer_reg_sel] = 0;
		break;
	case 0x1: /* 068: WTIME-  write C to clock register and set to decr */
		clock_reg[timer_reg_sel] = c;
		clock_decr[timer_reg_sel] = 1;
		break;
	case 0x2: /* 0a8: WALM    write C to alarm register */
		alarm_reg[timer_reg_sel] = c;
		break;
	case 0x3: /* 0e8: WSTS */
		timer_reg_sel ? accuracy_factor : timer_status = c;
		break;
	case 0x4: /* 128: WSCR    write C to scratch register */
		timer_scratch = c;
		break;
	case 0x5: /* 168: WINTST  write C to interval timer and start */
		interval_timer = c;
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

NewTPhineas::NewTPhineas(address_t  start, address_t size)
:NewTPeriphery( start, size)
,timer_reg_sel(TIMER_A), sec_wakeup(0), min_wakeup(0), interval_running(0)
{
	int t;

	for (t = 0; t < TIMER_MAX; t++)
	{
		clock_enable[t] = 0;
		alarm_enable[t] = 0;
		clock_decr[t] = 0;
		clock_reg[t] = 0;
		alarm_reg[t] = 0;
	}
	timer_status = 0;
	accuracy_factor = 0;
	interval_timer = 0;
	timer_scratch = 0;
}

} // namespace NEWT
