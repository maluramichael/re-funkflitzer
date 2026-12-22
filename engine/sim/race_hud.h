#pragma once
// What the race shows besides the picture, like Vehicles::DrawStatus, DrawNames and DrawTime: the names next to the
// cars, the name and the lap and place of
// the driver in the colour of the car at the top left, the time at the top in the middle, "Letzte Runde" blinking in
// the last lap. The finish is one large message in the middle; the start sign is part of the race picture.
#include <cstdint>
#include <vector>

#include "data/bitmap.h"
#include "gfx/hud.h"
#include "gfx/image.h"
#include "sim/race_picture.h"
#include "sim/race_sim.h"

namespace funk::sim {

// Into a 32-bit picture.
void draw_race_hud(Image& image, const HudFonts& fonts, const RaceSim& sim, const Vehicle& car,
                   const std::vector<NameTag>& names = {});

// Into the 8-bit picture of the race (width x height palette indices), like the original: every colour of the text
// becomes the entry of `palette` that is nearest to it.
void draw_race_hud(std::vector<std::uint8_t>& pixels, int width, int height, const Palette& palette,
                   const HudFonts& fonts, const RaceSim& sim, const Vehicle& car,
                   const std::vector<NameTag>& names = {});

}  // namespace funk::sim
