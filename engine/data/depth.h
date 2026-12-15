#pragma once
// Depth images (.zbx): bitmap sets whose frames hold 16-bit depth values. Two uses:
//  - track.zbx, one frame that covers the whole backdrop with one value per backdrop pixel (LoadBackdropDepth,
//    src/sim/track.cpp; the game fills the depth with 0xffff when the file is missing);
//  - fileNNNN.zbx next to the sprites fileNNNN-1.bmx: per frame the depths of the visible pixels of the sprite frame,
//    in drawing order, one value per pixel that is not colour 0 (Surface::DrawMasked, src/chaos/graph/blit.cpp).
// In the file a frame is described like a bitmap, but counts bytes: width and origin x are twice the pixel values.
#include <cstdint>
#include <string>
#include <vector>

#include "data/blob.h"

namespace funk {

struct DepthFrame {
    int origin_x = 0;  // in pixels, like the frame of the sprite it belongs to
    int origin_y = 0;
    int width = 0;  // in pixels
    int height = 0;
    std::vector<std::uint16_t> depths;  // track.zbx: width * height values; sprite masks: one per visible pixel
};

bool decode_depth_frame(Blob set, int index, DepthFrame& out, std::string& error);

}  // namespace funk
