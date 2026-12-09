/**
 * @file
 * @brief Persistente Modulzuordnung und Ladevorbereitung.
 * @ingroup gui
 */
#pragma once
#include "RomModule.h"
#include <QSettings>
#include <QString>
#include <array>

namespace NEWT {
/**
 * @brief Vier Modulpfade in Steckplatzreihenfolge; ein leerer Pfad bedeutet unbelegt.
 * @ingroup modules
 */
using ModuleFiles = std::array<QString,4>;
/**
 * @brief Für den Modulverwaltungsdialog aufbereitete Beschreibungsdaten.
 * @ingroup modules
 */
struct ModuleSummary
{
	QString file, title, format, pages, details;
};
/**
 * @brief Vollständig geprüfte Konfiguration vor dem Laden in den Prozessorkern.
 * @ingroup modules
 */
struct PreparedModules
{
	ModuleFiles files;
	std::array<ModuleSummary,4> summaries;
	std::vector<PlacedModulePage> pages;
};
/**
 * @brief Liest Modules/port1 bis Modules/port4 aus den Einstellungen.
 * @ingroup modules
 * @param settings Einstellungsobjekt; die begonnene Gruppe wird wieder verlassen.
 * @return Ungeprüfte Dateipfade; fehlende Werte bleiben leer.
 */
ModuleFiles readModuleConfiguration(QSettings &settings);
/**
 * @brief Prüft Dateien und Steckplätze, ohne Einstellungen oder CPU-ROM zu verändern.
 * @ingroup modules
 * @param files Vier gewünschte Moduldateien in Steckplatzreihenfolge.
 * @return Absolute Pfade, Dialogbeschreibungen und platzierte ROM-Seiten.
 * @throws std::runtime_error Mit Steckplatz- und Dateikontext bei Dateifehlern,
 * Formatfehlern oder Platzmangel. Ein Modul darf nur bis zum nächsten belegten
 * Steckplatz wachsen.
 */
PreparedModules prepareModules(const ModuleFiles &files);
/**
 * @brief Prüft eine Konfiguration und speichert sie für den nächsten Programmstart.
 * @ingroup modules
 * @param settings Ziel der synchronisierten QSettings-Einträge.
 * @param files Neue Zuordnung der vier Steckplätze.
 * @throws std::runtime_error Bei ungültiger Konfiguration oder Schreibfehlern.
 * @note Ein laufender Rechner erhält dadurch keinen ROM-Hotplug.
 */
void saveModuleConfiguration(QSettings &settings,const ModuleFiles &files);
}
