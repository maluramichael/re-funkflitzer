#pragma once
// The race view: a window of the target size onto the backdrop, 1:1 pixels. The original shows 800 x 600 of the
// 2400 x 1800 backdrop; at 1920 x 1080 the same pixels cover 80 % of its width and 60 % of its height.
#include "data/bitmap.h"
#include "gfx/image.h"

namespace funk {

// Target image of w x h with its middle at (center_x, center_y) of the backdrop. The window is pushed back inside
// the backdrop; where the target is larger than the backdrop, the rest is black.
Image render_view(const IndexedImage& backdrop, const Palette& palette, int w, int h, int center_x, int center_y);

}  // namespace funk
