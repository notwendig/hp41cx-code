/**
 * @file
 * @brief Übersetzung zwischen UTF-8-HPTXT und RAW-Programmen.
 * @ingroup gui
 */
#include "ProgramText.h"
#include "ProgramTextTables.h"
#include <QMap>
#include <QRegularExpression>
#include <QStringList>
#include <stdexcept>

namespace
{
using namespace ProgramTextTables;
[[noreturn]] void error(const QString &text)
{
	throw std::runtime_error(text.toStdString());
}
const QString suffixes = "ABCDEFGHIJTZYXLMNOPQRabcde";

/**
 * @brief Entfernt Kommentarenden außerhalb von Alpha-Zeichenketten.
 * Maskierte Anführungszeichen innerhalb eines Strings ändern den Quoting-Zustand nicht.
 */
QString uncomment(const QString &line)
{
	bool quoted = false, escaped = false;
	for(qsizetype i = 0; i < line.size(); ++i)
	{
		QChar c = line[i];
		if(escaped)
		{
			escaped = false;
			continue;
		}
		if(quoted && c == '\\')
		{
			escaped = true;
			continue;
		}
		if(c == '"')
			quoted = !quoted;
		if(!quoted && (c == ';' || (c == '#' && (i == 0 || line[i - 1].isSpace())) ||
					   (c == '/' && i + 1 < line.size() && line[i + 1] == '/')))
			return line.left(i);
	}
	return line;
}

/**
 * @brief Trennt ausgerichtete Kommentarspalten anhand des ersten gültigen Befehls.
 * @param line Quellzeile ohne explizites Kommentarende.
 * @param[in,out] commentColumn Gemerkte Kommentarspalte oder -1, solange unbekannt.
 * @return Codeanteil oder leer bei einer reinen Fortsetzungszeile im Kommentarbereich.
 */
QString alignedCode(const QString &line, qsizetype &commentColumn)
{
	qsizetype indent = 0;
	while(indent < line.size() && line[indent].isSpace())
		++indent;
	if(commentColumn >= 0 && indent >= commentColumn)
		return {};
	bool quoted = false, escaped = false;
	for(qsizetype i = indent; i < line.size(); ++i)
	{
		QChar c = line[i];
		if(escaped)
		{
			escaped = false;
			continue;
		}
		if(quoted && c == '\\')
		{
			escaped = true;
			continue;
		}
		if(c == '"')
			quoted = !quoted;
		if(quoted || !c.isSpace())
			continue;
		qsizetype start = i;
		while(i < line.size() && line[i].isSpace())
			++i;
		if(i == line.size())
			break;
		if(i - start < 2)
		{
			--i;
			continue;
		}
		QString prefix = line.left(start).trimmed();
		QString instruction = prefix;
		instruction.remove(QRegularExpression("^[0-9]{1,4}\\s+"));
		auto words = instruction.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
		QString command = words.value(0).toUpper();
		bool parameter = QStringList{"LBL", "GTO", "XEQ", "XROM", "W", "TEXT", "APPEND", "X<>"}.contains(command);
		for(const auto *name : ProgramTextTables::postfix)
			parameter |= command == QString::fromUtf8(name);
		for(const auto &alias : ProgramTextTables::aliases)
			if(alias.code >= 0x90)
				parameter |= command == QString::fromUtf8(alias.name);
		if(parameter &&
		   (words.size() == 1 || (words.size() == 2 && words[1].compare("IND", Qt::CaseInsensitive) == 0) ||
			(command == "XROM" && prefix.endsWith(','))))
		{
			--i;
			continue;
		}
		bool digits = QRegularExpression("^[0-9]{1,4}$").match(prefix).hasMatch();
		if(digits && (commentColumn < 0 || i < commentColumn) &&
		   ((prefix.size() > 1 && prefix.startsWith('0')) || i - start <= 2))
		{
			--i;
			continue;
		}
		commentColumn = commentColumn < 0 ? i : std::min(commentColumn, i);
		return line.left(start);
	}
	return line;
}

QByteArray unquote(QString text)
{
	text = text.trimmed();
	if(text.size() < 2 || text.front() != '"' || text.back() != '"')
		error("Text muss in Anfuehrungszeichen stehen");
	QByteArray bytes;
	for(qsizetype i = 1; i < text.size() - 1; ++i)
	{
		QChar c = text[i];
		if(c == '"')
			error("Anfuehrungszeichen im Text mit \\\" maskieren");
		if(c == '\\')
		{
			if(++i >= text.size() - 1)
				error("Unvollstaendige Escape-Sequenz");
			c = text[i];
			if(c == 'x' || c == 'X')
			{
				if(i + 2 >= text.size() - 1)
					error("Escape-Sequenz erwartet zwei Hex-Ziffern");
				bool ok;
				unsigned value = text.mid(i + 1, 2).toUInt(&ok, 16);
				if(!ok)
					error("Ungueltige Hex-Ziffer in Text");
				bytes.append(char(value));
				i += 2;
				continue;
			}
			if(c != '"' && c != '\\')
				error("Erlaubte Escape-Sequenzen: \\\", \\\\ und \\xHH");
		}
		if(c.unicode() > 255)
			error("Zeichen nicht im HP-41-Zeichensatz; Sonderzeichen als \\xHH angeben");
		bytes.append(char(c.unicode()));
	}
	return bytes;
}

QString quote(const QByteArray &bytes)
{
	QString result = "\"";
	for(unsigned char byte : bytes)
	{
		if(byte == '"' || byte == '\\')
			result += '\\';
		if(byte >= 32 && byte <= 126)
			result += QChar(byte);
		else
			result += "\\x" + QString("%1").arg(byte, 2, 16, QChar('0')).toUpper();
	}
	return result + '"';
}

unsigned suffix(QString value)
{
	value = value.trimmed();
	bool ok = false;
	unsigned number = value.toUInt(&ok);
	if(ok && number <= 101)
		return number;
	if(value.size() == 1)
	{
		qsizetype index = suffixes.indexOf(value);
		if(index >= 0)
			return 102 + unsigned(index);
	}
	error("Ungueltiger Register- oder Labelparameter: " + value);
}

QString suffixText(unsigned value)
{
	QString prefix = (value & 128) ? "IND " : "";
	value &= 127;
	return prefix + (value < 102 ? QString("%1").arg(value, 2, 10, QChar('0')) : QString(suffixes[value - 102]));
}

QMap<QString, unsigned> opcodes()
{
	QMap<QString, unsigned> result;
	for(unsigned i = 0; i < 80; ++i)
		result[QString::fromUtf8(single[i])] = 0x40 + i;
	for(unsigned i = 0; i < 22; ++i)
		result[postfix[i]] = i < 16 ? 0x90 + i : 0xA8 + i - 16;
	for(const auto &alias : aliases)
		result[QString::fromUtf8(alias.name)] = alias.code;
	result["ENTER"] = 0x83;
	result["RUP"] = 0x74;
	result["X<>"] = 0xCE;
	result["R/S"] = 0x84;
	return result;
}
} // namespace

