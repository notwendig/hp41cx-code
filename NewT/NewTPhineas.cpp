/*
 * Phineas clock chip in Time Module and 41CX
 */

#include "NewTPhineas.h"

#include "../Qtnewt/HP41.h"

#include <sstream>
#include <iomanip>

namespace NEWT {


uint16_t	NewTPhineas::st(void) const
{
	cerr << "flags " << hex << setw(4) << timer_status_ << endl;

	return 	(timer_status_ & (ALMA | DTZA| ALMB | DTZB | DTZIT | PUS) ? SER : 0) |
			(timer_status_ & (ALMA | DTZA| ALMB ) ? ALM :0);
}

void NewTPhineas::clock()
{
	if(timer_status_ & ITEN)
	{
		if(++interval_timer_ >= interval_)
		{
			timer_status_ |= DTZIT;
			interval_timer_ = 0;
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
	if(timer_status_ & (ALMA | DTZA| ALMB | DTZB | DTZIT | PUS))
	{
		char a = 1;
		::write(HP41::wakeupFd_[0], &a, sizeof(a));

	}
}

Register NewTPhineas::bcd(int digits, regvalue_t val)
{
	Register res;

	for(int i = 0; i < digits; i++)
	{
		res.set(i,val % 10);
		val /= 10;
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
	static const char* labl[] = {
		"RTIME", "RTIMEST", "RALM", "RSTS/RACC",
		"RSCR", "RINT",	"1b8: ???", "1f8: ???",
		"238: ???", "278: ???", "2b8: ???", "2f8: ???",
		"338: ???", "378: ???", "3b8: ???", "3f8: ???",
	};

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
		{
			c = timer_status_;
		}
		else
		{
			c = accuracy_factor;
		}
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
	cerr << "get ( " << c << ") " << labl[n] << " = " << *this << endl;
	return c;
}

void  NewTPhineas::set(address_t addr, const Register& c)
{
	static const char* labl[] = {
		"WTIME", "WTIMEST", "WALM", "WSTS/WACC",
		"WSCR", "WINTST", "1a8: ???", "STPINT",
		"WKUPOFF", "WKUPON", "ALMOFF", "ALMON",
		"STOPC", "STARTC", "TIMER_A", "TIMER_B"
	};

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
		{
			accuracy_factor = c;
		}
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
		{
			sec_wakeup = 0;
		}
		else
		{
			min_wakeup = 0;
		}
		break;
	case 0x9: /* 268: WKUPON */
		//todo: ??? break;
		if (timer_reg_sel == TIMER_A)
		{
			sec_wakeup = 1;
		}
		else
		{
			min_wakeup = 1;
		}
		break;
	case 0xa: /* 2a8: ALMOFF */
		timer_status_ &= timer_reg_sel == TIMER_A ? ~ALAEN:~ALBEN;
		break;
	case 0xb: /* 2e8: ALMON */
		timer_status_ |= timer_reg_sel == TIMER_A ? ALAEN:ALBEN;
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
	cerr << "set ( " << c << ") " << labl[n] << " = " << *this << endl;
}

NewTPhineas::NewTPhineas(address_t  start, address_t size)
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
	pPhineas_ = this;
	for (t = 0; t < TIMER_MAX; t++)
	{
		clock_decr[t] = 0;
		clock_reg[t] = 0;
		alarm_reg[t] = 0;
	}

	sa_.sa_flags = SA_SIGINFO;
	sa_.sa_sigaction = handler;
	sigemptyset(&sa_.sa_mask);
	if (sigaction(SIG, &sa_, NULL) == -1)
		throw "sigaction";

	sigemptyset(&mask_);
	sigaddset(&mask_, SIG);
	if (sigprocmask(SIG_SETMASK, &mask_, NULL) == -1)
		throw "sigprocmask";

	sev_.sigev_notify = SIGEV_SIGNAL;
	sev_.sigev_signo = SIG;
	sev_.sigev_value.sival_ptr = &timerid_;
	if (timer_create(CLOCKID, &sev_, &timerid_) == -1)
		throw "timer_create";

	freq_nanosecs_ = HZ10240;
	its_.it_value.tv_sec = freq_nanosecs_ / 1000000000;
	its_.it_value.tv_nsec = freq_nanosecs_ % 1000000000;
	its_.it_interval.tv_sec = its_.it_value.tv_sec;
	its_.it_interval.tv_nsec = its_.it_value.tv_nsec;

	if (timer_settime(timerid_, 0, &its_, NULL) == -1)
		throw "timer_settime";
}

NewTPhineas::~NewTPhineas()
{
	timer_delete(timerid_);
}

NewTPhineas* NewTPhineas::pPhineas_ = 0;

void NewTPhineas::handler(int sig, siginfo_t *si, void *uc)
{
	if(pPhineas_)
		pPhineas_->clock();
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
		"sl "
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
			case 9:	ss  >> hex >> showbase >> (int&)obj.timer_reg_sel; break; // "sl "
			case 10: return is; // "END"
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
	   << "sl " << obj.timer_reg_sel << endl
	   << "END" << endl;
	return os;
}

} // namespace NEWT
