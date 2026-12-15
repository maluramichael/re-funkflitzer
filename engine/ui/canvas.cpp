#include "ui/canvas.h"

#include <algorithm>
#include <cstdlib>
#include <numeric>

namespace funk::ui {

void Canvas::set_clip(const ClipBox& c) {
    clip_ = c;
    clip_set_ = true;
}

void Canvas::put(int x, int y, std::uint8_t source) {
    std::uint8_t& target = pixels[static_cast<std::size_t>(y) * width + x];
    if ((mode & kEmptyOnly) && target) return;
    std::uint8_t c = source;
    if (mode & kTranslated) c = translation[c];
    if ((mode & kKeyed) && c == 0) return;
    if (mode & kXor) {
        target ^= c;
        return;
    }
    target = c;
}

// 0x00435060
void Canvas::draw_image(const IndexedImage& image, int x, int y, int flags) {
    if (image.pixels.empty()) return;
    const int left = clip_set_ ? std::max(clip_.x, 0) : 0;
    const int top = clip_set_ ? std::max(clip_.y, 0) : 0;
    const int right = clip_set_ ? std::min(clip_.x + clip_.width, width) : width;
    const int bottom = clip_set_ ? std::min(clip_.y + clip_.height, height) : height;
    const int x0 = std::max(x, left), x1 = std::min(x + image.width, right);
    const int y0 = std::max(y, top), y1 = std::min(y + image.height, bottom);
    for (int dy = y0; dy < y1; ++dy) {
        const int sy = (flags & kMirrorY) ? image.height - 1 - (dy - y) : dy - y;
        const std::uint8_t* row = &image.pixels[static_cast<std::size_t>(sy) * image.width];
        for (int dx = x0; dx < x1; ++dx) {
            const int sx = (flags & kMirrorX) ? image.width - 1 - (dx - x) : dx - x;
            put(dx, dy, row[sx]);
        }
    }
}

void Canvas::fill_rect(int x, int y, int w, int h, int index) {
    const int left = clip_set_ ? std::max(clip_.x, 0) : 0;
    const int top = clip_set_ ? std::max(clip_.y, 0) : 0;
    const int right = clip_set_ ? std::min(clip_.x + clip_.width, width) : width;
    const int bottom = clip_set_ ? std::min(clip_.y + clip_.height, height) : height;
    for (int dy = std::max(y, top); dy < std::min(y + h, bottom); ++dy) {
        for (int dx = std::max(x, left); dx < std::min(x + w, right); ++dx) {
            pixels[static_cast<std::size_t>(dy) * width + dx] = static_cast<std::uint8_t>(index);
        }
    }
}

void Canvas::stipple_rect(int x, int y, int w, int h, int index) {
    const int left = clip_set_ ? std::max(clip_.x, 0) : 0;
    const int top = clip_set_ ? std::max(clip_.y, 0) : 0;
    const int right = clip_set_ ? std::min(clip_.x + clip_.width, width) : width;
    const int bottom = clip_set_ ? std::min(clip_.y + clip_.height, height) : height;
    for (int dy = std::max(y, top); dy < std::min(y + h, bottom); ++dy) {
        for (int dx = std::max(x, left); dx < std::min(x + w, right); ++dx) {
            if (((dx + dy) & 1) == 0)
                pixels[static_cast<std::size_t>(dy) * width + dx] = static_cast<std::uint8_t>(index);
        }
    }
}

void Canvas::draw_line(int x0, int y0, int x1, int y1, int index) {
    const int dx = std::abs(x1 - x0), dy = -std::abs(y1 - y0);
    const int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        if (x0 >= 0 && y0 >= 0 && x0 < width && y0 < height) {
            pixels[static_cast<std::size_t>(y0) * width + x0] = static_cast<std::uint8_t>(index);
        }
        if (x0 == x1 && y0 == y1) break;
        const int e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}

Image Canvas::to_image(const Palette& palette) const {
    Image image(width, height);
    for (std::size_t i = 0; i < pixels.size(); ++i) image.pixels[i] = palette[pixels[i]] | 0xFF000000u;
    return image;
}

}  // namespace funk::ui
