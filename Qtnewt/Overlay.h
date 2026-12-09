/**
 * @file
 * @brief Schablonen aus dem Benutzer-Konfigurationsverzeichnis.
 */
#pragma once
#include <QPixmap>
#include <QString>
#include <QStringList>

/** @brief Liefert das anwendungsspezifische XDG-Konfigurationsverzeichnis. */
QString calculatorConfigDirectory();
/**
 * @brief Lädt native 437x800-PNGs oder passt i41CX-Genuine-PNGs (320x460) an.
 * @return Leere Pixmap bei ungültigem Format, Größe oder Lesefehler.
 */
QPixmap loadOverlay(const QString &file);
/** @brief Ordnet eine Schablone tatsächlich geladenen Modulen oder globalen RAM-Labels zu. */
bool overlayAvailable(const QString &name, const QStringList &modules, const QStringList &programs);
