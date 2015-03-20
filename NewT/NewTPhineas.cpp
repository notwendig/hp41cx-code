/*
 * Phineas clock chip in Time Module and 41CX
 */

#include "NewTPhineas.h"

#include "../Qtnewt/HP41.h"

#include <sstream>
#include <iomanip>
#include <sys/timerfd.h>

namespace NEWT {

#define SET_SER (ALMA|DTZA|ALMB|DTZB|DTZIT|PUS)
#define SET_ALM (ALMA|ALMB)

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
, running_(INITIAL)
, info_{-1,HZ10240,0,0}
, tmutex_( PTHREAD_MUTEX_INITIALIZER)
{
	make_periodic();
	pthread_create(&tthread_, 0, handler, this);
}

NewTPhineas::~NewTPhineas()
{
	if(running_== RUNNING)
	{
		running_ = REQSTOP;
		while(running_ != STOPPED)
			usleep(10);
	}
	if(info_.timer_fd != -1)
		close(info_.timer_fd);
}

pstatus_t NewTPhineas::st(bool seldev) const
{
	 return (pstatus_t) (((seldev && (timer_status_ & SET_ALM)) ? ALM:0) |
				  ((timer_status_ & SET_SER) ? SER:0));
}

// host realtime clock 1/100 sec since 1.1.1900 HP-Time
regvalue_t NewTPhineas::host_timer(void)
{
	struct timeval tv;
	struct timezone tz;
	gettimeofday(&tv, &tz);
	return	25567L * 24 * 360000L  +
			tv.tv_sec * 100 +
			tv.tv_usec / 10000L -
			tz.tz_minuteswest * 6000L;
}

regvalue_t NewTPhineas::bin2bcd(regvalue_t val)
{
	regvalue_t res = 0;
	int cy = 0;

	for(int i = 0; cy || val; i += 4, val /= 10)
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
	static const char* const FTXT[2][16] = {
		// 0      1         2      3      4      5        6     7     8     9     A     B     C     D     E     F
		{"RTIME","RTIMEST","RALM","RSTS","RSCR","RINTST","???","???","???","???","???","???","???","???","???","???"},
		{"RTIME","RTIMEST","RALM","RACC","RSCR","RINTST","???","???","???","???","???","???","???","???","???","???"}
	};

	int n = addr & 0xF;
	static Register c;


	pthread_mutex_lock(&tmutex_);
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
	pthread_mutex_unlock(&tmutex_);
	clog << endl << "GET PHINEAS[" << TM << "], cmd:" << n << "/" << FTXT[timer_reg_sel][n] << ": c=" << c << ", STAT:" << (PHINEASFLG_t) timer_status_
		 << endl << *this << endl;

	return c;
}

void  NewTPhineas::set(address_t addr, const Register& c)
{
	static const char* const FTXT[2][16] = {
		// 0     1         2      3      4      5        6     7        8         9         A        B       C       D        E       F
		{"WTIME","WTIMEST","WALM","WSTS","WSCR","WINTST","???","STPINT","CLRTEST","SETTEST","ALMOFF","ALMON","STOPC","STARTC","SLKTA","SLKTB"},
		{"WTIME","WTIMEST","WALM","WACC","WSCR","WINTST","???","STPINT","CLRTEST","SETTEST","ALMOFF","ALMON","STOPC","STARTC","SLKTA","SLKTB"}
	};
	int n = addr & 0xF;

	clog << endl << "SET PHINEAS[" << TM << "], cmd:" << n << "/" << FTXT[timer_reg_sel][n] << ": c=" << c << ", STAT:" << (PHINEASFLG_t) timer_status_;


	pthread_mutex_lock(&tmutex_);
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
				info_.hz = (1.0/(10240.0-d) * 1000000000.0);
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
	case 0xe: /* 3a8: TIMER=A */
		timer_reg_sel = TIMER_A;
		break;
	case 0xf: /* 3e8: TIMER=B */
		timer_reg_sel = TIMER_B;
		break;
	}
	pthread_mutex_unlock(&tmutex_);
	clog << endl << *this << endl;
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
	unsigned long long ns = (1.0 / (info_.hz - info_.acc) * 100000000000.0);;
	/* Make the timer periodic */

