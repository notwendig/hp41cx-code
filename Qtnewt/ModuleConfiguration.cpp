/**
 * @file
 * @brief Persistente Modulzuordnung und Ladevorbereitung.
 * @ingroup gui
 */
#include "ModuleConfiguration.h"
#include <QFile>
#include <QFileInfo>
#include <QStringList>
#include <set>
#include <stdexcept>

namespace NEWT {
ModuleFiles readModuleConfiguration(QSettings &settings)
{
	ModuleFiles result;
	settings.beginGroup("Modules");
	for(unsigned port=0;port<4;++port) result[port]=settings.value(QString("port%1").arg(port+1)).toString();
	settings.endGroup(); return result;
}

PreparedModules prepareModules(const ModuleFiles &files)
{
	PreparedModules result;
	for(unsigned slot=0;slot<4;++slot)
	{
		if(files[slot].trimmed().isEmpty()) continue;
		try
		{
			QFileInfo info(files[slot]); QFile input(info.absoluteFilePath());
			if(!info.isFile() || !input.open(QIODevice::ReadOnly))
				throw std::runtime_error("Moduldatei kann nicht gelesen werden");
			if(input.size()>4*1024*1024) throw std::runtime_error("Moduldatei ist groesser als 4 MiB");
			QByteArray data=input.read(4*1024*1024+1);
			if(input.error()!=QFile::NoError) throw std::runtime_error("Fehler beim Lesen der Moduldatei");
			RomModule module=RomModule::parse(std::vector<uint8_t>(data.begin(),data.end()),info.suffix().toStdString());
			unsigned endPort=4;
			for(unsigned next=slot+1;next<4;++next)
				if(!files[next].trimmed().isEmpty()) { endPort=next; break; }
			auto pages=placeModule(module,slot+1,endPort);
			std::set<unsigned> occupied; QStringList locations;
			for(const auto &page : pages)
			{
				occupied.insert(page.page);
				locations << QString("%1/%2").arg(page.page,1,16).arg(page.bank+1).toUpper();
			}
			auto &summary=result.summaries[slot];
			summary.file=info.absoluteFilePath(); result.files[slot]=summary.file;
			summary.title=module.title.empty()?info.completeBaseName():QString::fromUtf8(module.title.c_str());
			summary.format=QString::fromStdString(module.format);
			unsigned firstPort=(*occupied.begin()-8)/2+1,lastPort=(*occupied.rbegin()-8)/2+1;
			summary.pages=QString("%1 ROM-Seiten; Steckplatz %2%3")
				.arg(pages.size()).arg(firstPort).arg(firstPort==lastPort?QString():QString("–%1").arg(lastPort));
			summary.details=QString("%1\n%2\nSeite/Bank: %3\nVersion: %4\nAutor: %5\n%6\n%7")
				.arg(summary.title,summary.file,locations.join(", "),QString::fromUtf8(module.version.c_str()),
					QString::fromUtf8(module.author.c_str()),QString::fromUtf8(module.copyright.c_str()),
					QString::fromUtf8(module.license.c_str()));
			result.pages.insert(result.pages.end(),std::make_move_iterator(pages.begin()),std::make_move_iterator(pages.end()));
		}
		catch(const std::runtime_error &error)
		{
			throw std::runtime_error((QString("Steckplatz %1 (%2): %3").arg(slot+1).arg(files[slot],QString::fromUtf8(error.what()))).toStdString());
		}
	}
	return result;
}

void saveModuleConfiguration(QSettings &settings,const ModuleFiles &files)
{
	auto prepared=prepareModules(files);
	settings.beginGroup("Modules");
	for(unsigned slot=0;slot<4;++slot)
		settings.setValue(QString("port%1").arg(slot+1),prepared.files[slot]);
	settings.endGroup(); settings.sync();
	if(settings.status()!=QSettings::NoError) throw std::runtime_error("Modulkonfiguration konnte nicht gespeichert werden");
}
}
