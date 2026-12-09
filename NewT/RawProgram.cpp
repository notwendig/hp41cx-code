/**
 * @file
 * @brief Atomarer RAW-Programmaustausch mit dem Hauptspeicher.
 * @ingroup core
 */
// HP-41 RAW layout and global-link handling follow the V41 documentation/code.
// Copyright (c) 1989-2002 Warren Furlow; decoder Copyright (c) 2000 Leo Duran.
// This implementation is distributed under GPL-2.0-only, as is this project.
#include "RawProgram.h"
#include <stdexcept>

namespace NEWT
{
namespace
{
[[noreturn]] void invalid(const char *text)
{
	throw std::runtime_error(text);
}
/**
 * @brief Dekodierte Byteposition und Länge mit Klassifizierung für die Neuverkettung.
 * Globale Labels, END und Sprünge benötigen beim Import besondere Behandlung.
 */
struct Instruction
{
	size_t offset, length;
	enum Kind
	{
		Other,
		Global,
		End,
		ShortJump,
		LongJump
	} kind;
};

/**
 * @brief Prüft Befehlsgrenzen und END-Abschluss vor jeder Speicheränderung.
 * @param bytes RAW-Strom mit höchstens 4096 Bytes.
 * @return Instruktionsgrenzen bis zum letzten END, ohne nachfolgende Nullfüllung.
 * @throws std::runtime_error Bei leeren, abgeschnittenen oder ungültigen Programmen.
 */
std::vector<Instruction> decode(const std::vector<uint8_t> &bytes)
{
	if(bytes.empty() || bytes.size() > 4096)
		invalid("RAW-Datei ist leer oder groesser als der HP-41-Programmspeicher");
	std::vector<Instruction> result;
	size_t offset = 0, lastEnd = 0;
	while(offset < bytes.size())
	{
		unsigned code = bytes[offset];
		size_t length = 1;
		auto kind = Instruction::Other;
		if((code >= 0x90 && code <= 0xB0) || code == 0xCE || code == 0xCF)
			length = 2;
		else if(code >= 0xB1 && code <= 0xBF)
		{
			length = 2;
			kind = Instruction::ShortJump;
		}
		else if(code >= 0xD0 && code <= 0xEF)
		{
			length = 3;
			kind = Instruction::LongJump;
		}
		else if(code >= 0xF0)
			length = 1 + (code & 15);
		else if(code >= 0x1D && code <= 0x1F)
		{
			if(offset + 1 >= bytes.size() || bytes[offset + 1] <= 0xF0)
				invalid("Ungueltiger Alpha-Sprung in RAW-Datei");
			length = 2 + (bytes[offset + 1] & 15);
		}
		else if(code >= 0xC0 && code <= 0xCD)
		{
			if(offset + 2 >= bytes.size())
				invalid("Unvollstaendiges LBL/END in RAW-Datei");
			unsigned text = bytes[offset + 2];
			if(text >= 0xF1)
			{
				length = 3 + (text & 15);
				kind = Instruction::Global;
			}
			else if(text < 0xF0)
			{
				length = 3;
				kind = Instruction::End;
			}
			else
				invalid("Globales Label ohne Namen in RAW-Datei");
		}
		if(length > bytes.size() - offset)
			invalid("Abgeschnittener Befehl in RAW-Datei");
		result.push_back({offset, length, kind});
		offset += length;
		if(kind == Instruction::End)
			lastEnd = offset;
	}
	if(!lastEnd)
		invalid("RAW-Datei enthaelt kein abschliessendes END");
	for(size_t i = lastEnd; i < bytes.size(); ++i)
		if(bytes[i])
			invalid("RAW-Datei enthaelt Daten nach dem letzten END");
	while(!result.empty() && result.back().offset >= lastEnd)
		result.pop_back();
	return result;
}
} // namespace

void importRawProgram(std::map<address_t, Register> &memory, const std::vector<uint8_t> &bytes)
{
	auto instructions = decode(bytes);
	const size_t size = instructions.back().offset + instructions.back().length;
	auto updated = memory;
	auto read = [&](int address) -> unsigned
	{
		auto found = updated.find(address / 7);
		if(address < 0 || found == updated.end())
			invalid("Ungueltiger HP-41-Programmspeicher");
		return found->second.get((address % 7) * 2, (address % 7) * 2 + 1);
	};
	auto write = [&](int address, unsigned value)
	{
		auto found = updated.find(address / 7);
		if(address < 0 || found == updated.end())
			invalid("Nicht genuegend freier Programmspeicher");
		found->second.set((address % 7) * 2, (address % 7) * 2 + 1, value);
	};
	auto status = updated.find(0xD);
	if(status == updated.end())
		invalid("Rechner zuerst einschalten und MEMORY LOST bestaetigen");
	int end = status->second.get(0, 2);
	if(end < 0xC0 || end > 0x1FF || (read(end * 7 + 2) & 0xF0) != 0xC0 || (read(end * 7) & 0xF0) != 0x20)
		invalid("Kein gueltiges .END. gefunden; Rechner zuerst einschalten");
	int base = status->second.get(3, 5);
	if(base <= end || base > 0x200)
		invalid("Ungueltige Grenze zum Datenspeicher");
	std::vector<uint8_t> existing;
	for(int address = base * 7 - 1; address >= end * 7; --address)
		existing.push_back(read(address));
	auto oldInstructions = decode(existing);
	oldInstructions.pop_back(); // the final .END. belongs to the last program
	while(!oldInstructions.empty() && existing[oldInstructions.back().offset] == 0)
		oldInstructions.pop_back();
	bool closeProgram = !oldInstructions.empty() && oldInstructions.back().kind != Instruction::End;
	int free = 0xC0;
	while(free < end && regvalue_t(updated.at(free)))
	{
		unsigned id = updated.at(free).get(12, 13);
		unsigned count = id == 0xF0 ? 1 : updated.at(free).get(10, 11);
		if(!count || count > unsigned(end - free))
			invalid("Ungueltiger RAM-Puffer vor dem Programmspeicher");
		free += count;
	}
	if(size + (closeProgram ? 3 : 0) > size_t((end - free) * 7))
		invalid("Nicht genuegend freier Programmspeicher; SIZE verkleinern");
	unsigned header = read(end * 7 + 2);
	unsigned distance = (((header & 1) << 8) | read(end * 7 + 1)) * 7 + ((header >> 1) & 7);
	int previous = distance ? end * 7 + 2 + distance : 0;
	if(previous && (previous / 7 > 0x1FF || (read(previous) & 0xF0) != 0xC0))
		invalid("Ungueltige Verkettung der HP-41-Programme");
	int destination = end * 7 + 2;
	if(closeProgram)
	{
		// Keep the previous program's terminating END before appending a new one.
		write(end * 7, 0x0D);
		previous = destination;
		destination = end * 7 - 1;
	}
	else
		while(destination % 7 < 6 && !read(destination + 1))
			++destination;
	auto link = [&](int address)
	{
		unsigned offset = previous ? previous - address : 0;
		if(previous && (previous <= address || offset / 7 > 0x1FF))
			invalid("Ungueltige Programmverkettung");
		write(address, 0xC0 | ((offset % 7) << 1) | ((offset / 7) >> 8));
		write(address - 1, (offset / 7) & 255);
		previous = address;
	};
	for(const auto &instruction : instructions)
	{
		for(size_t i = 0; i < instruction.length; ++i)
			write(destination - int(i), bytes[instruction.offset + i]);
		switch(instruction.kind)
		{
		case Instruction::Global:
			link(destination);
			write(destination - 3, 0);
			break;
		case Instruction::End:
			link(destination);
			write(destination - 2, 0x0D);
			break;
		case Instruction::ShortJump:
			write(destination - 1, 0);
			break;
		case Instruction::LongJump:
			write(destination, read(destination) & 0xF0);
			write(destination - 1, 0);
			write(destination - 2, read(destination - 2) & 0x7F);
			break;
		default:
			break;
		}
		destination -= instruction.length;
	}
	int newEnd = destination / 7;
	if(destination % 7 < 2)
		--newEnd;
	if(newEnd < free)
		invalid("Nicht genuegend Platz fuer .END.");
	for(int address = destination; address >= newEnd * 7; --address)
		write(address, 0);
	link(newEnd * 7 + 2);
	write(newEnd * 7, 0x2D);
	status->second.set(0, 2, newEnd);
	memory.swap(updated);
}

std::vector<uint8_t> exportRawPrograms(const std::map<address_t, Register> &memory)
{
	auto status = memory.find(0xD);
	if(status == memory.end())
		invalid("Rechner zuerst einschalten");
	int end = status->second.get(0, 2), base = status->second.get(3, 5);
	if(end < 0xC0 || base > 0x200 || base <= end)
		invalid("Kein gueltiger Programmspeicher gefunden");
	std::vector<uint8_t> bytes;
	for(int address = base * 7 - 1; address >= end * 7; --address)
	{
		auto found = memory.find(address / 7);
		if(found == memory.end())
			invalid("Luecke im Programmspeicher");
		bytes.push_back(found->second.get((address % 7) * 2, (address % 7) * 2 + 1));
	}
	auto instructions = decode(bytes);
	if(instructions.empty() || instructions.back().kind != Instruction::End)
		invalid("Kein .END. gefunden");
	size_t previous = instructions.size() - 1;
	while(previous > 0 && bytes[instructions[previous - 1].offset] == 0)
		--previous;
	if(!previous)
		return {};
	if(instructions[previous - 1].kind == Instruction::End)
		bytes.resize(instructions.back().offset);
	instructions = decode(bytes);
	for(const auto &instruction : instructions)
	{
		size_t i = instruction.offset;
		if(instruction.kind == Instruction::Global || instruction.kind == Instruction::End)
		{
			bytes[i] = 0xC0;
			bytes[i + 1] = 0;
			if(instruction.kind == Instruction::Global)
				bytes[i + 3] = 0;
			else
				bytes[i + 2] = 0x0D;
		}
		else if(instruction.kind == Instruction::ShortJump)
			bytes[i + 1] = 0;
		else if(instruction.kind == Instruction::LongJump)
		{
			bytes[i] &= 0xF0;
			bytes[i + 1] = 0;
			bytes[i + 2] &= 0x7F;
		}
	}
	return bytes;
}
} // namespace NEWT
