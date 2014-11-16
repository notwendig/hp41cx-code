/*
 * Phineas clock chip in Time Module and 41CX
 */

#include "NewTPhineas.h"
#include <sstream>
#include <iomanip>

namespace NEWT {

uint16_t	NewTPhineas::st(void) const
{
	return 	(timer_status_ & (ALM | ALMA | DTZA| ALMB | DTZB | DTZIT | PUS) ? SER : 0) |
			(timer_status_ & (ALM | ALMA | DTZA| ALMB ) ? ALM :0);
}

bool NewTPhineas::clock()
{
	if(timer_status_ & ITEN)
	{
		if(++interval_timer_ >= interval_)
		{
			timer_status_ |= DTZIT;
			interval_timer_ = 0;
			cerr << "interval" << endl;
		}
		else
			interval_timer_ &= 0xFFFFF;
	}

	if(timer_status_ & CKAEN)
	{
		clock_reg[TIMER_A]++;
		if(timer_status_ & ALAEN && clock_reg[TIMER_A] == alarm_reg[TIMER_A])
		{
			timer_status_ |= ALMA;
		}
	}

	if(timer_status_ & CKBEN)
	{
		clock_reg[TIMER_B]++;
		if(timer_status_ & ALBEN && clock_reg[TIMER_B] == alarm_reg[TIMER_B])
		{
			timer_status_ |= ALMB;
		}
	}
	return st()? true:false;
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

regvalue_t NewTPhineas::bin(int digits, Register val)
{
	regvalue_t res = 0;

	for(int i = digits-1; i>=0; i--)
	{
		res *= 10;
		res += val.get(i);
	}
	return res;
}

const Register& NewTPhineas::get(address_t addr)
{

	int n = addr & 0xF;
	static Register c;
	switch (n)
	{
	case 0x0: /* 038: RTIME */
		c = bcd(14, clock_reg[timer_reg_sel]);
		break;
	case 0x1: /* 078: RTIMEST */
		c = bcd(14, clock_reg[timer_reg_sel]);
		/* start correction count ??? */
		break;
	case 0x2: /* 0b8: RALM */
		c = bcd(14, alarm_reg[timer_reg_sel]);
		break;
	case 0x3: /* 0f8: RSTS */
		if(timer_reg_sel == TIMER_A)
			c = timer_status_;
		else
			c = accuracy_factor;
		break;
	case 0x4: /* 138: RSCR */
		c = timer_scratch;
		break;
	case 0x5: /* 178: RINT */
		c = bcd(5, interval_timer_);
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
		clock_reg[timer_reg_sel] = bin(14, c);
		clock_decr[timer_reg_sel] = 0;
		break;
	case 0x1: /* 068: WTIME-  write C to clock register and set to decr */
		clock_reg[timer_reg_sel] = bin(14, c);
		clock_decr[timer_reg_sel] = 1;
		break;
	case 0x2: /* 0a8: WALM    write C to alarm register */
		alarm_reg[timer_reg_sel] = bin(14, c);
		break;
	case 0x3: /* 0e8: WSTS */
		if( timer_reg_sel == TIMER_A)
		{
			unsigned tmp = ~0x3F | (c & 0x3F);
			timer_status_ &= tmp;
		}
		else
			accuracy_factor = c;
		break;
	case 0x4: /* 128: WSCR    write C to scratch register */
		timer_scratch = c;
		break;
	case 0x5: /* 168: WINTST  write C to interval timer and start */
		interval_ = bin(5,c);
		interval_timer_ = 0;
		timer_status_ |= ITEN;
		break;
	case 0x6: /* 1a8: ??? */
		break;
	case 0x7: /* 1e8: STPINT  stop interval timer */
		timer_status_ &= ~ITEN;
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
		timer_status_ &= timer_reg_sel == TIMER_A ? ~ALAEN:~CKBEN;
		break;
	case 0xb: /* 2e8: ALMON */
		timer_status_ |= timer_reg_sel == TIMER_A ? ALAEN:CKBEN;
		break;
	case 0xc: /* 328: STOPC */
		timer_status_ &= timer_reg_sel == TIMER_A ? ~CKAEN:~CKBEN;
		break;
	case 0xd: /* 368: STARTC */
		timer_status_ |= timer_reg_sel == TIMER_A ? CKAEN:CKBEN;
		break;
	case 0xe: /* 3a8: TIMER=A */
		timer_reg_sel = TIMER_A;
		break;
	case 0xf: /* 3e8: TIMER=B */
		timer_reg_sel = TIMER_B;
		break;
	}
}

NewTPhineas::NewTPhineas( address_t  start, address_t size)
:NewTPeriphery( start, size)
, timer_reg_sel(TIMER_A)
, sec_wakeup(0)
, min_wakeup(0)
, timer_status_(0)
, accuracy_factor(0)
, interval_timer_(0)
, timer_scratch(0)
{
	int t;

	for (t = 0; t < TIMER_MAX; t++)
	{
		clock_decr[t] = 0;
		clock_reg[t] = 0;
		alarm_reg[t] = 0;
	}
}

istream& operator >> (istream& is,       NewTPhineas& obj)
{
	static const char token[] = {
		"cd "
		"wu "
		"tm "
		"cl "
		"al "
		"st "
		"ac "
		"it "
		"ts "
		"END"
	};

	char buffer[80];
	char *ptr;
	time_t t1;//,t2 = time(0);

	is >> *(NewTPeriphery*) &obj >> hex >> showbase;


	while(is){
		is.getline(buffer, sizeof buffer);
		ptr = strchr(buffer,' ');

		if(ptr)
			*ptr++ =0;
		else
			ptr = buffer;

		const char *tmp = strstr(token, buffer);
		stringstream ss(ptr);
		if(tmp)
			switch((tmp-token)/3)
			{
			case 0: ss  >> hex >> showbase >> obj.clock_decr [NewTPhineas::TIMER_A]
						>> hex >> showbase >> obj.clock_decr [NewTPhineas::TIMER_B];break; // "cd "
			case 1: ss  >> hex >> showbase >> obj.sec_wakeup
						>> hex >> showbase >> obj.min_wakeup ; break;	// "wu "
			case 2: ss  >> hex >> showbase >> t1; break;	// "tm "
			case 3: ss  >> hex >> showbase >> obj.clock_reg [NewTPhineas::TIMER_A]
						>> hex >> showbase >> obj.clock_reg [NewTPhineas::TIMER_B]; break;	// "cl "
			case 4: ss  >> hex >> showbase >> obj.alarm_reg [NewTPhineas::TIMER_A]
						>> hex >> showbase >> obj.alarm_reg [NewTPhineas::TIMER_B]; break;	// "al "
			case 5: ss  >> hex >> showbase >> obj.timer_status_; break; // "st "
			case 6: ss  >> hex >> showbase >> obj.accuracy_factor; break; // "ac "
			case 7: ss  >> hex >> showbase >> obj.interval_timer_
						>> hex >> showbase >> obj.interval_ ; break; // "it "
			case 8: ss  >> hex >> showbase >> obj.timer_scratch; break; // "ts "
			case 9: return is; // "END"
			default:  break;
			}
	};

	return is;
}

ostream& operator << (ostream& os, const NewTPhineas& obj)
{
	os << *(NewTPeriphery*) &obj << hex << showbase << endl
	   << "cd " << obj.clock_decr [NewTPhineas::TIMER_A] << ' ' << obj.clock_decr [NewTPhineas::TIMER_B] << endl
	   << "wu " << obj.sec_wakeup << ' ' << obj.min_wakeup << endl
	   << "tm " << time(0) << endl
	   << "cl " << obj.clock_reg [NewTPhineas::TIMER_A] << ' ' << obj.clock_reg [NewTPhineas::TIMER_B] << endl
	   << "al " << obj.alarm_reg [NewTPhineas::TIMER_A] << ' ' << obj.alarm_reg [NewTPhineas::TIMER_B] << endl
	   << "st " << obj.timer_status_ << endl
	   << "ac " << obj.accuracy_factor << endl
	   << "it " << obj.interval_timer_ << ' ' << obj.interval_ << endl
	   << "ts " << obj.timer_scratch << endl
	   << "END" << endl;
	return os;
}

} // namespace NEWT
