#pragma once
// The race picture of a video: what the window shows, the texts of the race (lap, place, time, names) included.
#include <cstdint>
#include <vector>

#include "sim/race_hud.h"
#include "sim/race_picture.h"

namespace funk {

// Palette indices, view_width x view_height of `picture`; `names`: the drivers' names next to the cars.
inline std::vector<std::uint8_t> video_race_picture(sim::RacePicture& picture, const sim::RaceSim& sim,
                                                    const Palette& palette, const HudFonts& fonts, bool names) {
    std::vector<std::uint8_t> pixels = picture.render().pixels;
    sim::draw_race_texts(pixels, palette, fonts, sim, picture, names);
    return pixels;
}

}  // namespace funk
