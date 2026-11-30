#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace graphics {

// Write the graphics of ROM dump d as PNG files into dir/gfx and blank them in d (the rest of d is
// written as the data ranges).
bool extract(std::vector<uint8_t> &d, const std::string &dir, std::string *err);
// Load the PNG files from dir/gfx into the ROM image and the unpacked graphics.
bool load(const std::string &dir, uint8_t *rom, std::string *err);

} // namespace graphics
