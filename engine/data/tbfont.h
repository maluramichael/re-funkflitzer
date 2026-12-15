#pragma once
// Fonts of the interface library (.tbf, TBFont in src/chaos/graph/tbfont.h): 256 glyphs, one bit per pixel. A file
// is the chunk "TBF:" with a version, a name and the glyph table, then the bits. Only the 1-bit fonts of version 1001
// and 1002 that the game ships are read; the grey-level fonts (flags 1) are refused.
#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "data/blob.h"

namespace funk {

struct TbGlyph {
    std::uint32_t offset = 0;  // in 32-bit words into TbFont::bits
    int left = 0;
    int top = 0;
    int width = 0;
    int height = 0;
    int advance = 0;
    int line_height = 0;
};

struct TbFont {
    int version = 0;
    std::string name;
    std::uint32_t flags = 0;
    std::array<TbGlyph, 256> glyphs;
    std::vector<std::uint8_t> bits;  // rows of ceil(width / 32) little-endian words, the leftmost pixel in the top bit

    // TBFont::GetWidth, 0x433e50: the width of `length` characters of `text` (all of it for -1); with `kerning` the
    // last glyph counts by its bits, not its advance.
    int text_width(const std::string& text, int length = -1, bool kerning = false) const;
    // TBFont::GetHeight (0x433ee0), the highest line height of the first `length` characters.
    int text_height(const std::string& text, int length = -1) const;
    // TBFont::GetLineHeight, 0x433f30
    int line_height() const;
    // The word `index` of the bits, 0 beyond the end.
    std::uint32_t word(std::size_t index) const;
};

// LoadFont, 0x433620.
bool read_tbfont(Blob file, TbFont& out, std::string& error);

}  // namespace funk
