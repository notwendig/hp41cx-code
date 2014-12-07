/*
 * Phineas clock chip in Time Module and 41CX
 */

#include "NewTPhineas.h"

#include "../Qtnewt/HP41.h"

#include <sstream>
#include <iomanip>

namespace NEWT {

#define SET_SER (ALMA|DTZA|ALMB|DTZB|DTZIT|PUS)
#define SET_ALM (ALMA|ALMB)

pstatus_t NewTPhineas::st(bool seldev) const
{
	 return (pstatus_t) (((seldev && (timer_status_ & SET_ALM)) ? ALM:0) |
				  ((timer_status_ & SET_SER) ? SER:0));
}

// host realtime clock 1/100 sec since 1.1.1900 HP-Time
long long NewTPhineas::host_timer(void)
{
	struct timeval tv;
	struct timezone tz;

	gettimeofday(&tv, &tz);

	return	25567L * 24 * 360000L  +
			tv.tv_sec * 100 +
			tv.tv_usec / 10000L -
			tz.tz_minuteswest * 6000L;
}

long long NewTPhineas::dec(regvalue_t val)
{
	regvalue_t res = 0;
	regvalue_t mult = 1;

	while(val)
	{
		res += (val % 10) * mult;
		mult *= 10;
		val /= 10;
	}
	return res;
}

regvalue_t NewTPhineas::bcd(long long val)
{
	regvalue_t res = 0;
	int cy = 0;
	for(int i = 0; cy || val; i += 4, val /= 10)
	{
		regvalue_t n = (val % 10) + cy;
		if(n >= 10)
		{
			n -= 10;
			cy = 1;
		} else
			cy = 0;
		res |= (n << i);
	}
	return res;
}

void NewTPhineas::timer()
{
	if(timer_status_ & ITEN)
	{
		interval_timer_ ++;
		if(interval_timer_ >= interval_)
		{
			timer_status_ |= DTZIT;
			interval_timer_ = 0;
		}
	}

	if(st(true))
	{
		char a = 1;
		ssize_t ss = ::write(HP41::wakeupFd_[0], &a, sizeof(a));
		(void)ss;
	}
	usleep(1);
}

#define TM (char)('A' + timer_reg_sel)

const Register& NewTPhineas::get(address_t addr)
{
	int n = addr & 0xF;
	static Register c;
	switch (n)
	{
	case 0x0: /* 038: RTIME */
		c = bcd(/*clock_reg[timer_reg_sel] +*/ host_timer()) & 0xFFFFFFFFFFFF00;
		clock_decr[timer_reg_sel] = 0LL;
		clog << "RTIME_" << TM
			 << ", c " << c
			 << ", CLK_" << TM << hex << setw(14) << clock_reg[timer_reg_sel] << endl;
		break;
	case 0x1: /* 078: RTIMEST */
		c = bcd(/*clock_reg[timer_reg_sel] +*/ host_timer()) & 0xFFFFFFFFFFFF00;
		clock_decr[timer_reg_sel] = host_timer();
		clog << "RTIMEST_" << TM
			 << ", c " << c
			 << ", CLK_" << TM << hex << setw(14) << clock_reg[timer_reg_sel] << endl;
		/* start correction count ??? */
		break;
	case 0x2: /* 0b8: RALM */
		c = alarm_reg[timer_reg_sel];
		clog << "RALM_" << TM
			 << ", c " << c
			 << ", ALM_" << TM << hex << setw(14) << alarm_reg[timer_reg_sel] << endl;
		break;
	case 0x3: /* 0f8: RSTS */
		if(timer_reg_sel == TIMER_A)
		{
			c = st(true);//timer_status_;
			clog << "RSTS c " << c << ", st " << (PHINEASFLG_t) st(true) << endl;
		}
		else
		{
			c = accuracy_factor;
			clog << "RACC c " << c << endl;
		}
		break;
	case 0x4: /* 138: RSCR */
		c = timer_scratch[timer_reg_sel];
		clog << "RSCR c " << c << endl;
		break;
	case 0x5: /* 178: RINT */
		c = bcd(interval_timer_);
		clog << "RINT c " << c << endl;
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
		clock_reg[timer_reg_sel] = dec(c) - host_timer();
		clock_decr[timer_reg_sel] = 0LL;
		clog << "WTIME_" << TM
			 << ", c " << c
			 << ", CLK_" << TM << hex << setw(14) << clock_reg[timer_reg_sel] << endl;
		break;
	case 0x1: /* 068: WTIMEST  write C to clock register and set to decr */
		if(clock_decr[timer_reg_sel])
			clock_decr[timer_reg_sel] = host_timer() - clock_decr[timer_reg_sel];
		clock_reg[timer_reg_sel] = dec(c) - host_timer() + clock_decr[timer_reg_sel];
		clock_decr[timer_reg_sel] = 0LL;
		clog << "WTIMEST_" << TM
			 << ", c " << c
			 << ", CLK_" << TM << hex << setw(14) << clock_reg[timer_reg_sel] << endl;
		break;
	case 0x2: /* 0a8: WALM    write C to alarm register */
		alarm_reg[timer_reg_sel] = c;
		clog << "WALM_" << TM
			 << ", c " << c
			 << ", ALM_" << TM << hex << setw(14) << alarm_reg[timer_reg_sel] << endl;
		break;
	case 0x3: /* 0e8: WSTS */

		if( timer_reg_sel == TIMER_A)
		{
			unsigned tmp = timer_status_ & (regvalue_t) c & 0x3F;
			timer_status_ &= (~0x3FUL | tmp);
			clog << "WSTS st " << (PHINEASFLG_t) st(true) << endl;
		}
		else
		{
			accuracy_factor = c;
			clog << "WACC ac " << accuracy_factor << endl;
		}
		break;
	case 0x4: /* 128: WSCR    write C to scratch register */
		timer_scratch[timer_reg_sel] = c;
		clog << "WSCR " << c << endl;
		break;
	case 0x5: /* 168: WINTST  write C to interval timer and start */
		interval_ = dec(c & 0xFFFFF);
		interval_timer_ = 0;
		timer_status_ |= ITEN;
		start_timer();
		clog << "WINTST c " << c << ", st " << (PHINEASFLG_t) st(true) << endl;
		break;
	case 0x6: /* 1a8: ??? */
		break;
	case 0x7: /* 1e8: STPINT  stop interval timer */
		timer_status_ &= ~ITEN;
		start_timer();
		clog << "STPINT st " << (PHINEASFLG_t) st(true) << endl;
		break;
	case 0x8: /* 228: WKUPOFF */
		if (timer_reg_sel == TIMER_A)
		{
			sec_wakeup = 0;
			clog << "WKUPOFF sec = 0" << endl;
		}
		else
		{
			min_wakeup = 0;
			clog << "WKUPOFF min = 0" << endl;
		}
		break;
	case 0x9: /* 268: WKUPON */
		//todo: ??? break;
		if (timer_reg_sel == TIMER_A)
		{
			sec_wakeup = 1;
			clog << "WKUPON sec = 1" << endl;
		}
		else
		{
			min_wakeup = 1;
			clog << "WKUPON min = 1" << endl;
		}
		break;
	case 0xa: /* 2a8: ALMOFF */
		timer_status_ &= timer_reg_sel == TIMER_A ? ~ALAEN:~ALBEN;
		clog << "ALMOFF " << (char)(timer_reg_sel ? 'B':'A') << ", st " << (PHINEASFLG_t) st(true) << endl;
		break;
	case 0xb: /* 2e8: ALMON */
		timer_status_ |= timer_reg_sel == TIMER_A ? ALAEN:ALBEN;
		clog << "ALMON " << (char)(timer_reg_sel ? 'B':'A') << ", st " << (PHINEASFLG_t) st(true) << endl;
		break;
	case 0xc: /* 328: STOPC */
		timer_status_ &= timer_reg_sel == TIMER_A ? ~CKAEN:~CKBEN;
		clog << "STOPC " << (char)(timer_reg_sel ? 'B':'A') << ", st " << (PHINEASFLG_t) st(true) << endl;
		break;
	case 0xd: /* 368: STARTC */
		timer_status_ |= timer_reg_sel == TIMER_A ? CKAEN:CKBEN;
		clog << "STARTC " << (char)(timer_reg_sel ? 'B':'A') << ", st " << (PHINEASFLG_t) st(true) << endl;
		break;
	case 0xe: /* 3a8: TIMER=A */
		timer_reg_sel = TIMER_A;
		clog << "TIMER A" << endl;
		break;
	case 0xf: /* 3e8: TIMER=B */
		timer_reg_sel = TIMER_B;
		clog << "TIMER B" << endl;
		break;
	}
	return;
}

NewTPhineas::NewTPhineas(address_t  start, address_t size)
:NewTPeriphery( start, size)
, timer_reg_sel(TIMER_A)
, sec_wakeup(0)
, min_wakeup(0)
, timer_status_(0)
, accuracy_factor(0)
, interval_timer_(0)
, interval_(0)
, clock_decr{0,0}
, clock_reg{host_timer(),host_timer()}
, alarm_reg{0,0}
, timer_scratch{0,0}
, freq_nanosecs_(HZ10240)
{
	pPhineas_ = this;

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
	if (timer_create(CLOCKID, &sev_, (void**)&timerid_) == -1)
		throw "timer_create";

}

NewTPhineas::~NewTPhineas()
{
	timer_delete(&timerid_);
}


void NewTPhineas::start_timer(void)
{
	its_.it_value.tv_sec = freq_nanosecs_ / 1000000000;
	its_.it_value.tv_nsec = freq_nanosecs_ % 1000000000;
	its_.it_interval.tv_sec = its_.it_value.tv_sec;
	its_.it_interval.tv_nsec = its_.it_value.tv_nsec;

	if (timer_settime((void*)timerid_, 0, &its_, NULL) == -1)
		throw "timer_settime";
}

void NewTPhineas::stop_timer(void)
{
	its_.it_value.tv_sec = 0;
	its_.it_value.tv_nsec = 0;
	its_.it_interval.tv_sec = its_.it_value.tv_sec;
	its_.it_interval.tv_nsec = its_.it_value.tv_nsec;

	if (timer_settime((void*)timerid_, 0, &its_, NULL) == -1)
		throw "timer_settime";
}

NewTPhineas* NewTPhineas::pPhineas_ = 0;

void NewTPhineas::handler(int sig, siginfo_t *si, void *uc)
{
	if(pPhineas_)
		pPhineas_->timer();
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
	time_t t1;
	int sel;
	bool end = false;

	is >> *(NewTPeriphery*) &obj >> hex >> showbase;


	while(!end && is)
	{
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
						>> hex >> showbase >> obj.clock_decr [NewTPhineas::TIMER_B];
				break; // "cd "
			case 1: ss  >> hex >> showbase >> obj.sec_wakeup
						>> hex >> showbase >> obj.min_wakeup ;
				break;	// "wu "
			case 2: ss  >> hex >> showbase >> t1; break;	// "tm "
			case 3: ss  >> hex >> showbase >> obj.clock_reg [NewTPhineas::TIMER_A]
						>> hex >> showbase >> obj.clock_reg [NewTPhineas::TIMER_B];
				break;	// "cl "
			case 4: ss  >> hex >> showbase >> obj.alarm_reg [NewTPhineas::TIMER_A]
						>> hex >> showbase >> obj.alarm_reg [NewTPhineas::TIMER_B];
				break;	// "al "
			case 5: ss  >> hex >> showbase >> obj.timer_status_;
				break; // "st "
			case 6: ss  >> hex >> showbase >> obj.accuracy_factor;
				break; // "ac "
			case 7: ss  >> hex >> showbase >> obj.interval_timer_
						>> hex >> showbase >> obj.interval_ ;
				break; // "it "
			case 8: ss  >> hex >> showbase >> obj.timer_scratch[NewTPhineas::TIMER_A]
						>> hex >> showbase >> obj.timer_scratch[NewTPhineas::TIMER_B];
				break; // "ts "
			case 9:	ss  >> hex >> showbase >> sel;
				obj.timer_reg_sel = static_cast<NewTPhineas::hptimer_t>(sel);
				break; // "sl "
			case 10: end = true;
				break; // "END"
			default:  throw "error";
			}
	};

