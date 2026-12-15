#pragma once
// The line of a video in the upper right corner: white text with a black shadow in a font of the game.
#include <string>

#include "data/font.h"
#include "gfx/image.h"

namespace funk {

// Right-aligned at `right`, the glyphs scaled by `scale`.
void draw_caption(Image& image, const BitmapFont& font, const std::string& text, int right, int top, int scale);

}  // namespace funk
