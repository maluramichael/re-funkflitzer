#pragma once
// 32-bit image (0xAARRGGBB per pixel), the output of the renderer and of -shot.
#include <cstdint>
#include <string>
#include <vector>

namespace funk {

struct Image {
    int width = 0;
    int height = 0;
    std::vector<std::uint32_t> pixels;  // rows top to bottom

    Image() = default;
    Image(int w, int h, std::uint32_t fill = 0xFF000000u)
        : width(w), height(h), pixels(static_cast<std::size_t>(w) * h, fill) {}
    std::uint32_t at(int x, int y) const { return pixels[static_cast<std::size_t>(y) * width + x]; }
};

// 24-bit BMP, false on a write error.
bool save_bmp(const Image& image, const std::string& path);

}  // namespace funk
