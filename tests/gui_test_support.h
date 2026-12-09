/**
 * @file
 * @brief Regressionstests und Testhilfen: gui test support.
 * @ingroup tests
 */
#pragma once
#include <QApplication>
#include <QTemporaryDir>
#include <QtTest/QtTest>

inline int runGuiTests(QObject &tests, int argc, char **argv)
{
	QTemporaryDir home;
	if(!home.isValid()) return 1;
	qputenv("HOME",home.path().toUtf8());
	qputenv("XDG_CONFIG_HOME",home.path().toUtf8());
	QApplication app(argc,argv);
	app.setApplicationName("qtnewt"); app.setOrganizationName("HP41CXTests");
	return QTest::qExec(&tests,argc,argv);
}
