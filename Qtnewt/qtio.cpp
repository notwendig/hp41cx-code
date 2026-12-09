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

#include "qtio.h"
#include "ModuleDialog.h"
#include "PrinterWindow.h"
#include "Overlay.h"
#include <QActionGroup>
#include <QDesktopServices>
#include <QDir>
#include <QUrl>
#include <QToolButton>
#include <QFileDialog>
#include <QFileInfo>
#include <QMessageBox>
#include "ui_qtio.h"

#include <Qt>
#include <QPainter>
#include <QKeyEvent>
#include <QPaintEvent>
#include <QDebug>
#include <QFontDatabase>
#include <QByteArray>
#include <QMenu>
#include <iomanip>
#include <assert.h>

// QFont ( const QString & family, int pointSize = -1, int weight = -1, bool italic = false )
#define NOTWENDIG 0x0020, 0x0020, 0x0020, 0x0020, 0x0020, 0x0020, 0x0020, 0x0020, 0x0020, 0x0020, 0x0020, 0x0020

qtio::qtio(QWidget *parent)
	:QMainWindow(parent, Qt::FramelessWindowHint)
	,m_bmap_backround(":/pictures/backround.png")
	,m_bmap_backround_down(":/pictures/backround-down.png")
	,m_bmap_schablone(0)
	,m_size100(m_bmap_backround.size())
	,m_numbRect(m_key[0])
	,m_numbDisplay("")
	,m_binDisplay{NOTWENDIG}
	,m_mode(NEWT::HP41TextDisplay::ann_NONE)
	,m_modeRect(m_key[0])
	,m_modeDisplay("")
	,m_modeFont{"FreeMono", 10, QFont::Bold, false}
	,ui(new Ui::qtio)
	,hp41_(new NEWT::HP41(this))
	,printer_(new PrinterWindow(this))
{
	QSettings settings;
	settings.beginGroup("MainWindow");

	//setStyleSheet("background:transparent;");
	setAttribute(Qt::WA_TranslucentBackground);
	setWindowIcon(QIcon(":/pictures/hp41.ico"));
	setWindowIconText("HP41CX");
	setWindowTitle("HP41CX");
	resize( m_bmap_backround.size());
	setFixedSize(m_bmap_backround.size());
	setMouseTracking(true);
	auto *minimize = new QToolButton(this);
	minimize->setObjectName("minimizeButton");
	minimize->setText(QString::fromUtf8("−"));
	minimize->setToolTip("Minimieren");
	minimize->setAccessibleName("Minimieren");
	minimize->setGeometry(width()-54, 15, 20, 18);
	minimize->setFocusPolicy(Qt::NoFocus);
	auto *exit = new QToolButton(this);
	exit->setObjectName("exitButton");
	exit->setText(QString::fromUtf8("×"));
	exit->setToolTip("Beenden und Rechnerzustand speichern");
	exit->setAccessibleName("Beenden");
	exit->setGeometry(width()-31, 15, 20, 18);
	exit->setFocusPolicy(Qt::NoFocus);
	const QString buttonStyle = "QToolButton { color: #ddd; background: #222; border: 0; border-radius: 2px; font-size: 15px; }"
		"QToolButton:hover { background: #505050; color: white; }"
		"QToolButton:pressed { background: #707070; }";
	minimize->setStyleSheet(buttonStyle);
	exit->setStyleSheet(buttonStyle+"QToolButton:hover { background: #a52c2c; }");
	connect(minimize, &QToolButton::clicked, this, &QWidget::showMinimized);
	connect(exit, &QToolButton::clicked, this, [this, exit] {
		exit->setEnabled(false);
		emit sig_onkey(NEWT::HPK_ESC);
	});

	QFontMetrics p( m_modeFont);
	QString label( "BAT USER GRAD SHIFT 01234 PRGM ALPHA");
	QRectF sub = m_key[NEWT::HPK_NONE]; // Display rect
	QRectF fontBoundRect = p.boundingRect(sub.toRect(),0, label);
	m_modeFont.setPointSizeF(m_modeFont.pointSizeF()*sub.width() / fontBoundRect.width());

	for( int i = 0; i < 18; i++)
	{
		m_14seg[i] = new QPixmap(QString(":/pictures/%1.png") .arg(i));
	}

	int h = m_modeRect.height();
	m_modeRect.setHeight(h/3);
	m_modeRect.moveTop(m_modeRect.top()+(h-m_modeRect.height()));

	qRegisterMetaType<NEWT::keycode_t>("NEWT::keycode_t");
	connect(this,SIGNAL(sig_onkey(NEWT::keycode_t)),hp41_,SLOT(slot_onkey(NEWT::keycode_t)));
	move(settings.value("pos", QPoint(200, 200)).toPoint());
	settings.endGroup();
	const QStringList legacyOverlays = {QString(), ":/pictures/S0.png", ":/pictures/S1.png"};
	selectOverlay(settings.value("HP41/overlay", legacyOverlays.value(
		settings.value("HP41/schablone", 0).toInt())).toString());
	QDir().mkpath(calculatorConfigDirectory()+"/overlays");

	ctmenu = new QMenu(this);
	ct_setclock = new QAction(QString("Set Clock from &host"),this);

	ctmenu->addAction(ct_setclock);
	connect(ct_setclock,SIGNAL(triggered ( bool)),hp41_,SLOT(slot_setclock(bool)));
	ctmenu->addSeparator();
	auto *print=ctmenu->addAction("&Print…"); print->setObjectName("printAction");
	connect(print,&QAction::triggered,this,&qtio::slot_print);
	auto *load=ctmenu->addAction("&Load…"); load->setObjectName("loadAction");
	connect(load,&QAction::triggered,this,&qtio::slot_load);
	auto *exportText=ctmenu->addAction("&Export…"); exportText->setObjectName("exportAction");
	connect(exportText,&QAction::triggered,this,&qtio::slot_export);
	ctmenu->addSeparator();
	auto *modules=ctmenu->addAction("Module verwalten…");
	modules->setObjectName("manageModulesAction");
	modules->setShortcut(QKeySequence(Qt::Key_F2)); addAction(modules);
	connect(modules,&QAction::triggered,this,[this]{ ModuleDialog dialog(this); dialog.exec(); });
	ctmenu->addSeparator();
	auto *about=ctmenu->addAction("&About HP-41CX…");
	about->setObjectName("aboutAction");
	connect(about,&QAction::triggered,this,&qtio::slot_about);
	connect(printer_,&PrinterWindow::sig_mode,this,[this](unsigned mode){ hp41_->setPrinterMode(mode); });
	connect(printer_,&PrinterWindow::sig_key,this,[this](bool advance,bool pressed){ hp41_->setPrinterKey(advance,pressed); });
	connect(hp41_,&NEWT::HP41::sig_printerLine,this,[this](const QByteArray &line) {
		printer_->appendLine(line); printer_->show();
	},Qt::QueuedConnection);
	if(!hp41_->moduleLoadError().isEmpty())
	{
		QString error=hp41_->moduleLoadError();
		QTimer::singleShot(0,this,[this,error] {
			QMessageBox message(QMessageBox::Warning,"Modulkonfiguration nicht geladen",error+
				"\n\nDer Rechner startet ohne zusätzliche Module. Die Zuordnung kann unter „Module verwalten…“ korrigiert werden.",QMessageBox::Ok,this);
			message.setTextFormat(Qt::PlainText); message.exec();
		});
	}

	hp41_->start();
}


