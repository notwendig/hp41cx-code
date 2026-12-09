/**
 * @file
 * @brief Qt-Rechnerfenster und Tastatur-/Mausbedienung.
 * @ingroup gui
 */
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
#include <QSettings>
#include <QApplication>
#include <QMenu>

#include "qtio.h"
#include <unistd.h>

#include "HP41.h"
#include "HP41TextDisplay.h"
#define MAX_KEY 41

namespace Ui {
class qtio;
}

/**
 * @brief Trefferrechteck mit unveränderlichem Hardwarecode und gedrücktem Zustand.
 * @ingroup gui
 */
class hpkey : public QRect
{
public:
	/**
	 * @brief Verknüpft krect mit dem Tastencode code und startet im losgelassenen Zustand.
	 */
	hpkey(QRect krect, NEWT::keycode_t code);
	/**
	 * @brief Hardwarecode bzw. Sondercode dieses Trefferbereichs.
	 */
	const NEWT::keycode_t m_code;
	/**
	 * @brief Liefert den momentan dargestellten Tastenzustand.
	 */
	operator bool (void) const {return m_state;}
	/**
	 * @brief Setzt den dargestellten Tastenzustand und liefert ihn zurück.
	 */
	bool operator = (bool to) { return m_state = to;}
protected:
	/**
	 * @brief true, solange diese Taste in der Oberfläche gedrückt dargestellt wird.
	 */
	bool  m_state;
};

class PrinterWindow;
/**
 * @brief Rechneroberfläche mit Tastaturübersetzung, LCD und Kontextmenü.
 * @ingroup gui
 * Besitzt die HP41-Maschine und den nichtmodalen Druckerdialog. CPU-Anzeigen
 * werden als kopierte Signalwerte an den GUI-Thread übertragen. Alle QWidget-
 * Methoden und Dateidialoge sind ausschließlich im GUI-Thread aufzurufen.
 */
class qtio : public QMainWindow
{
	Q_OBJECT

public:
	/**
	 * @brief Erstellt die Oberfläche, verbindet ihre Signale und startet den CPU-Thread.
	 */
	explicit qtio(QWidget *parent = 0);
	/**
	 * @brief Wartet über den Maschinendesktruktor auf das CPU-Ende und gibt Bildressourcen frei.
	 */
	~qtio();
	/**
	 * @brief Zeichnet Rechnerbild, gedrückte Tasten, LCD-Segmente und Indikatoren.
	 */
	virtual void paintEvent(QPaintEvent *e);

	/**
	 * @brief Übersetzt unterstützte Hosttasten in HP-Codes; ignoriert Auto-Repeat.
	 */
	virtual void keyPressEvent(QKeyEvent *event);
	/**
	 * @brief Gibt eine manuell betätigte Hosttaste frei; ignoriert Auto-Repeat.
	 */
	virtual void keyReleaseEvent(QKeyEvent *event);

	/**
	 * @brief Verschiebt das Fenster oder gibt eine beim Ziehen verlassene Taste frei.
	 */
	virtual void mouseMoveEvent(QMouseEvent *_event);
	/**
	 * @brief Aktiviert ein Trefferrechteck oder startet das Ziehen des Fensters.
	 */
	virtual void mousePressEvent(QMouseEvent *event);
	/**
	 * @brief Beendet einen Mausklick und gibt die Rechnerhardwaretaste zuverlässig frei.
	 */
	virtual void mouseReleaseEvent(QMouseEvent *event);
	/**
	 * @brief Öffnet das Kontextmenü an der vom Ereignis gemeldeten Bildschirmposition.
	 */
	virtual void contextMenuEvent(QContextMenuEvent *event);

	/**
	 * @brief Sucht den Trefferbereich für p in Fensterkoordinaten.
	 * @return Taste/Sonderbereich oder nullptr außerhalb aller Trefferrechtecke.
	 */
	hpkey* findKey(const QPoint &p);
	/**
	 * @brief Liefert die aktuell dargestellte gedrückte Taste oder nullptr.
	 */
	hpkey* findPressedKey(void);

	/**
	 * @brief Startet einen bereits beendeten Maschinen-Thread erneut.
	 */
	void start()
	{
		if(hp41_->isFinished())
			hp41_->start();
	}
protected:
	QMenu *ctmenu;
	QAction *ct_setclock;

signals:
	/**
	 * @brief Meldet einen Hardware-Tastencode bzw. HPK_NONE für das Loslassen.
	 */
	void sig_onkey(NEWT::keycode_t key);
private slots:
	/**
	 * @brief Zeigt Version, Autoren und Lizenzhinweise der Anwendung.
	 */
	void slot_about();
	/**
	 * @brief Wählt eine Programmdatei und zeigt Importerfolg oder -fehler an.
	 */
	void slot_load();
	/**
	 * @brief Öffnet bzw. aktiviert den Druckerdialog.
	 */
	void slot_print();
	/**
	 * @brief Wählt die Zieldatei und exportiert Hauptspeicherprogramme als RAW/HPTXT.
	 */
	void slot_export();

	/**
	 * @brief Kopiert einen LCD-Schnappschuss und plant das Neuzeichnen der Anzeige.
	 */
	void    slot_display(NEWT::DisplayBuffer bin);
	/**
	 * @brief Übersetzt die Indikator-Bitmaske in die Statuszeile über dem LCD.
	 */
	void    slot_mode(NEWT::HP41TextDisplay::ann_t ann);
	/** @brief Liest den Schablonenordner neu ein und öffnet die Auswahl am Halter. */
	void slot_overlayMenu();
	/**
	 * @brief Speichert die Fensterposition und beendet die Qt-Ereignisschleife.
	 */
	void	slot_hpquit(void)
	{
		QSettings settings;
		settings.beginGroup("MainWindow");
		settings.setValue("pos", pos());
		settings.endGroup();
		QApplication::quit();
	}
	/**
	 * @brief Holt die vorhandene Instanz nach vorn und weckt die Maschine.
	 */
	void	slot_ontop(void) {
		setWindowState( (windowState() & ~Qt::WindowMinimized) | Qt::WindowActive);
		raise();
		activateWindow();
		hp41_->poweron();
	};

protected:

	const QPixmap m_bmap_backround;
	const QPixmap m_bmap_backround_down;
	const QPixmap *m_bmap_schablone;

	// HP 14 Segment LCD Display
	/*    ___a____
	 *   |\  |  /|
	 *   f g h i b
	 *   |  \|/  |
	 *   --n- -j-- .p
	 *   |  /|\  |
	 *   e m l k c
	 *   |/  |  \| .q
	 *   ----d---- ,r
	 *
	 *   ----o----
	 *    Cx0 Cx1 Cx2 Cx3 Cx4 Cx5
	 * R0  g   a   h   i   b   p
	 * R1  n   f   l   j   c   q
	 * R2  an  e   d   k   o   r
	 */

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
		,_I = 0x00100
		,_J = 0x00200
		,_K = 0x00400
		,_L = 0x00800
		,_M = 0x01000
		,_N = 0x02000
		,_o = 0x04000
		,_p = 0x08000
		,_q = 0x10000
		,_r = 0x20000


	} lcd14_t;
	QPixmap *m_14seg[18];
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
	void selectOverlay(const QString &file);
	QPixmap overlay_;
	QString overlayFile_;
	QMenu *overlayMenu_ = nullptr;
	std::unique_ptr<Ui::qtio> ui;
	NEWT::HP41* hp41_;
	PrinterWindow *printer_;

	QFuture<void> future_;
};

#endif // QTIO_H