QByteArray compileProgramText(const QString &text)
{
	if(text.size() > 1024 * 1024)
		error("Textdatei ist groesser als 1 MiB");
	static const auto commands = opcodes();
	static const QRegularExpression lineNumber("^\\d{1,4}\\s+(?:[▶▸]\\s*)?");
	static const QRegularExpression number("^[+-]?(?:[0-9]+(?:[.,][0-9]*)?|[.,][0-9]+)(?:[Ee][+-]?[0-9]+)?$");
	QByteArray output;
	qsizetype commentColumn = -1;
	bool previousNumber = false, lastEnd = false;
	unsigned lineNumberValue = 0;
	for(QString line : text.split('\n'))
	{
		++lineNumberValue;
		try
		{
			line = uncomment(line);
			if(line.startsWith(QChar(0xFEFF)))
				line.remove(0, 1);
			if(line.trimmed().compare("REM", Qt::CaseInsensitive) == 0 ||
			   line.trimmed().startsWith("REM ", Qt::CaseInsensitive))
				continue;
			line = alignedCode(line, commentColumn).trimmed();
			if(line.isEmpty() || line.startsWith('#'))
				continue;
			line.remove(lineNumber);
			line = line.trimmed();
			if(line.isEmpty() || line.compare("REM", Qt::CaseInsensitive) == 0 ||
			   line.startsWith("REM ", Qt::CaseInsensitive))
				continue;
			const QRegularExpression legacyLabel("^(LBL|GTO|XEQ)\\s*'([^'\\s]+)'?$",
												 QRegularExpression::CaseInsensitiveOption);
			auto legacy = legacyLabel.match(line);
			if(legacy.hasMatch())
				line = legacy.captured(1).toUpper() + " \"" + legacy.captured(2).toUpper() + "\"";
			if(number.match(line).hasMatch())
			{
				if(previousNumber)
					output.append(char(0));
				for(QChar c : line.toUpper())
				{
					if(c == '+')
						continue;
					output.append(char(c == '-'					? 0x1C
									   : c == 'E'				? 0x1B
									   : (c == '.' || c == ',') ? 0x1A
																: 0x10 + c.digitValue()));
				}
				previousNumber = true;
				lastEnd = false;
				continue;
			}
			previousNumber = false;
			qsizetype space = line.indexOf(QRegularExpression("\\s"));
			QString command = (space < 0 ? line : line.left(space)).toUpper();
			command.replace(QChar(0x2191), '^');
			command.replace(QChar(0x2260), "#");
			command.replace(QChar(0x2264), "<=");
			command.replace(QChar(0x00D7), "*");
			command.replace(QChar(0x00F7), "/");
			if(command == QString::fromUtf8("R↓"))
				command = "RDN";
			if(command == QString::fromUtf8("√X"))
				command = "SQRT";
			QString argument = space < 0 ? QString() : line.mid(space).trimmed();
			lastEnd = false;
			if(command == "END" || command == ".END.")
			{
				if(!argument.isEmpty())
					error("END erwartet keinen Parameter");
				output.append(QByteArray::fromHex("c0000d"));
				lastEnd = true;
				continue;
			}
			if(command == "RAW")
			{
				argument.remove(QRegularExpression("\\s"));
				if(argument.isEmpty() || argument.size() % 2 || argument.contains(QRegularExpression("[^0-9A-Fa-f]")))
					error("RAW erwartet Hex-Bytes");
				output.append(QByteArray::fromHex(argument.toLatin1()));
				continue;
			}
			if(line.startsWith('"') || line.startsWith(">\"") || command == "APPEND" || command == "TEXT")
			{
				bool append = line.startsWith(">\"") || command == "APPEND";
				QByteArray value = unquote(line.startsWith('"')		? line
										   : line.startsWith(">\"") ? line.mid(1)
																	: argument);
				if(append)
					value.prepend(char(0x7F));
				if(value.size() > 15)
					error("Alpha-Text ist laenger als 15 Zeichen");
				output.append(char(0xF0 + value.size()));
				output.append(value);
				continue;
			}
			if((command == "LBL" || command == "GTO" || command == "XEQ" || command == "W") && argument.startsWith('"'))
			{
				QByteArray value = unquote(argument);
				if(value.isEmpty() || value.size() > (command == "LBL" ? 14 : 15))
					error("Alpha-Label ist leer oder zu lang");
				if(command == "LBL")
				{
					output.append(QByteArray::fromHex("c000"));
					output.append(char(0xF1 + value.size()));
					output.append(char(0));
				}
				else
				{
					output.append(char(command == "GTO" ? 0x1D : command == "XEQ" ? 0x1E : 0x1F));
					output.append(char(0xF0 + value.size()));
				}
				output.append(value);
				continue;
			}
			bool foundXrom = false;
			if(argument.isEmpty())
				for(const auto &xrom : xroms)
					if(command == QString::fromUtf8(xrom.name).toUpper())
					{
						output.append(char(0xA0 + (xrom.module >> 2)));
						output.append(char(((xrom.module & 3) << 6) | xrom.function));
						foundXrom = true;
						break;
					}
			if(foundXrom)
				continue;
			if(command == "XROM")
			{
				const auto fields = argument.split(',');
				bool first = false, second = false;
				unsigned module = fields.value(0).trimmed().toUInt(&first),
						 function = fields.value(1).trimmed().toUInt(&second);
				if(fields.size() != 2 || !first || !second || module > 31 || function > 63)
					error("XROM erwartet Modul 0..31, Funktion 0..63");
				output.append(char(0xA0 + (module >> 2)));
				output.append(char(((module & 3) << 6) | function));
				continue;
			}
			bool indirect = argument.startsWith("IND ", Qt::CaseInsensitive);
			if(indirect)
				argument = argument.mid(4).trimmed();
			if(command == "LBL" || command == "GTO" || command == "XEQ")
			{
				unsigned value = suffix(argument);
				if(command == "LBL")
				{
					if(indirect)
						error("LBL unterstuetzt keine indirekten Labels");
					if(value < 15)
						output.append(char(1 + value));
					else
					{
						output.append(char(0xCF));
						output.append(char(value));
					}
				}
				else if(indirect)
				{
					output.append(char(0xAE));
					output.append(char(value | (command == "XEQ" ? 128 : 0)));
				}
				else if(command == "GTO" && value < 15)
				{
					output.append(char(0xB1 + value));
					output.append(char(0));
				}
				else
				{
					output.append(char(command == "GTO" ? 0xD0 : 0xE0));
					output.append(char(0));
					output.append(char(value));
				}
				continue;
			}
			if(!commands.contains(command))
				error("Unbekannter Befehl: " + command);
			unsigned code = commands[command];
			if(code < 0x90)
			{
				if(!argument.isEmpty())
					error("Befehl erwartet keinen Parameter");
				output.append(char(code));
			}
			else
			{
				unsigned value = suffix(argument) | (indirect ? 128 : 0);
				if((code == 0x90 || code == 0x91) && value < 16)
					output.append(char((code == 0x90 ? 0x20 : 0x30) + value));
				else
				{
					output.append(char(code));
					output.append(char(value));
				}
			}
		}
		catch(const std::runtime_error &cause)
		{
			error(QString("Zeile %1: %2").arg(lineNumberValue).arg(QString::fromUtf8(cause.what())));
		}
		if(output.size() > 4096)
			error("Programm ist groesser als der HP-41-Programmspeicher");
	}
	if(output.isEmpty())
		error("Textdatei enthaelt kein Programm");
	if(!lastEnd)
		output.append(QByteArray::fromHex("c0000d"));
	if(output.size() > 4096)
		error("Programm ist groesser als der HP-41-Programmspeicher");
	return output;
}