qtio::~qtio()
{
	for( int i = 0; i < 18; i++)
	{
		delete m_14seg[i];
	}
	delete hp41_;
}

void qtio::contextMenuEvent(QContextMenuEvent *event)
{
	ctmenu->exec(event->globalPos());
}

void qtio::slot_about()
{
	QMessageBox::about(this,"About HP-41CX",
		QString("<h3>HP-41CX</h3><p>Version %1</p>"
			"<p>Emulator des HP-41CX mit NUT-Prozessor und Phineas-Timer.</p>"
			"<p>Copyright 2014 J. W. Sievers<br>"
			"Basierend auf NSIM von Eric Smith und der C++-Portierung von Willi Sievers.</p>"
			"<p>Druckerschrift: Eric Smith (Nonpareil).<br>"
			"Programmtabellen: Leo Duran und A. R. Duell (LIFUTILS).<br>"
			"RAW-Import: nach V41 von Warren Furlow.</p>"
			"<p>GNU General Public License, Version 2.</p>").arg(QStringLiteral(HP41_VERSION)));
}

void qtio::slot_print()
{
	printer_->show(); printer_->raise(); printer_->activateWindow();
}

void qtio::slot_load()
{
	QSettings settings;
	QString file=QFileDialog::getOpenFileName(this,"HP-41-Programm laden",
		settings.value("Programs/directory",QDir::homePath()).toString(),
		"HP-41-Programme (*.raw *.RAW *.hptxt *.HPTXT);;HP-41-Textlisting (*.hptxt *.HPTXT);;HP-41-RAW (*.raw *.RAW)");
	if(file.isEmpty()) return;
	QString error=hp41_->loadProgram(file);
	if(!error.isEmpty())
	{
		QMessageBox message(QMessageBox::Warning,"Programm nicht geladen",error,QMessageBox::Ok,this);
		message.setTextFormat(Qt::PlainText); message.exec(); return;
	}
	settings.setValue("Programs/directory",QFileInfo(file).absolutePath());
	QMessageBox::information(this,"Programm geladen",
		QString("%1 wurde geladen.\nProgramm mit XEQ und seinem Label aufrufen.").arg(QFileInfo(file).fileName()));
}

