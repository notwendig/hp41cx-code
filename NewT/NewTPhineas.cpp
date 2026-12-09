/**
 * @file
 * @brief Phineas-Uhren, Alarme und Intervalltimer.
 * @ingroup core
 */
/*
 * Phineas clock chip in Time Module and 41CX
 */

#include "NewTPhineas.h"


#include <sstream>
#include <iomanip>
#include <sys/timerfd.h>
#include <poll.h>
#include <system_error>
#include <cerrno>

namespace NEWT {

#define SET_SER (ALMA|DTZA|ALMB|DTZB|DTZIT|PUS)
#define SET_ALM SET_SER

NewTPhineas::NewTPhineas(address_t  start, address_t size)
:NewTPeriphery( start, size)
, timer_reg_sel(TIMER_A)
, sec_wakeup(0)
, min_wakeup(0)
, timer_status_(PUS)
, accuracy_factor(0)
, interval_timer_(0)
, interval_(0)
, clock_reg{0,0}
, alarm_reg{0,0}
, timer_scratch{0,0}
, stopping_(false)
, info_{-1,HZ10240,0,0}

{
	if(make_periodic() != 0)
	{
		int error = errno;
		if(info_.timer_fd != -1) close(info_.timer_fd);
		throw std::system_error(error, std::generic_category(), "Phineas timer");
	}
	try { tthread_ = std::thread(&NewTPhineas::hptimer, this); }
	catch(...) { close(info_.timer_fd); throw; }
}

NewTPhineas::~NewTPhineas()
{
	stopping_ = true;
	if(tthread_.joinable())
		tthread_.join();
	if(info_.timer_fd != -1)
		close(info_.timer_fd);
}

pstatus_t NewTPhineas::st(bool seldev) const
{
	 std::lock_guard<std::recursive_mutex> lock(tmutex_);
	 return (pstatus_t) (((seldev && (timer_status_ & SET_ALM)) ? ALM:0) |
				  ((timer_status_ & SET_SER) ? SER:0));
}

// host realtime clock 1/100 sec since 1.1.1900 HP-Time
regvalue_t NewTPhineas::host_timer(void)
{
	struct timeval tv;
	gettimeofday(&tv, nullptr);
	time_t seconds = tv.tv_sec;
	struct tm local;
	localtime_r(&seconds, &local);
	return 25567ULL * 24 * 360000 +
		(tv.tv_sec + local.tm_gmtoff) * 100 + tv.tv_usec / 10000;

}

regvalue_t NewTPhineas::bin2bcd(regvalue_t val)
{
	regvalue_t res = 0;
	int cy = 0;

	for(int i = 0; i < 56 && (cy || val); i += 4, val /= 10)
	{
		regvalue_t n = (val % 10) + cy;
		cy = n / 10;
		res |= (n % 10) << i;
	}
	return res & 0xFFFFFFFFFFFFFFLL;
}

#define TM (char)('A' + timer_reg_sel)

const Register& NewTPhineas::get(address_t addr)
{
#ifdef PHINEAS_TRACE
	static const char* const FTXT[2][16] = {
		// 0      1         2      3      4      5        6     7     8     9     A     B     C     D     E     F
		{"RTIME","RTIMEST","RALM","RSTS","RSCR","RINTST","???","???","???","???","???","???","???","???","???","???"},
		{"RTIME","RTIMEST","RALM","RACC","RSCR","RINTST","???","???","???","???","???","???","???","???","???","???"}
	};
#endif

	int n = addr & 0xF;
	Register &c = result_;

	std::lock_guard<std::recursive_mutex> lock(tmutex_);
	switch (n)
	{
	case 0x0: /* 038: RTIME */
		c = clock_reg[timer_reg_sel] & ~0xFF;
		break;
	case 0x1: /* 078: RTIMEST */
		c = clock_reg[timer_reg_sel] & ~0xFF;
		break;
	case 0x2: /* 0b8: RALM */
		c = alarm_reg[timer_reg_sel];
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
		c = timer_scratch[timer_reg_sel];
		break;
	case 0x5: /* 178: RINT */
		c = interval_;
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

#ifdef PHINEAS_TRACE
	clog << endl << "GET PHINEAS[" << TM << "], cmd:" << n << "/" << FTXT[timer_reg_sel][n] << ": c=" << c << ", STAT:" << (PHINEASFLG_t) timer_status_
		 << endl << *this << endl;
#endif

	return c;
}

void  NewTPhineas::set(address_t addr, const Register& c)
{
#ifdef PHINEAS_TRACE
	static const char* const FTXT[2][16] = {
		// 0     1         2      3      4      5        6     7        8         9         A        B       C       D        E       F
		{"WTIME","WTIMEST","WALM","WSTS","WSCR","WINTST","???","STPINT","CLRTEST","SETTEST","ALMOFF","ALMON","STOPC","STARTC","SLKTB","SLKTA"},
		{"WTIME","WTIMEST","WALM","WACC","WSCR","WINTST","???","STPINT","CLRTEST","SETTEST","ALMOFF","ALMON","STOPC","STARTC","SLKTB","SLKTA"}
	};
#endif
	int n = addr & 0xF;

	std::lock_guard<std::recursive_mutex> lock(tmutex_);
#ifdef PHINEAS_TRACE
	clog << endl << "SET PHINEAS[" << TM << "], cmd:" << n << "/" << FTXT[timer_reg_sel][n] << ": c=" << c << ", STAT:" << (PHINEASFLG_t) timer_status_;
#endif

	switch (n)
	{
	case 0x0: /* 028: WTIME   write C to clock register */
		clock_reg[timer_reg_sel] = c;
		break;
	case 0x1: /* 068: WTIMEST  write C to clock register and set to decr */
		clock_reg[timer_reg_sel] = c;
		break;
	case 0x2: /* 0a8: WALM    write C to alarm register */
		alarm_reg[timer_reg_sel] = c;
		break;
	case 0x3: /* 0e8: WSTS */
		if( timer_reg_sel == TIMER_A)
		{
			unsigned tmp = timer_status_ & (regvalue_t) c & 0x3F;
			timer_status_ &= (~0x3FUL | tmp);
		}
		else
		{
			regvalue_t n = ((regvalue_t) c >> 4) & 0x1FFF;
			if(n != accuracy_factor)
			{
				accuracy_factor = n;
				int d = (n&0xf) + ((n>>4)&0xf)*10 + ((n>>8)&0xf)*100;
				if(n&0x1000)
					d = -d;
				info_.acc = d;
				make_periodic();
			}
		}
		break;
	case 0x4: /* 128: WSCR    write C to scratch register */
		timer_scratch[timer_reg_sel] = c;
		break;
	case 0x5: /* 168: WINTST  write C to interval timer and start */
		interval_ = c & 0xFFFFF;
		interval_timer_ = 0;
		timer_status_ |= ITEN;
		break;
	case 0x6: /* 1a8: ??? */
		break;
	case 0x7: /* 1e8: STPINT  stop interval timer */
		timer_status_ &= ~ITEN;
		break;
	case 0x8: /* 228: CLRTEST*/
		timer_status_ &= ~(TESTA|TESTB);
		break;
	case 0x9: /* 268: SETTEST */
		timer_status_ |= timer_reg_sel == TIMER_A ? TESTA:TESTB;
		break;
	case 0xa: /* 2a8: ALMOFF */
		timer_status_ &= ~(timer_reg_sel == TIMER_A ? ALAEN:ALBEN);
		break;
	case 0xb: /* 2e8: ALMON */
		timer_status_ |= timer_reg_sel == TIMER_A ? ALAEN:ALBEN;
		break;
	case 0xc: /* 328: STOPC */
		timer_status_ &= ~(timer_reg_sel == TIMER_A ? CKAEN:CKBEN);
		break;
	case 0xd: /* 368: STARTC */
		timer_status_ |= timer_reg_sel == TIMER_A ? CKAEN:CKBEN;
		break;
	case 0xe: /* 3a8: TIMER=B */
		timer_reg_sel = TIMER_B;
		break;
	case 0xf: /* 3e8: TIMER=A */
		timer_reg_sel = TIMER_A;
		break;
	}

#ifdef PHINEAS_TRACE
	clog << endl << *this << endl;
#endif
	return;
}


regvalue_t NewTPhineas::addbcd(regvalue_t val, regvalue_t sum, unsigned digits)
{
	regvalue_t r=0;
	unsigned cy = 0;

	for(unsigned i=0; (i < (digits << 2)) && ( val || sum || cy); val >>= 4, sum >>= 4, i += 4)
	{
		unsigned n = (val & 0xF) + (sum & 0xF) + cy;
		cy =  n > 9 ? 1:0;
		r |= (regvalue_t)(n % 10) << i;
	}
	return cy ? 0:r;
}

int NewTPhineas::make_periodic (void)
{
	struct itimerspec itval;
	unsigned long long ns = 100000000000ULL / (info_.hz - info_.acc);
	/* Make the timer periodic */

	itval.it_value.tv_sec =
	itval.it_interval.tv_sec = ns / 1000000000ULL;
	itval.it_interval.tv_nsec =
	itval.it_value.tv_nsec = ns % 1000000000ULL;

	/* Create the timer */

	if(info_.timer_fd == -1)
		info_.timer_fd = timerfd_create (CLOCK_MONOTONIC, TFD_CLOEXEC);
	if (info_.timer_fd == -1)
		return -1;

	return timerfd_settime (info_.timer_fd, 0, &itval, NULL);
}

void *NewTPhineas::handler( void *phineas)
{
	return static_cast<NewTPhineas*>(phineas)->hptimer();
}

void *NewTPhineas::hptimer(void)
{
	while(!stopping_)
	{
		struct pollfd event = {info_.timer_fd, POLLIN, 0};
		int ready = poll(&event, 1, 50);
		if(ready < 0 && errno == EINTR) continue;
		if(ready < 0) break;
		if(ready == 0) continue;
		uint64_t ticks = 0;
		if(read(info_.timer_fd, &ticks, sizeof ticks) != sizeof ticks) break;
		while(ticks-- && !stopping_)
		{
			std::lock_guard<std::recursive_mutex> lock(tmutex_);
			if(timer_status_ & ITEN)
			{
				if(!(interval_timer_ = addbcd(interval_timer_,1,5)) ||
				   interval_timer_ == interval_)
				{
					timer_status_ |= DTZIT;
					interval_timer_ = 0;
				}
			}

			if(timer_status_ & CKAEN)
			{
				if(!(clock_reg[TIMER_A] = addbcd(clock_reg[TIMER_A])))
				{
					clock_reg[TIMER_A] = 0;
					timer_status_ |= DTZA;
				}
				if( (timer_status_ & ALAEN) && alarm_reg[TIMER_A] == clock_reg[TIMER_A])
				{
					timer_status_ |= ALMA;
				}
			}

			if(timer_status_ & CKBEN)
			{
				if(!(clock_reg[TIMER_B] = addbcd(clock_reg[TIMER_B])))
				{
					clock_reg[TIMER_B] = 0;
					timer_status_ |= DTZB;
				}
				if( (timer_status_ & ALBEN) && alarm_reg[TIMER_B] == clock_reg[TIMER_B])
				{
					timer_status_ |= ALMB;
				}
			}


		}
	}

	return 0;
}

void	NewTPhineas::set2host(void)	// NO PHINEA FUNCTION set clock to host clock
{
	std::lock_guard<std::recursive_mutex> lock(tmutex_);
	clock_reg[TIMER_A] = bin2bcd(host_timer());
	timer_status_ |= CKAEN;

}

istream& operator >> (istream& is, NewTPhineas& obj)
{
	std::lock_guard<std::recursive_mutex> lock(obj.tmutex_);
	is >> *static_cast<NewTPeriphery*>(&obj);
	if(!is) return is;
	regvalue_t clocks[2] = {obj.clock_reg[0], obj.clock_reg[1]};
	regvalue_t alarms[2] = {obj.alarm_reg[0], obj.alarm_reg[1]};
	regvalue_t scratch[2] = {obj.timer_scratch[0], obj.timer_scratch[1]};
	unsigned status = obj.timer_status_, interval = obj.interval_, counter = obj.interval_timer_;
	regvalue_t accuracy = obj.accuracy_factor;
	int selected = obj.timer_reg_sel;
	time_t saved = time(nullptr);
	string line;
	while(getline(is, line))
	{
		istringstream row(line);
		string name;
		if(!(row >> name)) continue;
		if(name == "END")
		{
			if(selected < 0 || selected >= NewTPhineas::TIMER_MAX || status > 0x1FFF ||
				accuracy > 0x1FFF || interval > 0xFFFFF || counter > 0xFFFFF ||
				clocks[0] > Register::MAX_REG || clocks[1] > Register::MAX_REG ||
				alarms[0] > Register::MAX_REG || alarms[1] > Register::MAX_REG ||
				scratch[0] > Register::MAX_REG || scratch[1] > Register::MAX_REG) break;
			const time_t now = time(nullptr);
			regvalue_t delta = obj.bin2bcd(now > saved ? regvalue_t(now - saved) * 100 : 0);
			for(int i = 0; i < 2; ++i)
			{
				obj.clock_reg[i] = (status & (i ? NewTPhineas::CKBEN : NewTPhineas::CKAEN))
					? obj.addbcd(clocks[i], delta) : clocks[i];
				obj.alarm_reg[i] = alarms[i]; obj.timer_scratch[i] = scratch[i];
			}
			obj.timer_status_ = status; obj.interval_ = interval;
			obj.interval_timer_ = (status & NewTPhineas::ITEN) ? obj.addbcd(counter, delta, 5) : counter;
			obj.timer_reg_sel = static_cast<NewTPhineas::hptimer_t>(selected);
			obj.accuracy_factor = accuracy;
			int adjustment = (accuracy & 0xF) + ((accuracy >> 4) & 0xF) * 10 + ((accuracy >> 8) & 0xF) * 100;
			obj.info_.acc = (accuracy & 0x1000) ? -adjustment : adjustment;
			if(obj.make_periodic() != 0) is.setstate(ios::failbit);
			return is;
		}
		row >> hex;
		if(name == "tm") row >> saved;
		else if(name == "cl") row >> clocks[0] >> clocks[1];
		else if(name == "al") row >> alarms[0] >> alarms[1];
		else if(name == "st") row >> status;
		else if(name == "ac") row >> accuracy;
		else if(name == "it") row >> counter >> interval;
		else if(name == "ts") row >> scratch[0] >> scratch[1];
		else if(name == "sl") row >> selected;
		else break;
		if(!row) break;
	}
	is.setstate(ios::failbit);
	return is;
}

ostream& operator << (ostream& os, const NewTPhineas& obj)
{
	std::lock_guard<std::recursive_mutex> lock(obj.tmutex_);
#define TTX(id) token[id*3] << token[id*3+1] << token[id*3+2]

	os << *(NewTPeriphery*) &obj << hex << showbase << endl
	   << TTX(cl) << obj.clock_reg [NewTPhineas::TIMER_A] << ' '
				  << obj.clock_reg [NewTPhineas::TIMER_B] << endl
	   << TTX(al) << obj.alarm_reg [NewTPhineas::TIMER_A] << ' '
				  << obj.alarm_reg [NewTPhineas::TIMER_B] << endl
	   << TTX(st) << obj.timer_status_ << " # STAT:" << (NewTPhineas::PHINEASFLG_t) obj.timer_status_ << endl
	   << TTX(ac) << obj.accuracy_factor << endl
	   << TTX(it) << obj.interval_timer_ << ' ' << obj.interval_ << endl
	   << TTX(ts) << obj.timer_scratch[NewTPhineas::TIMER_A] << ' '
				  << obj.timer_scratch[NewTPhineas::TIMER_B]<< endl
	   << TTX(sl) << obj.timer_reg_sel << endl
	   << TTX(tm) << time(0) << endl
	   << TTX(END)<< endl;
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
	unsigned f = flg & 0x3FFF;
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
