/**
 * @file
 * @brief Phineas-Uhren, Alarme und Intervalltimer.
 * @ingroup core
 */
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
#include <pthread.h>
#include <time.h>
#include <sys/time.h>
#include <atomic>
#include <mutex>
#include <thread>

namespace NEWT {

/*
 * Phineas clock chip in Time Module and 41CX
 */
#define HZ10240 10240 //9765625UL // periode 1/10240Hz * 100 in nanosec.

/**
 * @brief Phineas-Uhren-, Alarm- und Intervalltimer des HP-41CX.
 * @ingroup devices
 * Ein eigener Thread liest periodische CLOCK_MONOTONIC-timerfd-Ereignisse.
 * Register- und Statuszugriffe sowie Zustandsstreams verwenden denselben Mutex.
 * Uhren laufen intern in BCD-Hundertstelsekunden; Hostzeit wird als lokale Zeit
 * seit dem 1. Januar 1900 in Uhr A übernommen.
 * @note Testmodusbits werden gespeichert; eine vollständige physikalische
 * Testmodus- oder Quarzsimulation ist damit nicht zugesichert.
 */
class NewTPhineas: public NewTPeriphery
{
public:

	/**
	 * @brief Initialisiert einen gestoppten Timer mit Power-up-Status und startet den Tick-Thread.
	 * @param start Peripherieadresse, üblicherweise PF_TIMER.
	 * @param size Gerätegröße, üblicherweise eins.
	 * @throws std::system_error Wenn timerfd oder der Worker-Thread nicht angelegt werden kann.
	 */
	NewTPhineas(address_t start, address_t size);
	/**
	 * @brief Stoppt den Worker, wartet auf dessen Ende und schließt den timerfd.
	 */
	~NewTPhineas();

	/**
	 * @brief Liest ein Register der aktuell gewählten Uhr bzw. den Timerstatus.
	 * @param addr Die unteren vier Bits wählen den Lese-Befehl.
	 * @return Interne Ergebnisreferenz; vor dem nächsten get()-Aufruf kopieren.
	 * @note Uhr-Lesezugriffe maskieren die beiden niederwertigsten BCD-Ziffern.
	 */
	virtual const Register& get(address_t addr);
	/**
	 * @brief Führt Schreib-, Steuer- oder A/B-Auswahlbefehle aus.
	 * @param addr Die unteren vier Bits wählen den Befehl; 0xE wählt B, 0xF wählt A.
	 * @param c Schreibdaten bzw. Statusmaske; Steuerbefehle ignorieren den Inhalt.
	 */
	virtual void  set(address_t addr, const Register& c);
	/**
	 * @brief Liefert die externen Alarm- und Service-Request-Bits.
	 * @param seldev true, wenn die CPU dieses Gerät mit PFAD=C ausgewählt hat.
	 * @return SER für anstehende Ereignisse sowie ALM zusätzlich bei ausgewähltem Gerät.
	 */
	virtual pstatus_t st(bool seldev) const;

	/**
	 * @brief Setzt Uhr A auf die lokale Hostzeit und schaltet ihren Zähler ein.
	 */
	void	set2host(void);	// set clock to host clock

	/**
	 * @brief Interne Timer-Statusbits und externe NUT-Flagmasken.
	 * @note ALM und TESTB teilen einen Zahlenwert, gehören aber zu verschiedenen
	 * Statusräumen: externer Flagbus bzw. interner Timerstatus.
	 */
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