void qtio::slot_export()
{
	QSettings settings; QString filter;
	QString file=QFileDialog::getSaveFileName(this,"HP-41-Programme exportieren",
		settings.value("Programs/directory",QDir::homePath()).toString()+"/programme.hptxt",
		"HP-41-Textlisting (*.hptxt);;HP-41-RAW (*.raw)",&filter);
	if(file.isEmpty()) return;
	if(QFileInfo(file).suffix().isEmpty()) file+=filter.contains("*.raw")?".raw":".hptxt";
	QString error=hp41_->exportPrograms(file);
	if(!error.isEmpty())
	{
		QMessageBox message(QMessageBox::Warning,"Programme nicht exportiert",error,QMessageBox::Ok,this);
		message.setTextFormat(Qt::PlainText); message.exec(); return;
	}
	settings.setValue("Programs/directory",QFileInfo(file).absolutePath());
}

void qtio::selectOverlay(const QString &file)
{
	QPixmap image;
	if(!file.isEmpty()) image = loadOverlay(file);
	overlayFile_ = image.isNull() ? QString() : file;
	overlay_ = image;
	m_bmap_schablone = overlay_.isNull() ? nullptr : &overlay_;
	QSettings().setValue("HP41/overlay", overlayFile_);
	update();
}

void qtio::slot_overlayMenu()
{
	if(overlayMenu_) delete overlayMenu_;
	overlayMenu_ = new QMenu(this);
	overlayMenu_->setObjectName("overlayMenu");
	auto *group = new QActionGroup(overlayMenu_);
	const QStringList modules = hp41_->loadedModuleNames();
	const QStringList programs = hp41_->loadedProgramLabels();
	auto add = [&](const QString &name, const QString &file)
	{
		auto *action = overlayMenu_->addAction(name);
		action->setData(file);
		action->setCheckable(true);
		action->setChecked(file == overlayFile_);
		QFont font = action->font();
		font.setBold(overlayAvailable(name, modules, programs));
		action->setFont(font);
		group->addAction(action);
		if(!file.isEmpty() && loadOverlay(file).isNull())
		{
			action->setEnabled(false);
			action->setToolTip("PNG nicht lesbar oder nicht unterstützte Größe (437×800, 320×460, 640×920).");
		}
		connect(action, &QAction::triggered, this, [this, file]{ selectOverlay(file); });
	};
	add("Keine Schablone", {});
	add("Leer", ":/pictures/S0.png");
	add("Stoppuhr", ":/pictures/S1.png");
	overlayMenu_->addSeparator();
	QDir directory(calculatorConfigDirectory()+"/overlays");
	for(const auto &file : directory.entryInfoList(QDir::Files | QDir::Readable, QDir::Name | QDir::IgnoreCase))
	{
		if(file.suffix().compare("png", Qt::CaseInsensitive) != 0) continue;
		add(file.completeBaseName().replace("&", "&&"), file.absoluteFilePath());
	}
	overlayMenu_->addSeparator();
	auto *open = overlayMenu_->addAction("Schablonenordner öffnen…");
	open->setToolTip(directory.absolutePath());
	connect(open, &QAction::triggered, this, [directory] {
		if(QDir().mkpath(directory.absolutePath()))
			QDesktopServices::openUrl(QUrl::fromLocalFile(directory.absolutePath()));
	});
	overlayMenu_->setToolTipsVisible(true);
	overlayMenu_->popup(mapToGlobal(QPoint(194, 207)));
}

void    qtio::slot_display(NEWT::DisplayBuffer bin)
{
	if(memcmp(m_binDisplay,bin.data(),sizeof(m_binDisplay)))
	{
		memcpy(m_binDisplay,bin.data(),sizeof(m_binDisplay));
		update(m_numbRect);
		usleep(200);
	}
}

