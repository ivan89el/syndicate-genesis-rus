#pragma once

#include <cstdint>
#include <string>

namespace assets {

// Write the data ranges of the ROM dump at rom_path into dir (checks it is the right dump).
bool extract(const std::string &rom_path, const std::string &dir, std::string *err);
// Load the files from dir into the ROM image.
bool load(const std::string &dir, uint8_t *rom, std::string *err);
// Sample n's file, relative to the data dir.
std::string sample_file(int n);

} // namespace assets
