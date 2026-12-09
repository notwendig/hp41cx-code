/**
 * @file
 * @brief HP-82143A-Druckermodell und Rasterausgabe.
 * @ingroup core
 */
// HP 82143A NPIC interface: SELPF 9, PRINTC, RDPTRN and ?PFLG.
// Protocol reference: V41 HP41Printer.cpp, Warren Furlow / Christoph Giesselink.
#include "NewTPrinter.h"
#include "PrinterFont.h"
#include <algorithm>

namespace NEWT
{
NewTPrinter::NewTPrinter() : NewTPeriphery(9, 1)
{
}

void NewTPrinter::setOutput(std::function<void(const Line &)> output)
{
	std::lock_guard lock(mutex_);
	output_ = std::move(output);
}

void NewTPrinter::setMode(unsigned mode)
{
	std::lock_guard lock(mutex_);
	status_ = (status_ & ~0xC000U) | (mode == 2 ? 0x8000 : mode == 1 ? 0x4000 : 0);
}

void NewTPrinter::setKey(bool advance, bool pressed)
{
	std::lock_guard lock(mutex_);
	unsigned mask = advance ? 0x1000 : 0x2000;
	if(pressed)
		status_ |= mask;
	else
		status_ &= ~mask;
}

const Register &NewTPrinter::get(address_t)
{
	std::lock_guard lock(mutex_);
	result_ = uint64_t(status_) << 40;
	return result_;
}

bool NewTPrinter::ropc(bool &end, unsigned instruction, Register &data)
{
	std::lock_guard lock(mutex_);
	end = instruction & 1;
	if((instruction & 0x3F) == 3)
	{
		unsigned flag = instruction >> 6;
		return flag == 1 || flag == 2;
	}
	if(instruction == 0x007)
		write(data.get(0, 1));
	else if(instruction == 0x03A)
		data = uint64_t(status_) << 40;
	return false;
}

void NewTPrinter::addCharacter(unsigned character)
{
	if((mode_ & 1) && character >= 'A' && character <= 'Z')
		character += 32;
	std::vector<uint8_t> columns;
	for(unsigned i = 0; i < 7; ++i)
	{
		uint8_t column = (i == 0 || i == 6) ? 0 : printerFont[character & 127][i - 1];
		columns.push_back(column);
		if(mode_ & 4)
			columns.push_back(column);
	}
	buffer_.push_back(std::move(columns));
}

void NewTPrinter::flush(bool right)
{
	Line line{};
	size_t width = 0;
	while(!buffer_.empty() && width + buffer_.front().size() <= line.size())
	{
		for(auto column : buffer_.front())
			line[width++] = column;
		buffer_.pop_front();
	}
	if(right && width < line.size())
	{
		std::move_backward(line.begin(), line.begin() + width, line.end());
		std::fill(line.begin(), line.end() - width, 0);
	}
	count_ = buffer_.size();
	if(buffer_.empty())
		status_ |= 0x100;
	else
		status_ &= ~0x100U;
	if(output_)
		output_(line);
}

void NewTPrinter::write(uint8_t byte)
{
	bool end = byte == 0xE0 || byte == 0xE8;
	status_ &= ~8U;
	if(end)
	{
		status_ = (status_ & ~0x10U) | 8 | ((byte & 8) << 1);
		flush(byte & 8);
		return;
	}
	if(byte >= 0xFE)
	{
		status_ = (status_ & ~4U) | ((byte & 1) << 2);
		return;
	}
	if(byte >= 0xE0)
		return;
	if(byte < 0x80)
	{
		if(mode_ & 2)
			buffer_.push_back(std::vector<uint8_t>((mode_ & 4) ? 2 : 1, byte));
		else
			addCharacter(byte);
	}
	else if(byte >= 0xA0 && byte <= 0xB7)
		for(unsigned i = 0; i < unsigned(byte - 0xA0); ++i)
			addCharacter(' ');
	else if(byte >= 0xB8 && byte <= 0xBF)
		for(unsigned i = 0; i < unsigned(byte - 0xB8); ++i)
			buffer_.push_back(std::vector<uint8_t>((mode_ & 4) ? 2 : 1, 0));
	else if(byte >= 0xD0 && byte <= 0xD7)
	{
		mode_ = byte & 7;
		status_ = (status_ & ~0xE0U) | ((mode_ & 1) << 7) | ((mode_ & 2) << 5) | ((mode_ & 4) << 3);
	}
	status_ &= ~0x100U;
	if(++count_ >= 43)
		flush(status_ & 0x10);
}
} // namespace NEWT
