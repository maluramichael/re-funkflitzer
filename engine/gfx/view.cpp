#include "gfx/view.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "gfx/letterbox.h"

namespace funk {
namespace {

// Backdrop column (or row) for every target column, -1 outside the backdrop.
void source_index(std::vector<int>& index, int target, int source, int center, float zoom) {
    index.assign(static_cast<std::size_t>(target), -1);
    if (zoom <= 0.0f) return;
    const double span = target / static_cast<double>(zoom);  // backdrop pixels in view
    double origin = 0.0;
    if (span >= source) {
        origin = (source - span) / 2.0;  // centred, black on both sides
    } else {
        origin = std::clamp(center - span / 2.0, 0.0, source - span);
    }
    for (int i = 0; i < target; ++i) {
        const int s = static_cast<int>(std::floor(origin + i / static_cast<double>(zoom)));
        index[static_cast<std::size_t>(i)] = s >= 0 && s < source ? s : -1;
    }
}

}  // namespace

float fill_zoom(int w, int h, int backdrop_w, int backdrop_h, float zoom) {
    if (backdrop_w <= 0 || backdrop_h <= 0) return zoom;
    return std::max({zoom, static_cast<float>(w) / backdrop_w, static_cast<float>(h) / backdrop_h});
}

RaceView race_view(int w, int h, int backdrop_w, int backdrop_h, float zoom) {
    // never fewer than 320 x 240 pixels of the track, the text has to fit
    const float wanted = std::min({fit_scale(w, h, 800, 600) * zoom, w / 320.0f, h / 240.0f});
    const float scale = fill_zoom(w, h, backdrop_w, backdrop_h, wanted);
    const int view_w = std::min(static_cast<int>(std::lround(w / scale)), backdrop_w);
    const int view_h = std::min(static_cast<int>(std::lround(h / scale)), backdrop_h);
    return {view_w, view_h, fill_zoom(w, h, view_w, view_h, scale)};  // no black line where the view was rounded down
}

RaceView window_view(int w, int h, int backdrop_w, int backdrop_h, float zoom, bool original) {
    if (w <= 0 || h <= 0) return {800, 600, 1.0f};
    if (original) return {800, 600, std::min(w / 800.0f, h / 600.0f)};
    return race_view(w, h, backdrop_w, backdrop_h, zoom);
}

void map_view(ViewMap& map, int backdrop_w, int backdrop_h, int w, int h, int center_x, int center_y, float zoom) {
    source_index(map.x, w, backdrop_w, center_x, zoom);
    source_index(map.y, h, backdrop_h, center_y, zoom);
}

void render_view(const IndexedImage& backdrop, const Palette& palette, const ViewMap& map, Image& out) {
    const int w = static_cast<int>(map.x.size());
    const int h = static_cast<int>(map.y.size());
    out.width = w;
    out.height = h;
    out.pixels.assign(static_cast<std::size_t>(w) * h, 0xFF000000u);
    for (int y = 0; y < h; ++y) {
        const int sy = map.y[static_cast<std::size_t>(y)];
        if (sy < 0) continue;
        const std::uint8_t* src = &backdrop.pixels[static_cast<std::size_t>(sy) * backdrop.width];
        std::uint32_t* dst = &out.pixels[static_cast<std::size_t>(y) * w];
        for (int x = 0; x < w; ++x) {
            const int sx = map.x[static_cast<std::size_t>(x)];
            if (sx >= 0) dst[x] = palette[src[sx]];
        }
    }
}

Image render_view(const IndexedImage& backdrop, const Palette& palette, int w, int h, int center_x, int center_y,
                  float zoom) {
    ViewMap map;
    map_view(map, backdrop.width, backdrop.height, w, h, center_x, center_y, zoom);
    Image out;
    render_view(backdrop, palette, map, out);
    return out;
}

Image enlarge_view(std::vector<std::uint8_t> pixels, const RaceView& view, const Palette& palette, int w, int h) {
    IndexedImage frame;
    frame.width = view.width;
    frame.height = view.height;
    frame.pixels = std::move(pixels);
    return render_view(frame, palette, w, h, view.width / 2, view.height / 2, view.scale);
}

}  // namespace funk
