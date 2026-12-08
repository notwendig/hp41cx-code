#pragma once
#include "register.h"
#include <map>
#include <vector>

namespace NEWT
{
// Import packed HP-41 FOCAL code at .END.; preserve existing programs and data.
void importRawProgram(std::map<address_t, Register> &memory, const std::vector<uint8_t> &bytes);
std::vector<uint8_t> exportRawPrograms(const std::map<address_t, Register> &memory);
} // namespace NEWT