void    qtio::slot_mode(NEWT::HP41TextDisplay::ann_t mode)
{
	if(m_mode != mode)
	{
		m_mode = mode;
		m_modeDisplay.clear();
		QTextStream ann(&m_modeDisplay);

		ann	<< (mode & NEWT::HP41TextDisplay::ann_BAT ? "BAT":"   ") << ' '
			<< (mode & NEWT::HP41TextDisplay::ann_USER ? "USER":"    ") << ' '
			<< (mode & NEWT::HP41TextDisplay::ann_G ? 'G':' ')
			<< (mode & NEWT::HP41TextDisplay::ann_RAD ? "RAD":"   ") << ' '
			<< (mode & NEWT::HP41TextDisplay::ann_SHIFT ? "SHIFT":"     ") << ' '
			<< (mode & NEWT::HP41TextDisplay::ann_0 ? '0':' ')
			<< (mode & NEWT::HP41TextDisplay::ann_1 ? '1':' ')
			<< (mode & NEWT::HP41TextDisplay::ann_2 ? '2':' ')
			<< (mode & NEWT::HP41TextDisplay::ann_3 ? '3':' ')
			<< (mode & NEWT::HP41TextDisplay::ann_4 ? '4':' ') << ' '
			<< (mode & NEWT::HP41TextDisplay::ann_PRGM ? "PRGM":"    ") << ' '
			<< (mode & NEWT::HP41TextDisplay::ann_ALPHA ? "ALPHA":"     ");

		update(m_modeRect);
		usleep(200);
	}
}

void qtio::paintEvent(QPaintEvent *e)
{
	QRect cl(e->region().boundingRect());
	QPainter painter(this);

	hpkey *key = findPressedKey();

	painter.drawPixmap(cl, m_bmap_backround, cl);

	if(key)
	{
		QRect is = key->intersected (cl);
		if(!is.isEmpty())
		{
			is.adjust(-10,-10,10,10);
			painter.drawPixmap(is, m_bmap_backround_down,is);
		}
	}

	painter.setCompositionMode(QPainter::CompositionMode_SourceOver);
	for(int d = 0; d < 12; d++)
	{
		QRect display = m_display[d].intersected (cl);
		if(!display.isEmpty())
		{

			unsigned char p = m_binDisplay[d] >> 8;
			unsigned char c = m_binDisplay[d] & 0xFF;
			unsigned seg = c < std::size(m_charmap) ? m_charmap[c] : 0;

			switch(p)
			{
			case 1 :
				seg |= _q|_r;break;
			case 2 :
				seg |= _p|_q;break;
			case 3 :
				seg |= _q;break;
			}
			for(unsigned s = 0; s < 18; s++)
			{
				if(seg & (1 << s))
					painter.drawPixmap(m_display[d],*m_14seg[s]);
			}
		}
	}

	if(!m_modeRect.intersected (cl).isEmpty())
	{
		painter.setFont(m_modeFont);
		painter.drawText(m_modeRect, /*m_modestr */m_modeDisplay);
	}

	if(m_bmap_schablone)
	{
		painter.drawPixmap(cl, *m_bmap_schablone, cl);
		if(key && NEWT::HPK_MODUL == key->m_code)
		{
			QRect tmp = *key;
			tmp.setTop(tmp.bottom()-15);
			QRect tmp2 = tmp;
			tmp2.moveRight(tmp.left());
			//painter.setBrush(QBrush(QColor(Qt::gray)));
			//painter.drawRoundRect(tmp,3,3);
			//painter.drawRoundRect(tmp2,3,3);
			painter.drawPixmap(tmp, *m_bmap_schablone, tmp2);
		}
	}

#if 0
	for(int i = 0; i < MAX_KEY; i++)
	{
		painter.setBrush(QBrush(QColor(Qt::gray)));
		painter.drawRoundRect(m_key[i],3,3);
		painter.setBrush(QBrush(QColor(Qt::transparent)));
		QRect is = m_key[i].adjusted(-10,-10,10,10);
		painter.drawRoundRect(is,3,3);
	}
#endif
}

hpkey* qtio::findKey(const QPoint &p)
{
	for(int i = 1; i < MAX_KEY; i++)
		if(m_key[i].contains(p))
			return &m_key[i];
	return 0;
}

hpkey* qtio::findPressedKey(void)
{
	for(int i = 0; i < MAX_KEY; i++)
		if(m_key[i])
			return &m_key[i];
	return 0;
}

void qtio::mouseMoveEvent(QMouseEvent *event)
{
	if((event->buttons() & Qt::LeftButton))
	{
		hpkey *key = findPressedKey();
		if(key && !key->contains(event->pos()))
		{
			*key = false;
			emit sig_onkey(NEWT::HPK_NONE);
			update(*key);
		}
		else if(!m_move.isNull())
		{
			const QPoint delta = event->globalPosition().toPoint() - m_move;
			move(x()+delta.x(), y()+delta.y());
			m_move =  event->globalPosition().toPoint();
		}
	}
}

void qtio::mousePressEvent(QMouseEvent *event)
{
	if (event->button()==Qt::LeftButton)
	{
		hpkey *key = findKey(event->pos());
		if(key && key->m_code == NEWT::HPK_MODUL)
		{
			slot_overlayMenu();
			return;
		}
		if(key && !*key)
		{
			*key = true;
			emit sig_onkey(key->m_code);
			update(*key);
		}
		else
			m_move = event->globalPosition().toPoint();
	}
}

