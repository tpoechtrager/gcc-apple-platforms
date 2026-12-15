#pragma once
#include <cstdint>

int needsAlignment64(uint32_t insn);
int needsAlignment32(const uint8_t* b, bool thumb, int& hint, int& rn);
