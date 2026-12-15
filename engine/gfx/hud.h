#pragma once
// Text over the race picture with the game's own fonts (font1 to font4.fnx in main.rbx), drawn like Font::DrawChar and
// Messages::Print of the original (src/chaos/graph/font.cpp, src/sim/messages.cpp): every pixel of a glyph in the text
// colour, a black shadow behind it that is height / 8 pixels wide, characters that would leave the picture are skipped.
#include <cstdint>
#include <string>

#include "data/font.h"
#include "data/resblock.h"
#include "gfx/image.h"

namespace funk {

// The four fonts of the game: font1 the large one (messages, start), font2 the status line, font3 the small one,
// font4 the names.
struct HudFonts {
    BitmapFont large, status, small, name;
    // Reads them from <data_dir>/main.rbx. false with the reason in `error`.
    bool load(const std::string& data_dir, std::string& error);
};

// Font::GetTextWidth: the widths of the characters plus height / 8 for the shadow.
int text_width(const BitmapFont& font, const std::string& text);

// Font::DrawText with the top left corner at (x, y).
void draw_text(Image& image, const BitmapFont& font, int x, int y, const std::string& text, std::uint32_t color);

// Messages::Print: x or y of 0 centres the text, a negative value counts from the right or bottom edge.
void print(Image& image, const BitmapFont& font, const std::string& text, int x, int y, std::uint32_t color);

// The colours the original takes from its 17 fixed colours (g_fixedColors), 0xAARRGGBB; index 0 to 16.
std::uint32_t fixed_color(int index);

}  // namespace funk
