#pragma once
// The race view: a window of the target size onto the backdrop. Zoom 1 shows backdrop pixels 1:1 (the original shows
// 800 x 600 of the 2400 x 1800 backdrop; at 1920 x 1080 the same pixels cover 80 % of its width and 60 % of its
// height). A larger zoom shows less of the track, bigger.
#include "data/bitmap.h"
#include "gfx/image.h"

namespace funk {

// The zoom actually used: at least `zoom`, and large enough that the backdrop covers a w x h target (4K and up).
float fill_zoom(int w, int h, int backdrop_w, int backdrop_h, float zoom);

// Target image of w x h with its middle at (center_x, center_y) of the backdrop, nearest neighbour. The window is
// pushed back inside the backdrop; where the backdrop does not reach, the target is black.
Image render_view(const IndexedImage& backdrop, const Palette& palette, int w, int h, int center_x, int center_y,
                  float zoom = 1.0f);

}  // namespace funk
