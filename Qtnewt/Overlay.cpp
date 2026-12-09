/**
 * @file
 * @brief Laden und geometrische Anpassung von Tastenschablonen.
 */
#include "Overlay.h"
#include <QImageReader>
#include <QPainter>
#include <QStandardPaths>
#include <QRegularExpression>
#include <array>

QString calculatorConfigDirectory()
{
	return QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
}

bool overlayAvailable(const QString &name, const QStringList &modules, const QStringList &programs)
{
	auto normalized = [](QString value)
	{
		return value.toUpper().remove(QRegularExpression("[^A-Z0-9]"));
	};
	const QString overlay = normalized(name);
	const QString suffix = normalized(name.section(' ', -1));
	for(const auto &program : programs)
		if(!program.isEmpty() && (overlay == normalized(program) || suffix == normalized(program))) return true;
	for(const auto &module : modules)
		if(!module.isEmpty() && overlay == normalized(module)) return true;
	// Historical module filenames and overlay titles often use different names.
	const std::pair<QString, QStringList> families[] = {
		{"GAMES", {"GAMES", "GAMESPAC"}},
		{"FINANCIAL", {"FINANCE", "FINANCIALDECISIONSPAC"}},
		{"CIRCUITANALYSIS", {"CIRCUIT", "CIRCUITANALYSISPAC"}},
		{"CLINICALLAB", {"CLINICAL", "CLINICALLABNUCLEARMEDICINEPAC"}},
		{"DAVIDASSEMBLER", {"DAVID", "DAVIDASSEMBLER"}},
		{"HOMEMGT", {"HOMEMGT", "HOMEMANAGEMENTPAC"}},
		{"MATH", {"MATH", "MATHPAC"}},
		{"ADVANTAGE", {"ADVANTAGE", "ADVANTAGEPAC"}},
		{"NAVCOM", {"NAVCOM2", "NAVCOM2PAC"}},
		{"SGSREDWOOD", {"SGSGAS", "SGSREDWOODGASCALCULATOR"}},
		{"STRESSANALYSIS", {"STRESS", "STRESSANALYSISPAC"}},
		{"STRUCTURAL", {"STRUCTURAL", "STRUCTURALANALYSISPAC"}},
		{"SURVEY", {"SURVEY", "SURVEYINGPAC"}},
		{"STOPWATCH", {"TIME"}}, {"STOPPUHR", {"TIME"}}, {"ALARMCATALOG", {"TIME"}}
	};
	for(const auto &[prefix, aliases] : families)
		if(overlay.startsWith(prefix))
			for(const auto &module : modules)
				if(aliases.contains(normalized(module))) return true;
	for(const QString &prefix : {QString("41Z"), QString("CCD"), QString("HEPAX"),
		QString("SANDMATH"), QString("SECURITIES"), QString("ZENROM"), QString("FORTH")})
		if(overlay.startsWith(prefix))
			for(const auto &module : modules)
				if(normalized(module).startsWith(prefix)) return true;
	return false;
}

QPixmap loadOverlay(const QString &file)
{
	QImageReader reader(file, "png");
	const QSize size = reader.size();
	if(size != QSize(437, 800) && size != QSize(320, 460) && size != QSize(640, 920))
		return {};
	QImage image = reader.read();
	if(image.isNull()) return {};
	if(size == QSize(437, 800)) return QPixmap::fromImage(image);
	image = image.scaled(320, 460, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
		.convertToFormat(QImage::Format_ARGB32_Premultiplied);
	// Map the transparent key openings and the intervening legends separately.
	QPixmap result(437, 800);
	result.fill(Qt::transparent);
	QPainter painter(&result);
	painter.setRenderHint(QPainter::SmoothPixmapTransform);
	const std::array<int, 18> sy = {32,51,86,101,136,151,186,201,236,251,286,301,335,350,385,399,433,443};
	const std::array<int, 18> dy = {190,225,267,295,337,364,406,435,477,500,542,568,610,638,680,708,750,776};
	const std::array<int, 12> sx = {26,40,80,90,130,140,180,190,230,239,279,293};
	const std::array<int, 12> dx = {26,55,104,125,174,195,244,265,314,335,384,414};
	const std::array<int, 10> sx4 = {26,40,80,103,146,169,212,234,277,293};
	const std::array<int, 10> dx4 = {26,55,104,142,196,235,289,328,382,414};
	for(size_t row = 0; row + 1 < sy.size(); ++row)
	{
		auto drawRow = [&](const auto &source, const auto &target)
		{
			for(size_t col = 0; col + 1 < source.size(); ++col)
				painter.drawImage(QRect(target[col], dy[row], target[col+1]-target[col], dy[row+1]-dy[row]),
					image, QRect(source[col], sy[row], source[col+1]-source[col], sy[row+1]-sy[row]));
		};
		if(sy[row] < 236) drawRow(sx, dx);
		else drawRow(sx4, dx4);
	}
	return result;
}
