#ifndef MAIN_H
#define MAIN_H
#include <QObject>

class dbushp41cx: public QObject
{
	Q_OBJECT
public slots:
	Q_SCRIPTABLE QString ontop(const QString &arg);
};


#endif // MAIN_H
