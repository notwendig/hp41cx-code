/**
 * @file
 * @brief Qt-Programmeinstieg und D-Bus-Aktivierung der vorhandenen Instanz.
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
#include "main.h"
#include <QApplication>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusReply>
#include <QDBusError>
#include <memory>
#include <exception>

#include <iostream>
#include <ctype.h>
#include <csignal>

#define SERVICE_NAME            "NadiSoft.QtDBus.QtNewT"

const QString copyright(COPYRIGHT);
const QString strversion(STRVERSION);

using namespace std;

static qtio *w = 0;

QString dbushp41cx::ontop(const QString &arg)
{

	if(w && arg == QApplication::instance()->applicationName())
	{
		QMetaObject::invokeMethod(w, "slot_ontop");
	}

	return QApplication::instance()->applicationName();
}

int main(int argc, char **argv)
{
	cout << endl;
	QApplication::setOrganizationName("NadiSoft");
	QApplication::setOrganizationDomain("NadiSoft.de");

	QApplication a(argc, argv);

	a.setApplicationVersion(strversion);

	if (!QDBusConnection::sessionBus().isConnected())
	{
		cerr << "Cannot connect to the D-Bus session bus." << endl
			 << "To start it, run:" << endl
			 << "\teval `dbus-launch --auto-syntax`" << endl;
		return 1;
	}

	QDBusInterface iface(SERVICE_NAME, "/", "", QDBusConnection::sessionBus());
	if (iface.isValid())
	{
		QDBusReply<QString> reply = iface.call("ontop", a.applicationName());

		if (!reply.isValid())
		{
			cerr << "Call failed: " << qPrintable(reply.error().message()) << endl;
			return 1;
		}
		cout << qPrintable(reply.value()) << endl;
		return 0;
	}

	cout << "Proc:        " << a.applicationName().toLocal8Bit().data() << endl
		 << "Version:     " << a.applicationVersion().toLocal8Bit().data()  << endl
		 << "Copyright:   " << copyright.toLocal8Bit().data() << endl
		 << "OrgDomain:   " << a.organizationDomain().toLocal8Bit().data() << endl
		 << "Organisation:" << a.organizationName().toLocal8Bit().data() << endl;

	std::unique_ptr<qtio> window;
	try { window.reset(new qtio); }
	catch(const std::exception& error)
	{
		cerr << "Start fehlgeschlagen: " << error.what() << endl;
		return 1;
	}
	w = window.get();

	if (!QDBusConnection::sessionBus().registerService(SERVICE_NAME))
	{
		cerr << qPrintable(QDBusConnection::sessionBus().lastError().message()) << endl;
		return 1;
	}

	dbushp41cx dbus;
	QDBusConnection::sessionBus().registerObject("/", &dbus, QDBusConnection::ExportAllSlots);

	w->show();
	cout << endl;
	return a.exec();
}

