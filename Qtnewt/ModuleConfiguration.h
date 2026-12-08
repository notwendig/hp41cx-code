#pragma once
#include "RomModule.h"
#include <QSettings>
#include <QString>
#include <array>

namespace NEWT {
using ModuleFiles = std::array<QString,4>;
struct ModuleSummary
{
	QString file, title, format, pages, details;
};
struct PreparedModules
{
	ModuleFiles files;
	std::array<ModuleSummary,4> summaries;
	std::vector<PlacedModulePage> pages;
};
ModuleFiles readModuleConfiguration(QSettings &settings);
PreparedModules prepareModules(const ModuleFiles &files);
void saveModuleConfiguration(QSettings &settings,const ModuleFiles &files);
}
