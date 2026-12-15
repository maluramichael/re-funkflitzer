// Depth images (.zbx) from the game data.
#include <algorithm>
#include <cstdio>

#include "data/bitmap.h"
#include "data/depth.h"
#include "data/resblock.h"
#include "re/test.h"

using re::test::check;

RE_TEST_DATA(frogpond_track_depth) {
    funk::ResBlock block;
    check(block.load(game_dir + "/Data/frogpond.rbx"), "frogpond.rbx: " + block.error());
    const funk::Blob zbx = block.find("track.zbx");
    check(zbx && funk::frame_count(zbx) == 1, "track.zbx has one frame");
    funk::DepthFrame depth;
    std::string error;
    check(funk::decode_depth_frame(zbx, 0, depth, error), "decode: " + error);
    // the backdrop is 2400 x 1800 pixels (track.bmx), the file counts the 16-bit values in bytes: 4800 x 1800
    check(depth.width == 2400 && depth.height == 1800, "2400 x 1800 values");
    check(depth.depths.size() == 2400u * 1800u, "one value per backdrop pixel");
    const auto [lowest, highest] = std::minmax_element(depth.depths.begin(), depth.depths.end());
    check(*lowest < *highest, "depths vary: " + std::to_string(*lowest) + " to " + std::to_string(*highest));
    funk::IndexedImage backdrop;
    check(funk::decode_frame(block.find("track.bmx"), 0, backdrop, error), "track.bmx: " + error);
    check(backdrop.width == depth.width && backdrop.height == depth.height, "same size as the backdrop");
}

// A sprite mask holds one depth per visible pixel of the sprite frame with the same number (the sprites are
// fileNNNN.bmx, the masks fileNNNN+1.zbx).
RE_TEST_DATA(sprite_masks_match_their_sprites) {
    int frames = 0;
    for (const char* name : {"BackYard.rbx", "haunted.rbx", "Extreme.rbx", "frogpond.rbx"}) {
        funk::ResBlock block;
        check(block.load(game_dir + "/Data/" + name), std::string(name) + ": " + block.error());
        for (std::size_t i = 0; i < block.count(); ++i) {
            const std::string& entry = block.name(i);
            if (entry.size() != 12 || entry.compare(0, 4, "FILE") != 0 || entry.compare(8, 4, ".ZBX") != 0) continue;
            char sprites[16];
            std::snprintf(sprites, sizeof(sprites), "FILE%04d.BMX", std::stoi(entry.substr(4, 4)) - 1);
            const funk::Blob bmx = block.find(sprites);
            const funk::Blob zbx = block.data(i);
            check(bmx && funk::frame_count(bmx) == funk::frame_count(zbx), entry + " has a sprite set");
            for (int f = 0; bmx && f < funk::frame_count(zbx); ++f) {
                funk::IndexedImage image;
                funk::DepthFrame depth;
                std::string error;
                check(funk::decode_frame(bmx, f, image, error), entry + ": sprite: " + error);
                check(funk::decode_depth_frame(zbx, f, depth, error), entry + ": mask: " + error);
                const auto visible = static_cast<std::size_t>(
                    std::count_if(image.pixels.begin(), image.pixels.end(), [](std::uint8_t c) { return c != 0; }));
                check(depth.depths.size() == visible && depth.width == image.width && depth.height == image.height &&
                          depth.origin_x == image.origin_x && depth.origin_y == image.origin_y,
                      entry + " frame " + std::to_string(f) + ": " + std::to_string(depth.depths.size()) +
                          " depths for " + std::to_string(visible) + " visible pixels");
                ++frames;
            }
        }
    }
    check(frames > 100, "checked many sprite masks, got " + std::to_string(frames));
}
