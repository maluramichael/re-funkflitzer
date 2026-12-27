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
    int origin_x = 0;  // where the frame sits in the picture it was cut from (Bitmap::m_originX, m_originY)
    int origin_y = 0;
    int packing = 0;  // how the frame is stored: 0 plain, 0x6 LZO, 0xd runs, 0x6d runs in LZO (Bitmap::m_packed)
    // One palette index per pixel, rows top to bottom. Index 0 is transparent when the frame is drawn as a sprite
    // (Surface::DrawPlain and DrawRuns skip it); run-length frames leave the gaps at 0, so there is no separate mask.
    std::vector<std::uint8_t> pixels;
};

// 256 colours as 0xAARRGGBB.
using Palette = std::array<std::uint32_t, 256>;

// A picture with more bytes is not one of this game: the size stands in the file, so it is checked before memory is
// reserved.
constexpr std::size_t kMaxImageBytes = 64u << 20;

// The header of one frame (Bitmap, 0x10 bytes) of a bitmap set. `data` is where its data starts in the set.
struct FrameHeader {
    std::size_t data = 0;
    int origin_x = 0;
    int origin_y = 0;
    int width = 0;
    int height = 0;
    int packing = 0;
};
bool read_frame_header(Blob set, int index, FrameHeader& out, std::string& error);

// Unpacks a PackedData (packed size, unpacked size, LZO stream; src/chaos/io/unpack.h). The unpacked size must be at
// most `limit`.
bool unpack_lzo(Blob in, std::size_t limit, std::vector<std::uint8_t>& out, std::string& error);

// Number of frames, -1 if `set` is too short for its header.
int frame_count(Blob set);

// Frame `index` of a bitmap set. Plain, LZO-packed (0x6), run-length (0xd) and LZO-packed run-length (0x6d) frames.
bool decode_frame(Blob set, int index, IndexedImage& out, std::string& error);

// A palette file: 256 PALETTEENTRY (red, green, blue, flags), 8 bits per channel.
bool decode_palette(Blob plx, Palette& out, std::string& error);

}  // namespace funk
