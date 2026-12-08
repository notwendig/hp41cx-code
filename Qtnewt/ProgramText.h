#pragma once
#include <QByteArray>
#include <QString>

QByteArray compileProgramText(const QString &text);
QString decompileProgramText(const QByteArray &bytes);
