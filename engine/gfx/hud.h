#pragma once
// Text on a finished image with a built-in 5 x 7 pixel font (capital letters, digits and a few signs), for the race
// information that the matching source draws with the game's own fonts and bitmaps (lap, place, time, start sign).
#include <cstdint>
#include <string>

#include "gfx/image.h"

namespace funk {

// Pixels of a text of `scale` times the font size, in the width and height it needs. Lower case letters count as capitals,
// unknown characters as a space. Every character is 6 pixels wide (5 and a gap) and 7 high, times `scale`.
int text_width(const std::string& text, int scale);
int text_height(int scale);

// Draws `text` with its top left corner at (x, y), black shadow one pixel (times scale) to the bottom right.
void draw_text(Image& image, int x, int y, const std::string& text, int scale, std::uint32_t color);

}  // namespace funk
