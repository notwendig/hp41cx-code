/**
 * @file
 * @brief Regressionstests und Testhilfen: app lifecycle tests.
 * @ingroup tests
 */
// Hooks linked alongside the unmodified application entry point.
#include <QTimer>
#include <QTemporaryDir>
#include <QFile>
#include <QCoreApplication>
#include <cstdio>
#include <cstdlib>

namespace {
struct IsolatedHome
{
	QTemporaryDir home;
	IsolatedHome()
	{
		if(!home.isValid()) std::abort();
		qputenv("HOME",home.path().toUtf8()); qputenv("XDG_CONFIG_HOME",home.path().toUtf8());
		QCoreApplication::setApplicationName("qtnewt");
	}
	~IsolatedHome()
	{
		QFile saved(home.filePath(".qtnewt_ram"));
		if(!saved.open(QIODevice::ReadOnly) || !saved.readAll().contains("NUT-CORE"))
		{
			std::fputs("Regulaeres Beenden hat keinen Rechnerzustand gespeichert\n",stderr);
			std::abort();
		}
	}
} isolatedHome;
}

static void scheduleShutdown()
{
	QTimer::singleShot(500,QCoreApplication::instance(),&QCoreApplication::quit);
}
Q_COREAPP_STARTUP_FUNCTION(scheduleShutdown)
