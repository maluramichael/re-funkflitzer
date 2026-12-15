#include "gfx/view.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace funk {
namespace {

// Backdrop column (or row) for every target column, -1 outside the backdrop.
std::vector<int> source_index(int target, int source, int center, float zoom) {
    const double span = target / static_cast<double>(zoom);  // backdrop pixels in view
    double origin = 0.0;
    if (span >= source) {
        origin = (source - span) / 2.0;  // centred, black on both sides
    } else {
        origin = std::clamp(center - span / 2.0, 0.0, source - span);
    }
    std::vector<int> index(static_cast<std::size_t>(target));
    for (int i = 0; i < target; ++i) {
        const int s = static_cast<int>(std::floor(origin + i / static_cast<double>(zoom)));
        index[static_cast<std::size_t>(i)] = s >= 0 && s < source ? s : -1;
    }
    return index;
}

}  // namespace

float fill_zoom(int w, int h, int backdrop_w, int backdrop_h, float zoom) {
    if (backdrop_w <= 0 || backdrop_h <= 0) return zoom;
    return std::max({zoom, static_cast<float>(w) / backdrop_w, static_cast<float>(h) / backdrop_h});
}

Image render_view(const IndexedImage& backdrop, const Palette& palette, int w, int h, int center_x, int center_y,
                  float zoom) {
    Image out(w, h);
    if (zoom <= 0.0f) return out;
    const std::vector<int> xs = source_index(w, backdrop.width, center_x, zoom);
    const std::vector<int> ys = source_index(h, backdrop.height, center_y, zoom);
    for (int y = 0; y < h; ++y) {
        const int sy = ys[static_cast<std::size_t>(y)];
        if (sy < 0) continue;
        const std::uint8_t* src = &backdrop.pixels[static_cast<std::size_t>(sy) * backdrop.width];
        std::uint32_t* dst = &out.pixels[static_cast<std::size_t>(y) * w];
        for (int x = 0; x < w; ++x) {
            const int sx = xs[static_cast<std::size_t>(x)];
            if (sx >= 0) dst[x] = palette[src[sx]];
        }
    }
    return out;
}

}  // namespace funk