void qtio::mouseReleaseEvent(QMouseEvent *event)
{
	if (event->button()==Qt::LeftButton)
	{
		hpkey *key = findPressedKey();
		if(key && *key)
		{
			*key = false;
			emit sig_onkey(NEWT::HPK_NONE);
			update(*key);
		}
		m_move = QPoint(0,0);
	}
}


void  qtio::keyPressEvent(QKeyEvent *event)
{
   if(event->isAutoRepeat()) return;
   NEWT::keycode_t key = NEWT::HPK_NONE;

   bool ctrl = event->modifiers() == Qt::ControlModifier;

	switch( event->key() )
	{
	  case Qt::Key_Escape: key = NEWT::HPK_ESC; break;
	  case Qt::Key_A: key = ctrl ? NEWT::HPK_ALPHA : NEWT::HPK_A; break;
	  case Qt::Key_B: key = NEWT::HPK_B; break;
	  case Qt::Key_C: key = NEWT::HPK_C; break;
	  case Qt::Key_D: key = NEWT::HPK_D; break;
	  case Qt::Key_E: key = NEWT::HPK_E; break;

	  case Qt::Key_F: key = NEWT::HPK_F; break;
	  case Qt::Key_G: key = NEWT::HPK_G; break;
	  case Qt::Key_H: key = NEWT::HPK_H; break;
	  case Qt::Key_I: key = NEWT::HPK_I; break;
	  case Qt::Key_J: key = NEWT::HPK_J; break;

	  case Qt::Key_K: key = NEWT::HPK_K; break;
	  case Qt::Key_L: key = NEWT::HPK_L; break;
	  case Qt::Key_M: key = NEWT::HPK_M; break;

	  case Qt::Key_N: key = NEWT::HPK_N; break;
	  case Qt::Key_O: key = ctrl ? NEWT::HPK_ON : NEWT::HPK_O; break;
	  case Qt::Key_P: key = ctrl ? NEWT::HPK_PRGM : NEWT::HPK_P; break;
	  case Qt::Key_Enter:
	  case Qt::Key_Return: key = NEWT::HPK_N; break;
	  case Qt::Key_Backspace: key = NEWT::HPK_BACK; break;
	  case Qt::Key_Delete: key = NEWT::HPK_BACK; break;

	  case Qt::Key_Q: key = NEWT::HPK_Q; break;
	  case Qt::Key_R: key = NEWT::HPK_R; break;
	  case Qt::Key_S: key = NEWT::HPK_S; break;
	  case Qt::Key_T: key = NEWT::HPK_T; break;
	  case Qt::Key_Minus: key = NEWT::HPK_Q; break;
	  case Qt::Key_7: key = NEWT::HPK_R; break;
	  case Qt::Key_8: key = NEWT::HPK_S; break;
	  case Qt::Key_9: key = NEWT::HPK_T; break;

	  case Qt::Key_U: key = ctrl ? NEWT::HPK_USER : NEWT::HPK_U; break;
	  case Qt::Key_V: key = NEWT::HPK_V; break;
	  case Qt::Key_W: key = NEWT::HPK_W; break;
	  case Qt::Key_X: key = NEWT::HPK_X; break;
	  case Qt::Key_Plus: key = NEWT::HPK_U; break;
	  case Qt::Key_4: key = NEWT::HPK_V; break;
	  case Qt::Key_5: key = NEWT::HPK_W; break;
	  case Qt::Key_6: key = NEWT::HPK_X; break;
	  case Qt::Key_Y: key = NEWT::HPK_Y; break;
	  case Qt::Key_Z: key = NEWT::HPK_Z; break;
	  case Qt::Key_Equal: key = NEWT::HPK_EQU; break;
	  case Qt::Key_Question: key = NEWT::HPK_QUE; break;
	  case Qt::Key_Asterisk: key = NEWT::HPK_Y; break;
	  case Qt::Key_1: key = NEWT::HPK_Z; break;
	  case Qt::Key_2: key = NEWT::HPK_EQU; break;
	  case Qt::Key_3: key = NEWT::HPK_QUE; break;
	  case Qt::Key_Colon: key = NEWT::HPK_DIV; break;
	  case Qt::Key_Space: key = NEWT::HPK_SPC; break;
	  case Qt::Key_Comma: key = NEWT::HPK_DOT; break;
	  case Qt::Key_Slash: key = NEWT::HPK_DIV; break;
	  case Qt::Key_0: key = NEWT::HPK_SPC; break;
	  case Qt::Key_Period: key = NEWT::HPK_DOT; break;
	  case Qt::Key_Shift:  key = NEWT::HPK_2nd; break;
	default:event->ignore();return;

	}
	event->accept();
	emit sig_onkey(key);
}

