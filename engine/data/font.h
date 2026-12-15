#pragma once
// Fonts (.fnx): one bit per pixel, a fixed height, a width per character. FontData and Font::DrawChar in
// src/chaos/graph/font.h and font.cpp. Layout: "FNX:", version 0x10000, a value of unknown use, the height, a second
// unknown value, the first character, the character count, then the offsets of three tables from the start of the
// file: glyph offsets (one 32-bit value per character from `first` on), widths (256 bytes, indexed by the character
// code itself) and the bits. A glyph is `height` rows of ceil(width / 8) bytes, the leftmost pixel in bit 7.
#include <cstdint>
#include <string>
#include <vector>

#include "data/blob.h"

namespace funk {

struct BitmapFont {
    std::uint32_t magic = 0;  // "FNX:" read as a little-endian number, 0x3a584e46
    std::uint32_t version = 0;
    std::uint32_t unknown8 = 0;  // +0x08, a little below the height in all four files
    int height = 0;
    std::uint32_t unknown10 = 0;
    int first = 0;  // first character in the font
    int count = 0;
    std::vector<std::uint32_t> offsets;  // per character from `first`, in bytes into `bits`
    std::vector<std::uint8_t> widths;    // 256 entries
    std::vector<std::uint8_t> bits;

    // The pixels of a character (1 = set), width * height of them in rows; empty if the font has no such character
    // or it has no width. `width` receives its width.
    std::vector<std::uint8_t> glyph(int character, int& width) const;
};

bool read_font(Blob fnx, BitmapFont& out, std::string& error);

}  // namespace funk
