#include "gfx/view.h"

#include <algorithm>

namespace funk {
namespace {

// First backdrop column (or row) of the window, and the first target column it lands on.
void place(int target, int source, int center, int& from, int& to) {
    if (target >= source) {
        from = 0;
        to = (target - source) / 2;
    } else {
        from = std::clamp(center - target / 2, 0, source - target);
        to = 0;
    }
}

}  // namespace

Image render_view(const IndexedImage& backdrop, const Palette& palette, int w, int h, int center_x, int center_y) {
    Image out(w, h);
    int from_x = 0, to_x = 0, from_y = 0, to_y = 0;
    place(w, backdrop.width, center_x, from_x, to_x);
    place(h, backdrop.height, center_y, from_y, to_y);
    const int cols = std::min(w - to_x, backdrop.width - from_x);
    const int rows = std::min(h - to_y, backdrop.height - from_y);
    for (int y = 0; y < rows; ++y) {
        const std::uint8_t* src = &backdrop.pixels[static_cast<std::size_t>(from_y + y) * backdrop.width + from_x];
        std::uint32_t* dst = &out.pixels[static_cast<std::size_t>(to_y + y) * w + to_x];
        for (int x = 0; x < cols; ++x) dst[x] = palette[src[x]];
    }
    return out;
}

}  // namespace funk