void  qtio::keyReleaseEvent(QKeyEvent *event)
{
	if(event->isAutoRepeat()) return;
	emit sig_onkey(NEWT::HPK_NONE);
}

hpkey qtio::m_key[MAX_KEY] = {
	hpkey(QRect( 40,  50, 357,  53), NEWT::HPK_NONE),// Display
	hpkey(QRect(194, 149,  47,  58), NEWT::HPK_MODUL),// Schablone

	hpkey(QRect( 29, 128,  68,  30), NEWT::HPK_ON),  // ON
	hpkey(QRect(105, 128,  68,  30), NEWT::HPK_USER),// USER
	hpkey(QRect(261, 128,  68,  30), NEWT::HPK_PRGM),// PRGM
	hpkey(QRect(336, 128,  68,  30), NEWT::HPK_ALPHA),// ALPHA


	hpkey(QRect( 57, 225,  47,  42), NEWT::HPK_A),  // SUM
	hpkey(QRect(126, 225,  47,  42), NEWT::HPK_B),  // 1_X
	hpkey(QRect(197, 224,  47,  42), NEWT::HPK_C),  // SQR
	hpkey(QRect(266, 224,  47,  42), NEWT::HPK_D),  // LOG
	hpkey(QRect(335, 224,  47,  42), NEWT::HPK_E),  // LN

	hpkey(QRect( 57, 295,  47,  42), NEWT::HPK_F),  // X<=>Y
	hpkey(QRect(126, 295,  47,  42), NEWT::HPK_G),  // R-down
	hpkey(QRect(197, 295,  47,  42), NEWT::HPK_H),  // SIN
	hpkey(QRect(266, 295,  47,  42), NEWT::HPK_I),  // COS
	hpkey(QRect(335, 295,  47,  42), NEWT::HPK_J),  // TAN

	hpkey(QRect( 57, 364,  47,  42), NEWT::HPK_2nd),// 2nd
	hpkey(QRect(127, 364,  47,  42), NEWT::HPK_K),  // XEQ
	hpkey(QRect(198, 364,  47,  42), NEWT::HPK_L),  // STO
	hpkey(QRect(267, 364,  47,  42), NEWT::HPK_M),  // RCL
	hpkey(QRect(336, 364,  47,  42), NEWT::HPK_SST),// SST

	hpkey(QRect( 57, 435, 120,  44), NEWT::HPK_N),  // ENTER
	hpkey(QRect(198, 435,  47,  42), NEWT::HPK_O),  // CHS
	hpkey(QRect(267, 435,  47,  42), NEWT::HPK_P),  // EEX
	hpkey(QRect(336, 435,  47,  42), NEWT::HPK_BACK),// <--


	hpkey(QRect( 57, 500,  49,  42), NEWT::HPK_Q),  // -
	hpkey(QRect(144, 500,  52,  42), NEWT::HPK_R),  // 7
	hpkey(QRect(237, 500,  52,  42), NEWT::HPK_S),  // 8
	hpkey(QRect(330, 500,  52,  42), NEWT::HPK_T),  // 9

	hpkey(QRect( 57, 568,  47,  42), NEWT::HPK_U),  // +
	hpkey(QRect(144, 568,  52,  42), NEWT::HPK_V),  // 4
	hpkey(QRect(237, 568,  52,  42), NEWT::HPK_W),  // 5
	hpkey(QRect(330, 568,  52,  42), NEWT::HPK_X),  // 6

	hpkey(QRect( 57, 638,  47,  42), NEWT::HPK_Y),  // *
	hpkey(QRect(144, 638,  52,  42), NEWT::HPK_Z),  // 1
	hpkey(QRect(237, 638,  52,  42), NEWT::HPK_EQU),// 2
	hpkey(QRect(330, 638,  52,  42), NEWT::HPK_QUE),// 3

	hpkey(QRect( 57, 708,  47,  42), NEWT::HPK_DIV),// /
	hpkey(QRect(144, 708,  52,  42), NEWT::HPK_SPC),// 0
	hpkey(QRect(237, 708,  52,  42), NEWT::HPK_DOT),// .
	hpkey(QRect(330, 708,  52,  42), NEWT::HPK_RS), // RS
};

const char* qtio::m_modestr = "BAT USER GRAD SHIFT 01234 PRGRM ALPHA";
#define DLEFT   47
#define DTOP	50
#define WIDTH	27
#define DHIGHT	35
#define HSTEP (WIDTH +2)

