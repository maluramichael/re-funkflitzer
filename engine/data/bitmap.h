#pragma once
// Images of the game: bitmap sets (.bmx) of 8-bit frames and palettes (.plx).
// BitmapSet and Bitmap: src/chaos/graph/bitmap.h, unpacking in Bitmap::CopyTo (src/chaos/graph/bmp.cpp).
#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "data/blob.h"

namespace funk {

struct IndexedImage {
    int width = 0;
    int height = 0;
    std::vector<std::uint8_t> pixels;  // one palette index per pixel, rows top to bottom
};

// 256 colours as 0xAARRGGBB.
using Palette = std::array<std::uint32_t, 256>;

// Frame `index` of a bitmap set. Plain and LZO-packed frames; run-length frames (sprites) are not read yet.
bool decode_frame(Blob set, int index, IndexedImage& out, std::string& error);

// A palette file: 256 PALETTEENTRY (red, green, blue, flags), 8 bits per channel.
bool decode_palette(Blob plx, Palette& out, std::string& error);

}  // namespace funk
