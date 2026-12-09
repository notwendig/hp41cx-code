/**
 * @file
 * @brief Regressionstests und Testhilfen: gui tests.
 * @ingroup tests
 */
#include "qtio.h"
#include "Overlay.h"
#include <QtTest/QtTest>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QFile>
#include <QDir>
#include <QAction>
#include <QTimer>
#include <QRegularExpression>
#include <QMessageBox>
#include <QFileDialog>
#include <QPushButton>
#include <QToolButton>
#include "PrinterWindow.h"
#include <sstream>

using namespace NEWT;

class TestWindow : public qtio
{
public:
	bool hasOverlay() const { return m_bmap_schablone!=nullptr; }
	QPixmap overlay() const { return m_bmap_schablone ? *m_bmap_schablone : QPixmap(); }
	QString modeText() const { return m_modeDisplay; }
	QMenu* menu() const { return ctmenu; }
	QString displayText() const
	{
		QString text;
		for(unsigned short value : m_binDisplay)
		{
			unsigned character = value & 0xFF;
			text += QChar(character < 0x20 ? character + 0x40 : character);
			if(value >> 8) text += '.';
		}
		return text.trimmed();
	}
};

class GuiTests : public QObject
{
	Q_OBJECT
private slots:
	void init()
	{
		// HOME is created exclusively for this executable in main().
		QFile::remove(QDir::homePath()+"/.qtnewt_ram");
		QSettings settings; settings.clear();
	}
	void keyboardMappings_data()
	{
		QTest::addColumn<int>("key"); QTest::addColumn<int>("modifiers"); QTest::addColumn<int>("expected");
		const std::pair<int,keycode_t> letters[]={{Qt::Key_A,HPK_A},{Qt::Key_B,HPK_B},{Qt::Key_C,HPK_C},
			{Qt::Key_D,HPK_D},{Qt::Key_E,HPK_E},{Qt::Key_F,HPK_F},{Qt::Key_G,HPK_G},{Qt::Key_H,HPK_H},
			{Qt::Key_I,HPK_I},{Qt::Key_J,HPK_J},{Qt::Key_K,HPK_K},{Qt::Key_L,HPK_L},{Qt::Key_M,HPK_M},
			{Qt::Key_N,HPK_N},{Qt::Key_O,HPK_O},{Qt::Key_P,HPK_P},{Qt::Key_Q,HPK_Q},{Qt::Key_R,HPK_R},
			{Qt::Key_S,HPK_S},{Qt::Key_T,HPK_T},{Qt::Key_U,HPK_U},{Qt::Key_V,HPK_V},{Qt::Key_W,HPK_W},
			{Qt::Key_X,HPK_X},{Qt::Key_Y,HPK_Y},{Qt::Key_Z,HPK_Z}};
		for(auto [key,expected] : letters)
			QTest::addRow("letter-%c",key) << key << 0 << int(expected);
		const std::pair<int,keycode_t> special[]={{Qt::Key_Escape,HPK_ESC},{Qt::Key_Enter,HPK_N},
			{Qt::Key_Return,HPK_N},{Qt::Key_Backspace,HPK_BACK},{Qt::Key_Delete,HPK_BACK},{Qt::Key_0,HPK_SPC},
			{Qt::Key_1,HPK_Z},{Qt::Key_2,HPK_EQU},{Qt::Key_3,HPK_QUE},{Qt::Key_4,HPK_V},{Qt::Key_5,HPK_W},
			{Qt::Key_6,HPK_X},{Qt::Key_7,HPK_R},{Qt::Key_8,HPK_S},{Qt::Key_9,HPK_T},
			{Qt::Key_Minus,HPK_Q},{Qt::Key_Plus,HPK_U},{Qt::Key_Asterisk,HPK_Y},{Qt::Key_Slash,HPK_DIV},
			{Qt::Key_Colon,HPK_DIV},{Qt::Key_Comma,HPK_DOT},{Qt::Key_Period,HPK_DOT},{Qt::Key_Space,HPK_SPC},
			{Qt::Key_Equal,HPK_EQU},{Qt::Key_Question,HPK_QUE},{Qt::Key_Shift,HPK_2nd}};
		for(auto [key,expected] : special) QTest::addRow("special-%x",key) << key << 0 << int(expected);
		for(auto [key,expected] : {std::pair{int(Qt::Key_A),HPK_ALPHA},std::pair{int(Qt::Key_O),HPK_ON},
			std::pair{int(Qt::Key_P),HPK_PRGM},std::pair{int(Qt::Key_U),HPK_USER}})
			QTest::addRow("control-%c",key) << key << int(Qt::ControlModifier) << int(expected);
	}
	void keyboardMappings()
	{
		QFETCH(int,key); QFETCH(int,modifiers); QFETCH(int,expected);
		qtio window;
		// Check the public input signal independently of CPU scanning speed.
		QObject::disconnect(&window,SIGNAL(sig_onkey(NEWT::keycode_t)),nullptr,nullptr);
		QSignalSpy keys(&window,&qtio::sig_onkey);
		QKeyEvent press(QEvent::KeyPress,key,Qt::KeyboardModifiers(modifiers));
		QApplication::sendEvent(&window,&press); QCOMPARE(keys.size(),1);
		QCOMPARE(int(keys[0][0].value<keycode_t>()),expected); QVERIFY(press.isAccepted());
		QKeyEvent release(QEvent::KeyRelease,key,Qt::KeyboardModifiers(modifiers));
		QApplication::sendEvent(&window,&release); QCOMPARE(keys.size(),2);
		QCOMPARE(keys[1][0].value<keycode_t>(),HPK_NONE);
	}
	void ignoredKeysAndAutoRepeat()
	{
		qtio window; QSignalSpy keys(&window,&qtio::sig_onkey);
		QKeyEvent unknown(QEvent::KeyPress,Qt::Key_F12,Qt::NoModifier);
		QApplication::sendEvent(&window,&unknown); QVERIFY(!unknown.isAccepted()); QVERIFY(keys.isEmpty());
		for(QEvent::Type type : {QEvent::KeyPress,QEvent::KeyRelease})
		{
			QKeyEvent repeated(type,Qt::Key_2,Qt::NoModifier,"2",true);
			QApplication::sendEvent(&window,&repeated);
		}
		QVERIFY(keys.isEmpty());
	}
	void mouseDraggingAndPainting()
	{
		TestWindow window; window.show(); QTest::qWait(20);
		QVERIFY(!window.findKey(QPoint(0,400)));
		QSignalSpy keys(&window,&qtio::sig_onkey);
		QTest::mousePress(&window,Qt::LeftButton,Qt::NoModifier,QPoint(60,140));
		QVERIFY(window.findPressedKey()); window.repaint();
		QMouseEvent leave(QEvent::MouseMove,QPointF(5,400),window.mapToGlobal(QPoint(5,400)),
			Qt::NoButton,Qt::LeftButton,Qt::NoModifier);
		QApplication::sendEvent(&window,&leave);
		QVERIFY(!window.findPressedKey()); QCOMPARE(keys.last()[0].value<keycode_t>(),HPK_NONE);
		QTest::mouseRelease(&window,Qt::LeftButton,Qt::NoModifier,QPoint(5,400));
		QPoint origin=window.pos();
		QTest::mousePress(&window,Qt::LeftButton,Qt::NoModifier,QPoint(10,400));
		QMouseEvent drag(QEvent::MouseMove,QPointF(20,410),window.mapToGlobal(QPoint(20,410)),
			Qt::NoButton,Qt::LeftButton,Qt::NoModifier);
		QApplication::sendEvent(&window,&drag); QCOMPARE(window.pos(),origin+QPoint(10,10));
		QTest::mouseRelease(&window,Qt::LeftButton,Qt::NoModifier,QPoint(20,410));
		QVERIFY(!window.grab().isNull());
	}
	void windowButtons()
	{
		TestWindow window; window.show(); QTest::qWait(400);
		auto *minimize = window.findChild<QToolButton*>("minimizeButton");
		auto *exit = window.findChild<QToolButton*>("exitButton");
		QVERIFY(minimize); QVERIFY(exit);
		QVERIFY(!minimize->geometry().intersects(exit->geometry()));
		QSignalSpy keys(&window, &qtio::sig_onkey);
		QTest::mouseClick(minimize, Qt::LeftButton);
		QVERIFY(window.isMinimized()); QVERIFY(keys.isEmpty());
		window.showNormal();
		auto *machine = window.findChild<HP41*>(); QVERIFY(machine->isRunning());
		QTest::mouseClick(exit, Qt::LeftButton);
		QCOMPARE(keys.count(),1);
		QCOMPARE(keys.first().first().value<keycode_t>(),HPK_ESC);
		QTRY_VERIFY_WITH_TIMEOUT(!machine->isRunning(),3000);
		QVERIFY(QFileInfo(QDir::homePath()+"/.qtnewt_ram").size() > 0);
		HP41 restored(nullptr); // The saved state must be readable on the next start.
	}
	void overlaysFromConfigDirectory()
	{
		const QString directory = calculatorConfigDirectory()+"/overlays";
		QVERIFY(QDir().mkpath(directory));
		const QString file = directory+"/Custom.PNG";
		QPixmap image(437,800); image.fill(Qt::red); QVERIFY(image.save(file,"PNG"));
		const QString genuine = QFINDTESTDATA("../overlays/Games CRAPS.png");
		QVERIFY(!genuine.isEmpty());
		QVERIFY(QFile::copy(genuine,directory+"/Genuine.png"));
		QPixmap bad(10,10); QVERIFY(bad.save(directory+"/Unsupported.png"));
		QFile corrupt(directory+"/Broken.png"); QVERIFY(corrupt.open(QIODevice::WriteOnly));
		corrupt.write("not a png"); corrupt.close();
		QVERIFY(loadOverlay(directory+"/Broken.png").isNull());
		QVERIFY(loadOverlay(directory+"/Unsupported.png").isNull());
		auto adapted = loadOverlay(directory+"/Genuine.png").toImage();
		QCOMPARE(adapted.size(),QSize(437,800));
		QCOMPARE(adapted.pixelColor(70,240).alpha(),0); // Keep the original key visible.
		QCOMPARE(adapted.pixelColor(100,50).alpha(),0); // Do not cover the LCD.
		{
			TestWindow window; window.show();
			QTest::mouseClick(&window,Qt::LeftButton,Qt::NoModifier,QPoint(210,160));
			auto *menu = window.findChild<QMenu*>("overlayMenu"); QVERIFY(menu);
			QAction *custom = nullptr; bool disabled = false;
			for(auto *action : menu->actions())
			{
				if(action->data().toString() == file) custom = action;
				if(action->text() == "Broken") disabled = !action->isEnabled();
			}
			QVERIFY(custom); QVERIFY(disabled); custom->trigger(); menu->hide();
			QCOMPARE(window.overlay().toImage().pixelColor(100,300),QColor(Qt::red));
			QCOMPARE(QSettings().value("HP41/overlay").toString(),file);
			QPixmap later(437,800); later.fill(Qt::green); QVERIFY(later.save(directory+"/Later.png"));
			QVERIFY(QMetaObject::invokeMethod(&window,"slot_overlayMenu",Qt::DirectConnection));
			menu = window.findChild<QMenu*>("overlayMenu");
			bool found = false;
			for(auto *action : menu->actions()) found |= action->text() == "Later";
			QVERIFY(found); menu->hide();
		}
		{
			TestWindow restored;
			QCOMPARE(restored.overlay().toImage().pixelColor(100,300),QColor(Qt::red));
		}
		QVERIFY(QFile::remove(file));
		{
			TestWindow missing; QVERIFY(!missing.hasOverlay());
		}
		QVERIFY(QDir(directory).removeRecursively());
	}
	void overlayAvailability()
	{
		QVERIFY(overlayAvailable("Games CRAPS", {"GAMES"}, {}));
		QVERIFY(overlayAvailable("Financial MONEY", {"FINANCE"}, {}));
		QVERIFY(overlayAvailable("Circuit Analysis LNAP", {"CIRCUIT"}, {}));
		QVERIFY(overlayAvailable("41Z", {"41Z4"}, {}));
		QVERIFY(overlayAvailable("Financial MONEY", {}, {"MONEY"}));
		QVERIFY(overlayAvailable("blackjac", {}, {"BLACKJAC"}));
		QVERIFY(!overlayAvailable("Games CRAPS", {"GAMESB12"}, {}));
		QVERIFY(!overlayAvailable("Games CRAPS", {"FINANCE"}, {"CRD"}));
		QVERIFY(!overlayAvailable("Custom", {}, {}));
		QTemporaryDir directory; QVERIFY(directory.isValid());
		const QString file = directory.filePath("program.hptxt");
		QFile program(file); QVERIFY(program.open(QIODevice::WriteOnly));
		program.write("LBL \"CUSTOM\"\n1\nEND\n"); program.close();
		const QString overlayFile = calculatorConfigDirectory()+"/overlays/CUSTOM.png";
		QVERIFY(QDir().mkpath(QFileInfo(overlayFile).absolutePath()));
		QPixmap image(437,800); image.fill(Qt::transparent); QVERIFY(image.save(overlayFile));
		TestWindow window; window.show(); QTest::qWait(400);
		auto *machine = window.findChild<HP41*>(); QVERIFY(machine);
		// A setting edited after startup is only pending, not loaded.
		QSettings().setValue("Modules/port1", "FINANCE.MOD");
		QVERIFY(!machine->loadedModuleNames().contains("FINANCE"));
		auto customBold = [&]() {
			QMetaObject::invokeMethod(&window,"slot_overlayMenu",Qt::DirectConnection);
			auto *menu = window.findChild<QMenu*>("overlayMenu");
			bool bold = false;
			for(auto *action : menu->actions())
				if(action->data().toString() == overlayFile) bold = action->font().bold();
			menu->hide(); return bold;
		};
		QVERIFY(!customBold());
		QTest::keyPress(&window,Qt::Key_O,Qt::ControlModifier); QTest::qWait(80);
		QTest::keyRelease(&window,Qt::Key_O,Qt::ControlModifier); QTest::qWait(200);
		QTest::keyPress(&window,Qt::Key_Backspace); QTest::qWait(80);
		QTest::keyRelease(&window,Qt::Key_Backspace); QTest::qWait(200);
		QString error = machine->loadProgram(file); QVERIFY2(error.isEmpty(),qPrintable(error));
		QVERIFY(machine->loadedProgramLabels().contains("CUSTOM"));
		QVERIFY(customBold());
		QVERIFY(QFile::remove(overlayFile));
	}
	void overlaysModeAndContextMenu()
	{
		TestWindow window; window.show(); QVERIFY(!window.hasOverlay());
		for(int index : {1, 2, 0})
		{
			QTest::mouseClick(&window,Qt::LeftButton,Qt::NoModifier,QPoint(210,160));
			auto *menu = window.findChild<QMenu*>("overlayMenu");
			QVERIFY(menu); QVERIFY(menu->isVisible());
			menu->actions().at(index)->trigger(); menu->hide();
			QCOMPARE(window.hasOverlay(),index != 0); window.repaint();
		}
		for(unsigned mask : {0xFFFU,0U})
		{
			QVERIFY(QMetaObject::invokeMethod(&window,"slot_mode",Qt::DirectConnection,
				Q_ARG(NEWT::HP41TextDisplay::ann_t,HP41TextDisplay::ann_t(mask))));
			QCOMPARE(window.modeText().contains("ALPHA"),mask!=0);
			QCOMPARE(window.modeText().contains("BAT"),mask!=0);
			window.repaint();
		}
		for(unsigned punctuation=0;punctuation<4;++punctuation)
		{
			DisplayBuffer data; data.fill((punctuation<<8)|1);
			QVERIFY(QMetaObject::invokeMethod(&window,"slot_display",Qt::DirectConnection,Q_ARG(NEWT::DisplayBuffer,data)));
			window.repaint();
		}
		QAction *clock=window.menu()->actions().first(); QSignalSpy triggered(clock,&QAction::triggered);
		clock->trigger(); QCOMPARE(triggered.size(),1);
		QTimer::singleShot(20,window.menu(),&QMenu::close);
		QContextMenuEvent context(QContextMenuEvent::Mouse,QPoint(10,400),window.mapToGlobal(QPoint(10,400)));
		QApplication::sendEvent(&window,&context);
		QVERIFY(!window.menu()->isVisible());
		QVERIFY(QMetaObject::invokeMethod(&window,"slot_ontop",Qt::DirectConnection));
	}
	void displayStateRoundTrip()
	{
		HP41TextDisplay display(0xFD, 1), restored(0xFD, 1);
		display.set(0, Register(0x123456789ABC));
		display.set(0x10, Register(0xABC));
		display.off();
		std::ostringstream saved; saved << display;
		std::istringstream input(saved.str()); input >> restored;
		QVERIFY(bool(input));
		std::ostringstream actual; actual << restored;
		QCOMPARE(actual.str(), saved.str());
		QVERIFY(!restored.status());
		std::istringstream corrupt("addr=0x00fd, size=1\nrc ffffffffffffff\nEND\n");
		corrupt >> restored;
		QVERIFY(corrupt.fail());
	}
	void queuedDisplayCopiesItsData()
	{
		qRegisterMetaType<DisplayBuffer>("NEWT::DisplayBuffer");
		HP41TextDisplay display(0xFD, 1);
		QList<DisplayBuffer> received;
		connect(&display, &HP41TextDisplay::sig_display, this,
			[&received](DisplayBuffer buffer) { received.append(buffer); }, Qt::QueuedConnection);
		display.set(0, Register(0x111111111111));
		display.set(0, Register(0x222222222222));
		QCoreApplication::processEvents();
		QCOMPARE(received.size(), 2);
		QCOMPARE(received[0][0], 1);
		QCOMPARE(received[1][0], 2);
	}
	void firmwareAndStateFiles()
	{
		HP41 machine(nullptr);
		QTemporaryDir directory;
		QVERIFY(directory.isValid());
		QString file = directory.filePath("zustand-ä.ram");
		QVERIFY(machine.saveRam(file));
		QVERIFY(machine.loadRam(file));
		QFile invalid(file);
		QVERIFY(invalid.open(QIODevice::WriteOnly | QIODevice::Truncate));
		invalid.write("RAM\nffff 1\nEND\n"); invalid.close();
		QVERIFY(!machine.loadRam(file));
		QVERIFY(invalid.open(QIODevice::WriteOnly | QIODevice::Truncate));
		invalid.close();
		QVERIFY(!machine.loadRam(file));
		QVERIFY(invalid.open(QIODevice::WriteOnly | QIODevice::Truncate));
		invalid.write("ROM FEHLER\n"); invalid.close();
		QVERIFY_EXCEPTION_THROWN(machine.loadRom(file), std::runtime_error);
	}
	void mouseReleaseAndShutdown()
	{
		qtio window;
		window.show();
		QSignalSpy keys(&window, &qtio::sig_onkey);
		QTest::mousePress(&window, Qt::LeftButton, Qt::NoModifier, QPoint(60, 140));
		QVERIFY(window.findPressedKey());
		QTest::mouseRelease(&window, Qt::LeftButton, Qt::NoModifier, QPoint(5, 400));
		QVERIFY(!window.findPressedKey());
		QVERIFY(keys.size() >= 2);
		QCOMPARE(keys.last().at(0).value<keycode_t>(), HPK_NONE);
		QTest::qWait(300);
		// Even unsupported LCD codes must not index beyond the segment table.
		DisplayBuffer unsupported; unsupported.fill(0x7F);
		QVERIFY(QMetaObject::invokeMethod(&window, "slot_display", Qt::DirectConnection,
			Q_ARG(NEWT::DisplayBuffer, unsupported)));
		window.repaint();
	}
	void calculatorArithmetic_data()
	{
		QTest::addColumn<QList<int>>("sequence"); QTest::addColumn<double>("expected");
		QTest::newRow("addition") << QList<int>{Qt::Key_2,Qt::Key_Return,Qt::Key_3,Qt::Key_Plus} << 5.0;
		QTest::newRow("subtraction") << QList<int>{Qt::Key_9,Qt::Key_Return,Qt::Key_4,Qt::Key_Minus} << 5.0;
		QTest::newRow("multiplication") << QList<int>{Qt::Key_6,Qt::Key_Return,Qt::Key_7,Qt::Key_Asterisk} << 42.0;
		QTest::newRow("division") << QList<int>{Qt::Key_8,Qt::Key_Return,Qt::Key_2,Qt::Key_Slash} << 4.0;
		QTest::newRow("square-root") << QList<int>{Qt::Key_9,Qt::Key_C} << 3.0;
		QTest::newRow("reciprocal") << QList<int>{Qt::Key_4,Qt::Key_B} << 0.25;
		QTest::newRow("negative") << QList<int>{Qt::Key_5,Qt::Key_O} << -5.0;
		QTest::newRow("decimal") << QList<int>{Qt::Key_1,Qt::Key_Period,Qt::Key_5,Qt::Key_Return,Qt::Key_2,Qt::Key_Asterisk} << 3.0;
		QTest::newRow("stack-swap") << QList<int>{Qt::Key_2,Qt::Key_Return,Qt::Key_8,Qt::Key_F,Qt::Key_Slash} << 4.0;
		QTest::newRow("logarithm") << QList<int>{Qt::Key_1,Qt::Key_0,Qt::Key_D} << 1.0;
	}
	void contextMenuAboutAndPrinter()
	{
		TestWindow window; window.show();
		for(const char *name:{"printAction","loadAction","exportAction","aboutAction"})
			QVERIFY(window.findChild<QAction*>(name));
		if(!qEnvironmentVariableIsEmpty("HP41_MENU_SCREENSHOT"))
		{
			window.menu()->popup(window.mapToGlobal(QPoint(10,400))); QTest::qWait(50);
			window.menu()->grab().save(qEnvironmentVariable("HP41_MENU_SCREENSHOT")); window.menu()->hide();
		}
		QString title,text;
		QTimer::singleShot(50,this,[&] {
			if(auto *message=qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))
			{
				title=message->windowTitle(); text=message->text();
				if(!qEnvironmentVariableIsEmpty("HP41_ABOUT_SCREENSHOT")) message->grab().save(qEnvironmentVariable("HP41_ABOUT_SCREENSHOT"));
				message->accept();
			}
		});
		window.findChild<QAction*>("aboutAction")->trigger();
		QVERIFY(title.contains("HP-41CX")); QVERIFY(text.contains("Version")); QVERIFY(text.contains("General Public License"));
		for(const char *action:{"loadAction","exportAction"})
		{
			QStringList filters;
			QTimer::singleShot(50,this,[&] {
				if(auto *dialog=qobject_cast<QFileDialog*>(QApplication::activeModalWidget()))
				{
					filters=dialog->nameFilters(); dialog->reject();
				}
			});
			window.findChild<QAction*>(action)->trigger();
			QVERIFY(filters.join(' ').contains("*.hptxt")); QVERIFY(filters.join(' ').contains("*.raw"));
		}
		window.findChild<QAction*>("printAction")->trigger();
		auto *printer=window.findChild<PrinterWindow*>("printerWindow"); QVERIFY(printer); QVERIFY(printer->isVisible());
		QByteArray columns(168,0); columns[0]=char(0x55); printer->appendLine(columns);
		auto image=printer->paperImage(); QCOMPARE(image.pixelIndex(0,0),1); QCOMPARE(image.pixelIndex(0,1),0);
		if(!qEnvironmentVariableIsEmpty("HP41_PRINTER_SCREENSHOT")) printer->grab().save(qEnvironmentVariable("HP41_PRINTER_SCREENSHOT"));
		printer->findChild<QPushButton*>("printerClear")->click(); QCOMPARE(printer->paperImage().pixelIndex(0,0),0);
	}
	void loadRunPrintAndExport_data()
	{
		QTest::addColumn<bool>("text");
		QTest::newRow("raw") << false;
		QTest::newRow("hptxt-with-comments") << true;
	}
	void annotatedFactorialProgram_data()
	{
		QTest::addColumn<bool>("commentMarkers");
		QTest::newRow("aligned-comments") << false;
		QTest::newRow("semicolon-comments") << true;
	}
	void annotatedFactorialProgram()
	{
		QFETCH(bool,commentMarkers);
		TestWindow window; window.show(); QTest::qWait(400);
		auto press=[&](int key,Qt::KeyboardModifiers modifiers=Qt::NoModifier) {
			QTest::keyPress(&window,Qt::Key(key),modifiers); QTest::qWait(80);
			QTest::keyRelease(&window,Qt::Key(key),modifiers); QTest::qWait(200);
		};
		press(Qt::Key_O,Qt::ControlModifier); press(Qt::Key_Backspace);
		auto *machine=window.findChild<HP41*>(); QVERIFY(machine);
		QString file=QFINDTESTDATA("fixtures/factorial-annotated.hptxt"); QVERIFY(!file.isEmpty());
		QTemporaryDir directory; QVERIFY(directory.isValid());
		if(commentMarkers)
		{
			QFile original(file); QVERIFY(original.open(QIODevice::ReadOnly));
			auto lines=QString::fromUtf8(original.readAll()).split('\n');
			for(auto &line:lines) if(line.size()>14) line[14]=';';
			file=directory.filePath("factorial.hptxt"); QFile marked(file); QVERIFY(marked.open(QIODevice::WriteOnly));
			marked.write(lines.join('\n').toUtf8()); marked.close();
		}
		QString error=machine->loadProgram(file); QVERIFY2(error.isEmpty(),qPrintable(error));
		press(Qt::Key_5);
		press(Qt::Key_K); press(Qt::Key_A,Qt::ControlModifier);
		for(int key:{Qt::Key_F,Qt::Key_A,Qt::Key_C}) press(key);
		press(Qt::Key_A,Qt::ControlModifier);
		auto result=[&] { bool ok=false; double x=QString(window.displayText()).remove('_').toDouble(&ok); return ok?x:-1; };
		QTRY_VERIFY2_WITH_TIMEOUT(result()==120,qPrintable(window.displayText()),5000);
	}
	void loadRunPrintAndExport()
	{
		QFETCH(bool,text);
		QTemporaryDir directory; QVERIFY(directory.isValid());
		QString source=directory.filePath(text?"sum.hptxt":"sum.raw");
		QFile file(source); QVERIFY(file.open(QIODevice::WriteOnly));
		file.write(text?QByteArray("; HP-41 listing\n001 LBL \"PLOAD\" ; comment\n002 2\n003 ENTER\n004 3 // comment\n005 +\n006 END\n"):
			QByteArray::fromHex("c000f600504c4f414412831340c0000d")); file.close();
		TestWindow window; window.show(); QTest::qWait(400);
		auto press=[&](int key,Qt::KeyboardModifiers modifiers=Qt::NoModifier) {
			QTest::keyPress(&window,Qt::Key(key),modifiers); QTest::qWait(80);
			QTest::keyRelease(&window,Qt::Key(key),modifiers); QTest::qWait(200);
		};
		auto execute=[&](const QString &name) {
			press(Qt::Key_K); press(Qt::Key_A,Qt::ControlModifier);
			for(QChar c:name) press(c.unicode());
			press(Qt::Key_A,Qt::ControlModifier);
		};
		press(Qt::Key_O,Qt::ControlModifier); press(Qt::Key_Backspace);
		auto *machine=window.findChild<HP41*>(); QVERIFY(machine);
		QString message=machine->loadProgram(source); QVERIFY2(message.isEmpty(),qPrintable(message));
		execute("PLOAD");
		QTRY_VERIFY2_WITH_TIMEOUT(window.displayText().startsWith("5"),qPrintable(window.displayText()),3000);
		execute("PRX");
		auto *printer=window.findChild<PrinterWindow*>("printerWindow"); QVERIFY(printer);
		auto printed=[&] {
			auto image=printer->paperImage();
			for(int y=0;y<image.height();++y) for(int x=0;x<image.width();++x) if(image.pixelIndex(x,y)) return true;
			return false;
		};
		QTRY_VERIFY2_WITH_TIMEOUT(printed(),qPrintable(window.displayText()),3000);
		if(!qEnvironmentVariableIsEmpty("HP41_PRINTER_OUTPUT_SCREENSHOT"))
		{
			QTest::qWait(100); printer->grab().save(qEnvironmentVariable("HP41_PRINTER_OUTPUT_SCREENSHOT"));
		}
		QString destination=directory.filePath("export.hptxt");
		message=machine->exportPrograms(destination); QVERIFY2(message.isEmpty(),qPrintable(message));
		QFile exported(destination); QVERIFY2(exported.open(QIODevice::ReadOnly),qPrintable(message)); auto listing=exported.readAll();
		QVERIFY(listing.contains("LBL \"PLOAD\"")); QVERIFY(listing.contains("ENTER"));
		exported.close();
		QString second=directory.filePath("second.hptxt"); QFile secondFile(second); QVERIFY(secondFile.open(QIODevice::WriteOnly));
		secondFile.write(listing.replace("PLOAD","AGAIN")); secondFile.close();
		message=machine->loadProgram(second); QVERIFY2(message.isEmpty(),qPrintable(message));
		execute("AGAIN"); QTRY_VERIFY_WITH_TIMEOUT(window.displayText().startsWith("5"),3000);
		QVERIFY(secondFile.open(QIODevice::WriteOnly|QIODevice::Truncate)); secondFile.write("UNKNOWN\n"); secondFile.close();
		message=machine->loadProgram(second); QVERIFY2(message.contains("Zeile 1:"),qPrintable(message));
		execute("PLOAD"); QTRY_VERIFY_WITH_TIMEOUT(window.displayText().startsWith("5"),3000);
	}
	void clockDisplayAdvancesWithoutKeyPress_data()
	{
		QTest::addColumn<bool>("shortcut");
		QTest::newRow("shift-on") << true;
		QTest::newRow("xeq-clock") << false;
	}
	void clockDisplayAdvancesWithoutKeyPress()
	{
		QFETCH(bool,shortcut);
		TestWindow window; window.show(); QTest::qWait(400);
		auto press = [&window](int key,Qt::KeyboardModifiers modifiers=Qt::NoModifier)
		{
			QTest::keyPress(&window,Qt::Key(key),modifiers); QTest::qWait(80);
			QTest::keyRelease(&window,Qt::Key(key),modifiers); QTest::qWait(200);
		};
		press(Qt::Key_O,Qt::ControlModifier); press(Qt::Key_Backspace);
		window.menu()->actions().first()->trigger();
		if(shortcut)
		{
			press(Qt::Key_Shift); press(Qt::Key_O,Qt::ControlModifier);
		}
		else
		{
			press(Qt::Key_K); press(Qt::Key_A,Qt::ControlModifier);
			for(int key : {Qt::Key_C,Qt::Key_L,Qt::Key_O,Qt::Key_C,Qt::Key_K}) press(key);
			press(Qt::Key_A,Qt::ControlModifier);
		}
		const QRegularExpression clock("^[0-9]{1,2}\\.[0-9]{2}\\.[0-9]{2} [AP]M$");
		QTRY_VERIFY2_WITH_TIMEOUT(clock.match(window.displayText()).hasMatch(),qPrintable(window.displayText()),2500);
		QString initial=window.displayText();
		QTRY_VERIFY2_WITH_TIMEOUT(clock.match(window.displayText()).hasMatch() && window.displayText()!=initial,
			qPrintable(window.displayText()),2500);
		press(Qt::Key_Backspace); press(Qt::Key_7);
		QTRY_VERIFY2_WITH_TIMEOUT(window.displayText().startsWith("7"),qPrintable(window.displayText()),2000);
	}
	void powerOffAndWake_data()
	{
		QTest::addColumn<bool>("mouse"); QTest::addColumn<int>("hold");
		QTest::newRow("keyboard") << false << 80;
		QTest::newRow("mouse") << true << 80;
		QTest::newRow("short-keyboard") << false << 20;
		QTest::newRow("short-mouse") << true << 20;
	}
	void powerOffAndWake()
	{
		QFETCH(bool,mouse); QFETCH(int,hold);
		TestWindow window; window.show(); QTest::qWait(400);
		auto press = [&](int key, Qt::KeyboardModifiers modifiers = Qt::NoModifier)
		{
			bool on=key==Qt::Key_O && modifiers==Qt::ControlModifier;
			if(mouse && on) QTest::mousePress(&window,Qt::LeftButton,Qt::NoModifier,QPoint(60,140));
			else QTest::keyPress(&window,Qt::Key(key),modifiers);
			QTest::qWait(on?hold:80);
			if(mouse && on) QTest::mouseRelease(&window,Qt::LeftButton,Qt::NoModifier,QPoint(60,140));
			else QTest::keyRelease(&window,Qt::Key(key),modifiers);
			QTest::qWait(200);
		};
		press(Qt::Key_O,Qt::ControlModifier); press(Qt::Key_Backspace); press(Qt::Key_7);
		QTRY_VERIFY2_WITH_TIMEOUT(window.displayText().startsWith("7"),qPrintable(window.displayText()),2000);
		for(unsigned cycle=0;cycle<3;++cycle)
		{
			press(Qt::Key_O,Qt::ControlModifier);
			QTRY_VERIFY2_WITH_TIMEOUT(window.displayText().isEmpty(),qPrintable(window.displayText()),2000);
			window.findChild<HP41*>()->loadedProgramLabels();
			QTest::qWait(50); QVERIFY(window.displayText().isEmpty());
			press(Qt::Key_O,Qt::ControlModifier);
			QTRY_VERIFY2_WITH_TIMEOUT(window.displayText().startsWith("7"),qPrintable(window.displayText()),2000);
		}
	}
	void wakeFromSavedPowerOff_data()
	{
		QTest::addColumn<bool>("legacyCarry");
		QTest::newRow("current-state") << false;
		QTest::newRow("legacy-cleared-carry") << true;
	}
	void wakeFromSavedPowerOff()
	{
		QFETCH(bool,legacyCarry);
		auto press = [](TestWindow &window,int key,Qt::KeyboardModifiers modifiers=Qt::NoModifier)
		{
			QTest::keyPress(&window,Qt::Key(key),modifiers); QTest::qWait(80);
			QTest::keyRelease(&window,Qt::Key(key),modifiers); QTest::qWait(200);
		};
		{
			TestWindow window; window.show(); QTest::qWait(400);
			press(window,Qt::Key_O,Qt::ControlModifier); press(window,Qt::Key_Backspace); press(window,Qt::Key_7);
			QTRY_VERIFY_WITH_TIMEOUT(window.displayText().startsWith("7"),2000);
			press(window,Qt::Key_O,Qt::ControlModifier);
			QTRY_VERIFY_WITH_TIMEOUT(window.displayText().isEmpty(),2000);
		}
		if(legacyCarry)
		{
			QFile file(QDir::homePath()+"/.qtnewt_ram"); QVERIFY(file.open(QIODevice::ReadOnly));
			QByteArray data=file.readAll(); file.close();
			QVERIFY(data.contains("cy 1\n")); data.replace("cy 1\n","cy 0\n");
			QVERIFY(file.open(QIODevice::WriteOnly|QIODevice::Truncate)); QCOMPARE(file.write(data),data.size());
		}
		TestWindow restored; restored.show(); QTest::qWait(400);
		press(restored,Qt::Key_O,Qt::ControlModifier);
		QTRY_VERIFY2_WITH_TIMEOUT(restored.displayText().startsWith("7"),qPrintable(restored.displayText()),2000);
	}
	void calculatorArithmetic()
	{
		QFETCH(QList<int>,sequence); QFETCH(double,expected);
		TestWindow window;
		window.show();
		QTest::qWait(400);
		auto press = [&window](Qt::Key key, Qt::KeyboardModifiers modifiers = Qt::NoModifier)
		{
			QTest::keyPress(&window, key, modifiers);
			QTest::qWait(80);
			QTest::keyRelease(&window, key, modifiers);
			QTest::qWait(200);
		};
		press(Qt::Key_O, Qt::ControlModifier);
		press(Qt::Key_Backspace);
		for(int key : sequence) press(Qt::Key(key));
		auto result = [&window]() { bool ok=false; double value=QString(window.displayText()).remove('_').toDouble(&ok); return ok?value:1e100; };
		QTRY_VERIFY2_WITH_TIMEOUT(std::abs(result()-expected)<0.00005,qPrintable(window.displayText()),5000);
	}
};

int main(int argc, char **argv)
{
	QTemporaryDir home;
	if(!home.isValid()) return 1;
	qputenv("HOME", home.path().toUtf8());
	qputenv("XDG_CONFIG_HOME", home.path().toUtf8());
	QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
	QApplication app(argc, argv);
	app.setQuitOnLastWindowClosed(false);
	app.setApplicationName("qtnewt");
	app.setOrganizationName("HP41CXTests");
	GuiTests tests;
	return QTest::qExec(&tests, argc, argv);
}

#include "gui_tests.moc"