const QRect qtio::m_display[12] = {
	QRect( DLEFT +  0 * HSTEP, DTOP, WIDTH, DHIGHT),
	QRect( DLEFT +  1 * HSTEP, DTOP, WIDTH, DHIGHT),
	QRect( DLEFT +  2 * HSTEP, DTOP, WIDTH, DHIGHT),
	QRect( DLEFT +  3 * HSTEP, DTOP, WIDTH, DHIGHT),
	QRect( DLEFT +  4 * HSTEP, DTOP, WIDTH, DHIGHT),
	QRect( DLEFT +  5 * HSTEP, DTOP, WIDTH, DHIGHT),
	QRect( DLEFT +  6 * HSTEP, DTOP, WIDTH, DHIGHT),
	QRect( DLEFT +  7 * HSTEP, DTOP, WIDTH, DHIGHT),
	QRect( DLEFT +  8 * HSTEP, DTOP, WIDTH, DHIGHT),
	QRect( DLEFT +  9 * HSTEP, DTOP, WIDTH, DHIGHT),
	QRect( DLEFT + 10 * HSTEP, DTOP, WIDTH, DHIGHT),
	QRect( DLEFT + 11 * HSTEP, DTOP, WIDTH, DHIGHT),
};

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
 *   ----o----
 *    Cx0 Cx1 Cx2 Cx3 Cx4 Cx5
 * R0  g   a   h   i   b   p
 * R1  n   f   l   j   c   q
 * R2  an  e   d   k   o   r
 */

