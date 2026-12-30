#pragma once
// What the race shows besides the picture, like Vehicles::DrawStatus, DrawNames and DrawTime: the names next to the
// cars, the name and the lap and place of the driver in the colour of the car in an upper corner, the weapon the car
// carries next to the name, the time at the top in the middle, "Letzte Runde" blinking in the last lap. The start sign,
// the pictures of lap and finish and the track map are part of the race picture.
#include <cstdint>
#include <string>
#include <vector>

#include "data/bitmap.h"
#include "gfx/hud.h"
#include "gfx/image.h"
#include "sim/race_picture.h"
#include "sim/race_sim.h"

namespace funk::sim {

// The entry of the palette nearest to one of the 17 fixed colours of the original.
std::uint8_t fixed_palette_index(const Palette& palette, int fixed);

// Vehicles::DrawMap (0x00422370): the small map of the track at the bottom right of the view, a dot per car on it.
// `map` is the frame of the track's map.bmx (the backdrop of backdrop_width x backdrop_height as 128 x 96), stippled.
void draw_race_map(Surface& view, const IndexedImage& map, const RaceSim& sim, const Camera& camera,
                   const Palette& palette, int backdrop_width, int backdrop_height);

// The texts of the whole picture: name, lap, place, the carried weapon and the names next to the cars (`names`) of
// every view in its part of the picture, the time once in the middle, in a demo the blinking line at the bottom. The
// status text is at the right edge for player 1 and at the left one for player 2, RacePicture::flip_view swaps them
// (Vehicles::DrawStatus 0x00421df0). `picture` has rendered what the texts go onto.
void draw_race_texts(Image& image, const HudFonts& fonts, const RaceSim& sim, RacePicture& picture, bool names);
// The same into palette indices of the size of `picture`.
void draw_race_texts(std::vector<std::uint8_t>& pixels, const Palette& palette, const HudFonts& fonts,
                     const RaceSim& sim, RacePicture& picture, bool names);

// One view alone, into a 32-bit picture. `icon`: RacePicture::pickup_icon of the car.
void draw_race_hud(Image& image, const HudFonts& fonts, const RaceSim& sim, const Vehicle& car,
                   const std::vector<NameTag>& names = {}, bool text_right = true, const Image& icon = {});

// Into the 8-bit picture of the race (width x height palette indices), like the original: every colour of the text
// becomes the entry of `palette` that is nearest to it.
void draw_race_hud(std::vector<std::uint8_t>& pixels, int width, int height, const Palette& palette,
                   const HudFonts& fonts, const RaceSim& sim, const Vehicle& car,
                   const std::vector<NameTag>& names = {}, bool text_right = true);

// The box in the middle of the whole picture while the race stands still (Race::Draw 0x00413b20): `text` in the large
// font, 10 pixels of stippled black around it.
void draw_race_notice(IndexedImage& frame, const Palette& palette, const HudFonts& fonts, const std::string& text);
// DrawRaceTitle (0x0041c5b0): the three lines of a cup race in a darkened box in the middle of the loading picture.
void draw_race_title(IndexedImage& frame, const Palette& palette, const HudFonts& fonts, const std::string (&lines)[3]);

}  // namespace funk::sim
