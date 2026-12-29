#pragma once
// The race view: a part of the backdrop, enlarged to the window.
#include <vector>

#include "data/bitmap.h"
#include "gfx/image.h"

namespace funk {

// The zoom actually used: at least `zoom`, and large enough that the backdrop covers a w x h target (4K and up).
float fill_zoom(int w, int h, int backdrop_w, int backdrop_h, float zoom);

// The race view of a w x h window: how much of the backdrop it shows and by what factor that is enlarged. The original
// shows 800 x 600 of the 2400 x 1800 backdrop around the car. The window shows the same, enlarged by the factor of the
// menu pages (fit_scale of 800 x 600: a whole number where it keeps 75 % of the size), so a bigger or wider window has
// somewhat more around the car and the cars grow with it. `zoom` (setting, 1 = the original) multiplies the factor.
struct RaceView {
    int width;
    int height;
    float scale;
};
RaceView race_view(int w, int h, int backdrop_w, int backdrop_h, float zoom);

// What the race in a w x h window shows: race_view, with `original` the original's 800 x 600 enlarged to fit, bars
// around it. 800 x 600 at 1 for a window without a size.
RaceView window_view(int w, int h, int backdrop_w, int backdrop_h, float zoom, bool original);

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

// A finished race picture (view.width x view.height palette indices) enlarged to a w x h picture, as the window of that
// size shows it: the recorders make their video frames with it.
Image enlarge_view(std::vector<std::uint8_t> pixels, const RaceView& view, const Palette& palette, int w, int h);

}  // namespace funk
