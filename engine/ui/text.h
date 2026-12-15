#pragma once
// Text on a canvas: TBFont::DrawString (0x433f50) and the helpers of the menus (src/menus/menutext.cpp).
#include <string>

#include "data/tbfont.h"
#include "ui/canvas.h"

namespace funk::ui {

// Draws `text` with its top left at x, y in the canvas colour, clipped to the clip box. `length` characters, -1 for
// all.
void draw_string(Canvas& canvas, const TbFont& font, const std::string& text, int x, int y, int length = -1);

// DrawShadowedText, 0x42fe70: the shadow 3 pixels left and down, the text over it.
void draw_shadowed_text(Canvas& canvas, const TbFont& font, const std::string& text, int x, int y, int color,
                        int shadow);

// The palette index nearest to a colour (TBPaletteSearch::FindNearest, 0x439c20), looked at from `first` on for
// `count`.
int find_nearest(const Palette& palette, std::uint32_t rgb, int first, int count);

// DrawRgbText, 0x42fee0: `rgb` as 0x00bbggrr like COLORREF, the shadow is black.
void draw_rgb_text(Canvas& canvas, const Palette& palette, const TbFont& font, const std::string& text, int x, int y,
                   std::uint32_t colorref);

// DrawStyledText, 0x42ff70: 0 white, 1 yellow, 2 cyan, 3 green, 4 blue.
void draw_styled_text(Canvas& canvas, const Palette& palette, const TbFont& font, const std::string& text, int x, int y,
                      int style);

}  // namespace funk::ui
