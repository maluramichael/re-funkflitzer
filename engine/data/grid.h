#pragma once
// The grid of a track (track.grd): a surface type per cell and a height per corner on a regular grid (Grid,
// src/sim/grid.h and grid.cpp). Rows are 1 << shift cells apart, the first `width` cells of a row are used.
#include <cstdint>
#include <string>
#include <vector>

#include "data/blob.h"

namespace funk {

struct TrackGrid {
    std::uint32_t magic = 0;    // 0xbacabaca in all files
    std::uint32_t version = 0;  // 0x64 in all files
    float origin_x = 0;
    float origin_y = 0;
    float base_height = 0;
    float scale = 0;  // cells per unit
    int shift = 0;    // log2 of the row length
    int width = 0;
    int height = 0;
    std::vector<std::uint8_t> types;     // (height << shift) cells, index = (y << shift) + x
    std::vector<std::uint16_t> heights;  // the same indexing, 8.8 fixed point above base_height

    std::size_t index(int x, int y) const {
        return (static_cast<std::size_t>(y) << shift) + static_cast<std::size_t>(x);
    }
    // Grid::GetHeight(int)
    float height_at(std::size_t index) const { return heights[index] * (1.0f / 256.0f) + base_height; }
};

bool read_grid(Blob grd, TrackGrid& out, std::string& error);

}  // namespace funk