	return is;
}

ostream& operator << (ostream& os, const NewTPhineas& obj)
{
	os << *(NewTPeriphery*) &obj << hex << showbase << endl
	   << "cd " << obj.clock_decr [NewTPhineas::TIMER_A] << ' '
				<< obj.clock_decr [NewTPhineas::TIMER_B] << endl
	   << "wu " << obj.sec_wakeup << ' ' << obj.min_wakeup << endl
	   << "cl " << obj.clock_reg [NewTPhineas::TIMER_A] << ' '
				<< obj.clock_reg [NewTPhineas::TIMER_B] << endl
	   << "al " << obj.alarm_reg [NewTPhineas::TIMER_A] << ' '
				<< obj.alarm_reg [NewTPhineas::TIMER_B] << endl
	   << "st " << obj.timer_status_ << endl
	   << "ac " << obj.accuracy_factor << endl
	   << "it " << obj.interval_timer_ << ' ' << obj.interval_ << endl
	   << "ts " << obj.timer_scratch[NewTPhineas::TIMER_A] << ' '
				<< obj.timer_scratch[NewTPhineas::TIMER_B]<< endl
	   << "sl " << obj.timer_reg_sel << endl
	   << "tm " << time(0) << endl
	   << "END" << endl;
	return os;
}

ostream& operator << (ostream& os, const NewTPhineas::PHINEASFLG_t flg)
{
	static const char *FLG[] = {
	"ALMA","DTZA","ALMB","DTZB","DTZIT","PUS",
	"CKAEN","CKBEN","ALAEN","ALBEN","ITEN","TESTA","TESTB",
	"ALM","SER"
	};
	const char **tmp = FLG;
	unsigned f = flg;
	os << '<';
	while(f)
	{
		if(f & 1)
			os << *tmp << (f > 1 ? " | " : " ");
		f >>= 1;
		tmp++;
	}
	os << '>';
	return os;
}

} // namespace NEWT
