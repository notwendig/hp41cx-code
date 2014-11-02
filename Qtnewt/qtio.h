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

#ifndef QTIO_H
#define QTIO_H
#include <pthread.h>

#include <QMainWindow>
#include <QList>
#include <QMutex>
#include <QTimer>
#include <QMetaType>
#include <QFuture>

#include "qtio.h"
#include <unistd.h>

#include "HP41.h"
#include "HP41TextDisplay.h"
#define MAX_KEY 42

namespace Ui {
class qtio;
}

//Q_DECLARE_METATYPE(NEWT::HP41TextDisplay::ann_t)
//Q_DECLARE_METATYPE(const unsigned short*)

class hpkey : public QRect
{
public:
	hpkey(QRect krect, NEWT::keycode_t code);
	const NEWT::keycode_t m_code;
	operator bool (void) const {return m_state;}
	bool operator = (bool to) { return m_state = to;}
protected:
	bool  m_state;
};

class qtio : public QMainWindow
{
	Q_OBJECT

public:
	explicit qtio(int argc, char **argv, QWidget *parent = 0);
	~qtio();
	virtual void paintEvent(QPaintEvent *e);

	virtual void keyPressEvent(QKeyEvent *event);
	virtual void keyReleaseEvent(QKeyEvent *event);

	virtual void mouseMoveEvent(QMouseEvent *_event);
	virtual void mousePressEvent(QMouseEvent *event);
	virtual void mouseReleaseEvent(QMouseEvent *event);


	void handle_display(const NEWT::HP41TextDisplay *display);

	hpkey* findKey(const QPoint &p);
	hpkey* findPressedKey(void);

	void start()
	{
		if(hp41_->isFinished())
			hp41_->start();
	}

signals:
	void sig_onkey(NEWT::keycode_t key);
private slots:
	void    slot_display(const unsigned short *bin);
	void    slot_mode(NEWT::HP41TextDisplay::ann_t ann);
	void    slot_schablone(const QPixmap* schablone);
	void	slot_hpquit(void) { exit(0);}
protected:

	const QPixmap m_bmap_backround;
	const QPixmap m_bmap_backround_down;
	const QPixmap *m_bmap_schablone;
	typedef enum {
		 __ = 0
		,_A = 0x00001
		,_B = 0x00002
		,_C = 0x00004
		,_D = 0x00008
		,_E = 0x00010
		,_F = 0x00020
		,_G = 0x00040
		,_H = 0x00080
		,_J = 0x00100
		,_K = 0x00200
		,_L = 0x00400
		,_M = 0x00800
		,_N = 0x01000
		,_P = 0x02000
		,DP = 0x04000
		,SC = 0x08000
		,DD = 0x10000
	} lcd14_t;
	QPixmap *m_14seg[17];
	static const unsigned m_charmap[0x50];
	static const char *m_modestr;
	static const QRect m_display[12];

	QSize m_size100;
	static hpkey m_key[MAX_KEY];

	QRect   m_numbRect;
	QString m_numbDisplay;
	unsigned short m_binDisplay[NEWT::HP41TextDisplay::DSIZE];
	NEWT::HP41TextDisplay::ann_t m_mode;
	QRect   m_modeRect;
	QString m_modeDisplay;
	QFont   m_modeFont;

	QPoint  m_move;

	int m_appFontId;
private:
	Ui::qtio *ui;
	NEWT::HP41* hp41_;

	QFuture<void> future_;
};

#endif // QTIO_H
