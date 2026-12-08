#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace NEWT {
struct ModulePage
{
	std::string name;
	unsigned position = 0x1F;
	unsigned pageGroup = 0;
	unsigned bank = 1;
	unsigned bankGroup = 0;
	std::array<uint16_t,4096> words{};
};

struct RomModule
{
	std::string title, version, author, copyright, license, format;
	std::vector<ModulePage> pages;
	static RomModule parse(const std::vector<uint8_t> &data, const std::string &extension);
};

struct PlacedModulePage
{
	unsigned page, bank, bankGroup;
	std::array<uint16_t,4096> words;
};

// Ports are numbered 1..4. A module may also consume following empty ports.
std::vector<PlacedModulePage> placeModule(const RomModule &module, unsigned firstPort,
	unsigned lastPort = 4);
}