	itval.it_value.tv_sec =
	itval.it_interval.tv_sec = ns / 100000000000LL;
	itval.it_interval.tv_nsec =
	itval.it_value.tv_nsec = ns % 100000000000LL;

	/* Create the timer */

	if(info_.timer_fd == -1)
		info_.timer_fd = timerfd_create (CLOCK_MONOTONIC, 0);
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
	running_ = RUNNING;
	info_.wakeups_missed = 1;

	while(running_ == RUNNING)
	{
		pthread_mutex_lock(&tmutex_);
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

		pthread_mutex_unlock(&tmutex_);

		/* Wait for the next timer event. If we have missed any the
		   number is written to "missed" */
		if(!--info_.wakeups_missed)
			read (info_.timer_fd, &info_.wakeups_missed, sizeof (info_.wakeups_missed));
	}
	running_ = STOPPED;
	return 0;
}

void	NewTPhineas::set2host(void)	// NO PHINEA FUNCTION set clock to host clock
{
	pthread_mutex_lock(&tmutex_);
	clock_reg[TIMER_B] = bin2bcd(host_timer());
	timer_status_ |= CKBEN;
	pthread_mutex_unlock(&tmutex_);
}

istream& operator >> (istream& is, NewTPhineas& obj)
{

	char buffer[80];
	char *ptr;
	time_t t1=time(0),t2 = time(0);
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
			switch((tokenid)((tmp-token)/3))
			{
			case tm: ss  >> hex >> showbase >> t1; break;	// "tm "
			case cl: ss  >> hex >> showbase >> obj.clock_reg [NewTPhineas::TIMER_A]
						 >> hex >> showbase >> obj.clock_reg [NewTPhineas::TIMER_B];
				break;	// "cl "
			case al: ss  >> hex >> showbase >> obj.alarm_reg [NewTPhineas::TIMER_A]
						 >> hex >> showbase >> obj.alarm_reg [NewTPhineas::TIMER_B];
				break;	// "al "
			case st: ss  >> hex >> showbase >> obj.timer_status_;
				break; // "st "
			case ac: ss  >> hex >> showbase >> obj.accuracy_factor;
				break; // "ac "
			case it: ss  >> hex >> showbase >> obj.interval_timer_
						 >> hex >> showbase >> obj.interval_ ;
				break; // "it "
			case ts: ss  >> hex >> showbase >> obj.timer_scratch[NewTPhineas::TIMER_A]
						 >> hex >> showbase >> obj.timer_scratch[NewTPhineas::TIMER_B];
				break; // "ts "
			case sl: ss  >> hex >> showbase >> sel;
				obj.timer_reg_sel = static_cast<NewTPhineas::hptimer_t>(sel);
				break; // "sl "
			case END: end = true;
				break; // "END"
			default:  throw "error";
			}
	};

	regvalue_t delta = obj.bin2bcd( t2 - t1);
	if(obj.timer_status_ & NewTPhineas::CKAEN)
		obj.clock_reg [NewTPhineas::TIMER_A] = obj.addbcd(obj.clock_reg [NewTPhineas::TIMER_A],delta);
	if(obj.timer_status_ & NewTPhineas::CKBEN)
		obj.clock_reg [NewTPhineas::TIMER_B] = obj.addbcd(obj.clock_reg [NewTPhineas::TIMER_B],delta);
	if(obj.timer_status_ & NewTPhineas::ITEN)
		obj.interval_timer_ = obj.addbcd(obj.interval_timer_,delta);

	return is;
}

ostream& operator << (ostream& os, const NewTPhineas& obj)
{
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
