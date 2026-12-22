#include "gfx/letterbox.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace funk {

float fit_scale(int screen_w, int screen_h, int virt_w, int virt_h) {
    if (virt_w <= 0 || virt_h <= 0) return 1.0f;
    const float s = std::min(static_cast<float>(screen_w) / virt_w, static_cast<float>(screen_h) / virt_h);
    if (s < 1.0f) return s;
    const float whole = std::floor(s);
    return whole >= 0.75f * s ? whole : s;
}

Placement place(int screen_w, int screen_h, int virt_w, int virt_h) {
    Placement p;
    p.scale = fit_scale(screen_w, screen_h, virt_w, virt_h);
    p.width = static_cast<int>(virt_w * p.scale);
    p.height = static_cast<int>(virt_h * p.scale);
    p.x = (screen_w - p.width) / 2;
    p.y = (screen_h - p.height) / 2;
    return p;
}

namespace {

// One axis of to_picture: window pixels from the edge of the picture to picture pixels, through the pixel centre.
int picture_pixel(int offset, float scale, int size) {
    return std::min(static_cast<int>((static_cast<float>(offset) + 0.5f) / scale), size - 1);
}

}  // namespace

bool to_picture(const Placement& at, int wx, int wy, int virt_w, int virt_h, int& px, int& py) {
    if (wx < at.x || wy < at.y || wx >= at.x + at.width || wy >= at.y + at.height) return false;
    px = picture_pixel(wx - at.x, at.scale, virt_w);
    py = picture_pixel(wy - at.y, at.scale, virt_h);
    return true;
}

namespace {

constexpr int kGridW = 32;
constexpr int kGridH = 24;

// The page averaged to 32 x 24 cells, each channel at half brightness.
std::array<std::array<float, 3>, kGridW * kGridH> grid_of(const Image& page) {
    std::array<std::array<float, 3>, kGridW * kGridH> grid{};
    for (int gy = 0; gy < kGridH; gy++) {
        for (int gx = 0; gx < kGridW; gx++) {
            const int x0 = gx * page.width / kGridW, x1 = std::max(x0 + 1, (gx + 1) * page.width / kGridW);
            const int y0 = gy * page.height / kGridH, y1 = std::max(y0 + 1, (gy + 1) * page.height / kGridH);
            float sum[3] = {0, 0, 0};
            for (int y = y0; y < y1; y++) {
                for (int x = x0; x < x1; x++) {
                    const std::uint32_t c = page.at(x, y);
                    sum[0] += static_cast<float>((c >> 16) & 0xff);
                    sum[1] += static_cast<float>((c >> 8) & 0xff);
                    sum[2] += static_cast<float>(c & 0xff);
                }
            }
            const float n = static_cast<float>((x1 - x0) * (y1 - y0)) * 2.0f;
            grid[static_cast<std::size_t>(gy * kGridW + gx)] = {sum[0] / n, sum[1] / n, sum[2] / n};
        }
    }
    return grid;
}

}  // namespace

Image letterbox(const Image& page, int w, int h, const Placement& at, bool blur) {
    Image out(w, h, 0xFF000000u);
    if (page.width <= 0 || page.height <= 0 || w <= 0 || h <= 0) return out;
    if (blur) {
        // a quarter of the window size is enough for a picture this soft, then nearest neighbour
        const auto grid = grid_of(page);
        const int qw = std::max(1, w / 4), qh = std::max(1, h / 4);
        std::vector<std::uint32_t> quarter(static_cast<std::size_t>(qw) * qh);
        for (int y = 0; y < qh; y++) {
            const float fy = std::clamp((y + 0.5f) * kGridH / qh - 0.5f, 0.0f, kGridH - 1.0f);
            const int y0 = static_cast<int>(fy), y1 = std::min(y0 + 1, kGridH - 1);
            const float ty = fy - static_cast<float>(y0);
            for (int x = 0; x < qw; x++) {
                const float fx = std::clamp((x + 0.5f) * kGridW / qw - 0.5f, 0.0f, kGridW - 1.0f);
                const int x0 = static_cast<int>(fx), x1 = std::min(x0 + 1, kGridW - 1);
                const float tx = fx - static_cast<float>(x0);
                std::uint32_t c = 0xFF000000u;
                for (int k = 0; k < 3; k++) {
                    const auto g = [&](int gx, int gy) { return grid[static_cast<std::size_t>(gy * kGridW + gx)][k]; };
                    const float top = g(x0, y0) + (g(x1, y0) - g(x0, y0)) * tx;
                    const float bottom = g(x0, y1) + (g(x1, y1) - g(x0, y1)) * tx;
                    c |= static_cast<std::uint32_t>(top + (bottom - top) * ty) << (16 - 8 * k);
                }
                quarter[static_cast<std::size_t>(y) * qw + x] = c;
            }
        }
        for (int y = 0; y < h; y++) {
            const int qy = std::min(y * qh / h, qh - 1);
            for (int x = 0; x < w; x++) {
                out.pixels[static_cast<std::size_t>(y) * w + x] =
                    quarter[static_cast<std::size_t>(qy) * qw + std::min(x * qw / w, qw - 1)];
            }
        }
    }
    for (int y = std::max(0, at.y); y < std::min(h, at.y + at.height); y++) {
        const int sy = picture_pixel(y - at.y, at.scale, page.height);
        for (int x = std::max(0, at.x); x < std::min(w, at.x + at.width); x++) {
            const int sx = picture_pixel(x - at.x, at.scale, page.width);
            out.pixels[static_cast<std::size_t>(y) * w + x] = page.at(sx, sy);
        }
    }
    return out;
}

}  // namespace funk
