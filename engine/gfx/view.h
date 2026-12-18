#pragma once
// The race view: a window of the target size onto the backdrop. Zoom 1 shows backdrop pixels 1:1 (the original shows
// 800 x 600 of the 2400 x 1800 backdrop; at 1920 x 1080 the same pixels cover 80 % of its width and 60 % of its
// height). A larger zoom shows less of the track, bigger.
#include <vector>

#include "data/bitmap.h"
#include "gfx/image.h"

namespace funk {

// The zoom actually used: at least `zoom`, and large enough that the backdrop covers a w x h target (4K and up).
float fill_zoom(int w, int h, int backdrop_w, int backdrop_h, float zoom);

// Which backdrop column every target column shows (x, w entries) and which row every target row (y, h entries), -1
// where the backdrop does not reach. The target has its middle at (center_x, center_y) of the backdrop, nearest
// neighbour, and is pushed back inside the backdrop.
struct ViewMap {
    std::vector<int> x;
    std::vector<int> y;
};
void map_view(ViewMap& map, int backdrop_w, int backdrop_h, int w, int h, int center_x, int center_y, float zoom);

// The target picture of a map, black where it has -1. `out` keeps its buffer from picture to picture.
void render_view(const IndexedImage& backdrop, const Palette& palette, const ViewMap& map, Image& out);

// Both in one, as a new image.
Image render_view(const IndexedImage& backdrop, const Palette& palette, int w, int h, int center_x, int center_y,
                  float zoom = 1.0f);

}  // namespace funk
