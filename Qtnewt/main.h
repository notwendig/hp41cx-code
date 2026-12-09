/**
 * @file
 * @brief Qt-Programmeinstieg und D-Bus-Aktivierung der vorhandenen Instanz.
 * @ingroup gui
 */
#ifndef MAIN_H
#define MAIN_H
#include <QObject>

/**
 * @brief D-Bus-Adapter zum Aktivieren einer bereits laufenden Rechnerinstanz.
 * @ingroup gui
 */
class dbushp41cx: public QObject
{
	Q_OBJECT
public slots:
	/**
	 * @brief Aktiviert das Hauptfenster, wenn arg dem Anwendungsnamen entspricht.
	 * @param arg Vom zweiten Prozess übergebener Anwendungsname.
	 * @return Anwendungsname der laufenden Instanz.
	 */
	Q_SCRIPTABLE QString ontop(const QString &arg);
};


#endif // MAIN_H