	/**
	 * @brief Gibt die Namen der gesetzten Timer-Statusbits für Diagnoseausgaben aus.
	 */
	friend ostream& operator << (ostream& os, const PHINEASFLG_t flg);
	/**
	 * @brief Liest und prüft einen Timerzustand bis END.
	 * Laufende Uhren werden um die seit dem gespeicherten Zeitstempel verstrichene
	 * positive Zeit weitergestellt. Unplausible Werte setzen den Stream auf failbit.
	 */
	friend istream& operator >> (istream& is,       NewTPhineas& opj);
	/**
	 * @brief Schreibt einen unter der Timersperre aufgenommenen Zustand mit Hostzeitstempel.
	 */
	friend ostream& operator << (ostream& os, const NewTPhineas& obj);

protected:
	/**
	 * @brief Interne Indizes für die beiden voneinander unabhängigen Uhren.
	 */
	typedef enum {TIMER_A , TIMER_B, TIMER_MAX } hptimer_t;
	/**
	 * @brief Auswahl für den nächsten Uhr-, Alarm- oder Scratch-Registerzugriff.
	 */
	hptimer_t timer_reg_sel;
	/**
	 * @brief Liefert lokale Hostzeit in Hundertstelsekunden seit dem 1. Januar 1900.
	 */
	regvalue_t host_timer(void);
	/**
	 * @brief Wandelt eine Ganzzahl in die unteren 14 gepackten BCD-Ziffern um.
	 */
	regvalue_t bin2bcd(regvalue_t val);
	/**
	 * @brief Addiert gepackte BCD-Zahlen mit begrenzter Stellenzahl.
	 * @param val Linker BCD-Operand.
	 * @param sum Rechter BCD-Operand, standardmäßig ein Tick.
	 * @param digits Anzahl der zu berücksichtigenden Dezimalstellen.
	 * @return BCD-Summe oder null bei Überlauf.
	 */
	regvalue_t addbcd(regvalue_t val, regvalue_t sum=1, unsigned digits = 14);

	/**
	 * @brief Historisches, derzeit nicht ausgewertetes Sekunden-Weckfeld.
	 */
	int sec_wakeup;
	/**
	 * @brief Historisches, derzeit nicht ausgewertetes Minuten-Weckfeld.
	 */
	int min_wakeup;
	/**
	 * @brief Interne Ereignis-, Freigabe- und Testmodusbits.
	 */
	unsigned	timer_status_;
	/**
	 * @brief Gespeicherter BCD-Kalibrierfaktor einschließlich Vorzeichenbit.
	 */
	regvalue_t accuracy_factor;
	/**
	 * @brief Aktueller fünfstelliger BCD-Intervallzähler.
	 */
	unsigned	interval_timer_;
	/**
	 * @brief Vergleichswert des Intervalltimers.
	 */
	unsigned	interval_;

	/**
	 * @brief BCD-Zählerstände von Uhr A und Uhr B.
	 */
	regvalue_t clock_reg    [TIMER_MAX];
	/**
	 * @brief BCD-Alarmvergleichswerte beider Uhren.
	 */
	regvalue_t alarm_reg    [TIMER_MAX];
	/**
	 * @brief Von der Firmware frei verwendbare Scratch-Register beider Uhren.
	 */
	regvalue_t timer_scratch[TIMER_MAX];
private:

	std::atomic<bool> stopping_;
	Register result_;

	typedef struct
	{
		int timer_fd;
		unsigned hz;
		int		 acc;
		unsigned long long wakeups_missed;
	}periodic_info_t;

	periodic_info_t info_;
	/**
	 * @brief Legt den timerfd bei Bedarf an und stellt sein kalibriertes Intervall ein.
	 * @return null bei Erfolg, sonst -1 mit dem zugehörigen errno.
	 */
	int make_periodic (void);
	std::thread tthread_;
	mutable std::recursive_mutex tmutex_;
	/**
	 * @brief Historischer C-Thread-Einstieg, der an hptimer() weiterleitet.
	 */
	static void* handler(void *self); // timer int.handler
	/**
	 * @brief Verarbeitet alle aufgelaufenen Ticks und aktualisiert Zähler und Ereignisbits.
	 * Zwischen Lesevorgängen wird mit begrenzter Wartezeit gepollt, damit der
	 * Destruktor den Thread ohne dauerhaft blockierendes read() beenden kann.
	 */
	void *hptimer(void);
};

static const char token[] = {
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
enum tokenid {
	tm,
	cl,
	al,
	st,
	ac,
	it,
	ts,
	sl,
	END
};

} // namespace NEWT

#endif /* __NEWTPHINEAS_ */