const unsigned qtio::m_charmap[0x50] = {
	//A  B  C  D  E  F  G  H  I  J  K  L  M  N - O  P  Q  R
	// 0x
	 _A|_B|__|_D|_E|_F|__|_H|__|_J|__|__|__|__ // x0 @
	,_A|_B|_C|__|_E|_F|__|__|__|_J|__|__|__|_N // x1 A
	,_A|_B|_C|_D|__|__|__|_H|__|_J|__|_L|__|__ // x2 B
	,_A|__|__|_D|_E|_F|__|__|__|__|__|__|__|__ // x3 C
	,_A|_B|_C|_D|__|__|__|_H|__|__|__|_L|__|__ // x4 D
	,_A|__|__|_D|_E|_F|__|__|__|_J|__|__|__|_N // x5 E
	,_A|__|__|__|_E|_F|__|__|__|_J|__|__|__|_N // x6 F
	,_A|__|_C|_D|_E|_F|__|__|__|_J|__|__|__|__ // x7 G
	,__|_B|_C|__|_E|_F|__|__|__|_J|__|__|__|_N // x8 H
	,_A|__|__|_D|__|__|__|_H|__|__|__|_L|__|__ // x9 I
	,__|_B|_C|_D|_E|__|__|__|__|__|__|__|__|__ // xA J
	,__|__|__|__|_E|_F|__|__|_I|__|_K|__|__|_N // xB K
	,__|__|__|_D|_E|_F|__|__|__|__|__|__|__|__ // xC L
	,__|_B|_C|__|_E|_F|_G|__|_I|__|__|__|__|__ // xD M
	,__|_B|_C|__|_E|_F|_G|__|__|__|_K|__|__|__ // xE N
	,_A|_B|_C|_D|_E|_F|__|__|__|__|__|__|__|__ // xF O
	// 1x
	,_A|_B|__|__|_E|_F|__|__|__|_J|__|__|__|_N // x0 P
	,_A|_B|_C|_D|_E|_F|__|__|__|__|_K|__|__|__ // x1 Q
	,_A|_B|__|__|_E|_F|__|__|__|_J|_K|__|__|_N // x2 R
	,_A|__|_C|_D|__|_F|__|__|__|_J|__|__|__|_N // x3 S
	,_A|__|__|__|__|__|__|_H|__|__|__|_L|__|__ // x4 T
	,__|_B|_C|_D|_E|_F|__|__|__|__|__|__|__|__ // x5 U
	,__|__|__|__|_E|_F|__|__|_I|__|__|__|_M|__ // x6 V
	,__|_B|_C|__|_E|_F|__|__|__|__|_K|__|_M|__ // x7 W
	,__|__|__|__|__|__|_G|__|_I|__|_K|__|_M|__ // x8 X
	,__|__|__|__|__|__|_G|__|_I|__|__|_L|__|__ // x9 Y
	,_A|__|__|_D|__|__|__|__|_I|__|__|__|_M|__ // xA Z
	,_A|__|__|_D|_E|_F|__|__|__|__|__|__|__|__ // xB [
	,__|__|__|__|__|__|_G|__|__|__|_K|__|__|__ // xC \.
	,_A|_B|_C|_D|__|__|__|__|__|__|__|__|__|__ // xD ]
	,_A|_B|__|__|__|__|__|__|_I|__|__|__|_M|__ // xE
	,__|__|__|_D|__|__|__|__|__|__|__|__|__|__ // xF _
	// 2x
	,__|__|__|__|__|__|__|__|__|__|__|__|__|__ // x0
	,__|__|__|__|__|__|__|_H|__|__|__|_L|__|__ // x1 |
	,__|__|__|__|__|_F|__|_H|__|__|__|__|__|__ // x2 "
	,__|_B|_C|_D|__|__|__|_H|__|_J|__|_L|__|_N // x3
	,_A|__|_C|_D|__|_F|__|_H|__|__|__|_L|__|__ // x4 $
	,__|__|_C|__|__|_F|_G|__|_I|_J|_K|__|_M|_N // x5 %
	,_A|__|_C|_D|__|__|_G|_H|__|__|_K|__|_M|__ // x6
	,__|__|__|__|__|__|__|_H|__|__|__|__|__|__ // x7
	,__|__|__|__|__|__|__|__|_I|__|_K|__|__|__ // x8 (
	,__|__|__|__|__|__|_G|__|__|__|__|__|_M|__ // x9 )
	,__|__|__|__|__|__|_G|_H|_I|_J|_K|_L|_M|_N // xA *
	,__|__|__|__|__|__|__|_H|__|_J|__|_L|__|_N // xB +
	,__|__|__|__|__|__|__|__|_I|_J|_K|__|__|_N // xC -<-
	,__|__|__|__|__|__|__|__|__|_J|__|__|__|_N // xD -
	,__|__|__|__|__|__|_G|__|__|_J|__|__|_M|_N // xE ->-
	,__|__|__|__|__|__|__|__|_I|__|__|__|_M|__ // xF /
	// 3x
	,_A|_B|_C|_D|_E|_F|__|__|_I|__|__|__|_M|__ // x0 0
	,__|_B|_C|__|__|__|__|__|__|__|__|__|__|__ // x1 1
	,_A|_B|__|_D|_E|__|__|__|__|_J|__|__|__|_N // x2 2
	,_A|_B|_C|_D|__|__|__|__|__|_J|__|__|__|_N // x3 3
	,__|_B|_C|__|__|_F|__|__|__|_J|__|__|__|_N // x4 4
	,_A|__|_C|_D|__|__|_G|__|__|_J|__|__|__|__ // x5 5
	,_A|__|_C|_D|_E|_F|__|__|__|_J|__|__|__|_N // x6 6
	,_A|_B|_C|__|__|__|__|__|__|__|__|__|__|__ // x7 7
	,_A|_B|_C|_D|_E|_F|__|__|__|_J|__|__|__|_N // x8 8
	,_A|_B|_C|_D|__|_F|__|__|__|_J|__|__|__|_N // x9 9
	,_A|_B|_C|_D|_E|_F|_G|_H|_I|_J|_K|_L|_M|_N // xA
	,__|__|__|__|__|__|__|__|__|__|__|_L|__|_N // xB
	,__|__|__|_D|__|__|__|__|_I|__|__|__|_M|__ // xC <
	,__|__|__|_D|__|__|__|__|__|_J|__|__|__|_N // xD =
	,__|__|__|_D|__|__|_G|__|__|__|_K|__|__|__ // xE >
	,_A|_B|__|__|__|__|__|__|__|_J|__|_L|__|__ // xF ?

	// 10x = 4x              __|               __|
	,__|__|__|__|_E|_F|__|_H|__|__|__|__|__|__ // x0
	,__|__|_C|_D|_E|__|__|__|__|__|_K|__|__|_N // x1 a
	,__|__|_C|_D|_E|_F|__|__|__|_J|__|__|__|_N // x2 b
	,__|__|__|_D|_E|__|__|__|__|_J|__|__|__|_N // x3 c
	,__|_B|_C|_D|_E|__|__|__|__|_J|__|__|__|_N // x4 d
	,__|__|__|_D|_E|__|__|__|__|_J|__|__|__|_N // x5 e
	,_A|_B|__|__|__|__|__|__|__|__|__|__|__|__ // x6
	,_A|__|__|__|__|__|__|_H|__|__|__|__|__|__ // x7
	,_A|__|__|__|__|__|__|_H|__|__|__|__|_M|_N // x8
	,_A|__|__|__|__|__|__|_H|__|__|_K|__|_M|__ // x9
	,_A|__|__|__|__|__|__|_H|__|__|__|__|_M|_N // xA
	,_A|__|__|__|__|__|__|_H|__|_J|_K|__|_M|_N // xB
	,__|_B|__|__|__|__|__|_H|_I|__|__|__|_M|__ // xC
	,__|__|__|_D|__|__|__|__|_I|_J|__|_L|__|_N // xD
	,_A|__|__|_D|__|__|_G|__|__|__|__|__|_M|__ // xE
	,__|__|__|_D|__|__|__|__|_I|__|__|_L|_M|__ // xF
};


hpkey::hpkey(QRect krect, NEWT::keycode_t code)
	:QRect(krect)
	,m_code(code)
	,m_state(false)
{
}