QString decompileProgramText(const QByteArray &bytes)
{
	QStringList lines;
	auto byte = [&](qsizetype index) -> unsigned
	{
		if(index < 0 || index >= bytes.size())
			error("Abgeschnittener RAW-Befehl beim Textexport");
		return uint8_t(bytes[index]);
	};
	for(qsizetype i = 0; i < bytes.size();)
	{
		unsigned code = byte(i);
		qsizetype length = 1;
		QString line;
		if(code == 0)
		{
			++i;
			continue;
		}
		if(code < 0x10)
			line = "LBL " + suffixText(code - 1);
		else if(code <= 0x1C)
		{
			while(i + length <= bytes.size() && byte(i + length - 1) >= 0x10 && byte(i + length - 1) <= 0x1C)
			{
				line += QStringLiteral("0123456789.E-")[byte(i + length - 1) - 0x10];
				++length;
			}
			--length;
		}
		else if(code <= 0x1F)
		{
			length = 2 + (byte(i + 1) & 15);
			line = QString(code == 0x1D ? "GTO " : code == 0x1E ? "XEQ " : "W ") + quote(bytes.mid(i + 2, length - 2));
		}
		else if(code <= 0x3F)
			line = QString(code < 0x30 ? "RCL " : "STO ") + suffixText(code & 15);
		else if(code <= 0x8F)
			line = QString::fromUtf8(single[code - 0x40]);
		else if((code >= 0x90 && code <= 0x9F) || (code >= 0xA8 && code <= 0xAD))
		{
			length = 2;
			line = QString::fromUtf8(postfix[code <= 0x9F ? code - 0x90 : 16 + code - 0xA8]) + " " +
				   suffixText(byte(i + 1));
		}
		else if(code >= 0xA0 && code <= 0xA7)
		{
			length = 2;
			unsigned module = ((code & 7) << 2) | (byte(i + 1) >> 6), function = byte(i + 1) & 63;
			line = QString("XROM %1,%2").arg(module, 2, 10, QChar('0')).arg(function, 2, 10, QChar('0'));
			for(const auto &xrom : xroms)
				if(xrom.module == module && xrom.function == function)
				{
					line = QString::fromUtf8(xrom.name);
					break;
				}
		}
		else if(code == 0xAE)
		{
			length = 2;
			line = QString(byte(i + 1) & 128 ? "XEQ IND " : "GTO IND ") + suffixText(byte(i + 1) & 127);
		}
		else if(code >= 0xB1 && code <= 0xBF)
		{
			length = 2;
			line = "GTO " + suffixText((code & 15) - 1);
		}
		else if(code >= 0xC0 && code <= 0xCD)
		{
			unsigned text = byte(i + 2);
			length = text >= 0xF0 ? 3 + (text & 15) : 3;
			line = text >= 0xF1 ? "LBL " + quote(bytes.mid(i + 4, (text & 15) - 1)) : "END";
		}
		else if(code == 0xCE || code == 0xCF)
		{
			length = 2;
			line = QString(code == 0xCE ? "X<> " : "LBL ") + suffixText(byte(i + 1));
		}
		else if(code >= 0xD0 && code <= 0xEF)
		{
			length = 3;
			line = QString(code < 0xE0 ? "GTO " : "XEQ ") + suffixText(byte(i + 2) & 127);
		}
		else if(code >= 0xF0)
		{
			length = 1 + (code & 15);
			QByteArray text = bytes.mid(i + 1, length - 1);
			if(!text.isEmpty() && uint8_t(text[0]) == 127)
				line = "APPEND " + quote(text.mid(1));
			else
				line = quote(text);
		}
		else
		{
			length = 2;
			line = "RAW " + QString::fromLatin1(bytes.mid(i, length).toHex(' ').toUpper());
		}
		if(length > bytes.size() - i)
			error("Abgeschnittener RAW-Befehl beim Textexport");
		lines.append(QString("%1 %2").arg(lines.size() + 1, 3, 10, QChar('0')).arg(line));
		i += length;
	}
	return lines.join('\n') + '\n';
}
