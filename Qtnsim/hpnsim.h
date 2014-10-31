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

#ifndef HPBASEBUTTON_H
#define HPBASEBUTTON_H

#include <QWidget>
#include <QPainter>
#include <QThread>
#include <QString>
#include <QtConcurrentRun>

#include "nsim.h"

// Helper Thread Class to Run Eric's NUT Emulation on Qt Environment
// Eric's NUT Emulation was wrapped by class nsim :)
class HPThread : public QThread, public nsim
{
	Q_OBJECT
public:
	HPThread(int argc, char **argv);
	~HPThread();
protected:
	const QPixmap *m_schablone[3];
	unsigned m_curSchablone;
//    QFuture<void> m_hp;     // Eric's NSIM runs in concurency to Qt GUI.

//	virtual keycode_t check_keyboard (void);  // Used by NSIM to check for key-input
	virtual void update_display (ann_t mode, const unsigned short *bin); // Delegate NSIM's Display to Qt-GUI
	void run();

public slots:
	void slot_onkey(unsigned keycode); // Delegate key-codes fromQt-GUI to QtNSIM-Wrapper
signals:
	void signal_display(const unsigned short *bin);// Send NSIM's Number-Display to Qt-GUI
	void signal_mode(unsigned);    // Send NSIM's Modus-Display to Qt-GUI
	void signal_close();                   // Send NSIM's Exit request to Qt-Process.
	void signal_schablone(const QPixmap* schablone); // Set keyboard schablone
private:
	const char* ann_to_buf(void);
};

class hpkey : public QRect
{
public:
	hpkey(QRect krect, nsim::keycode_t code);
	const nsim::keycode_t m_code;
	operator bool (void) const {return m_state;}
	bool operator = (bool to) { return m_state = to;}
protected:
	bool  m_state;
};

#endif // HPBASEBUTTON_H
