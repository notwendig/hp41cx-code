// =============================================================================
// Qtnsim is a simulator for the processor used in the HP-41
// It is havily based on Eric Smith <eric@brouhaha.com> nsim-0.61 codes
// and was ported to c++ by Willi Sievers <notwendig@augenpunkte.de>
//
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


#include "hpnsim.h"



#include "qtio.h"
#include <QGraphicsColorizeEffect>
#include <QFont>
#include <QDebug>
#include <QTimer>
#include <QTextStream>
#include <memory.h>
#include <assert.h>

#include <fstream>
#include <iomanip>

using namespace std;

HPThread::HPThread(int argc, char **argv)
:nsim(argc, argv)
,m_curSchablone(0)
{
	m_schablone[0] = 0;
	for(int i = 1; i < 3; i++)
	{
		m_schablone[i] = new QPixmap(QString(":/pictures/S%1.png") .arg(i-1));
	}
	connect(this, SIGNAL(signal_close()),this,SLOT(slot_run()));
}

HPThread::~HPThread()
{
	for(int i = 1; i < 3; i++)
	{
		delete m_schablone[i];
	}
}

void HPThread::run()
{
	hprun();
	emit signal_hpquit();
}

void HPThread::update_display (ann_t mode, const unsigned short *bin)
{
	static ann_t last_mode;
	static unsigned short last_bin[12];

	if(!bin && mode == ann_NONE)
	{
		emit signal_close();
		return;
	}

	if (memcmp(bin,last_bin,sizeof(last_bin)))
	{
		memcpy(last_bin, bin,sizeof(last_bin));
		emit signal_display(last_bin);
	}

	if(mode != last_mode)
		emit signal_mode(last_mode = mode);
}

#ifdef TKEYFAKE
int t = 0;
#endif // TKEYFAKE

void HPThread::slot_onkey(unsigned keycode)
{

#ifdef TKEYFAKE
	if(keycode == HPK_NONE)
		return;
#endif

	if(HPK_MODUL == keycode)
	{
		m_curSchablone++;
		m_curSchablone %= 3;
		emit signal_schablone(m_schablone[m_curSchablone]);
	}
	else
	{
		if(HPK_ESC == keycode)
		{
			m_run = 0;
		}
		else
		{
			m_keycode = (keycode_t)keycode;
			m_keyf = 1;
#ifdef TKEYFAKE
			t = 0;
#endif // TKEYFAKE
		}
		pthread_mutex_lock(&mutex_);
		poweron_ = 1;
		pthread_cond_broadcast(&cond_);
		pthread_mutex_unlock(&mutex_);
	}
}

romword HPThread::get_ucode(address a)
{
	static int cur = 0;
	static ofstream tr("/tmp/Nsim.txt");
	#define EMBED_BREAKPOINT  asm volatile ("int3;")

	romword ret = m_rom.get_ucode(a);

#ifdef BREAK
	if(cur == BREAK)
		EMBED_BREAKPOINT;
#endif

	tr  << dec << setw(6) << cur
		<< ", a=" << hex << setw(4) << a
		<< ", o=" << hex << setw(3) << (int)ret
		<< ", r=" << *(nsim*)this
		<< endl;
	cur++;
	cerr << "a=" << hex << a << ", o=" << hex << ret << endl;

	return ret;
}

hpkey::hpkey(QRect krect, nsim::keycode_t code)
	:QRect(krect)
	,m_code(code)
{
}


