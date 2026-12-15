#pragma once
// A track of the game, as far as the engine reads it today: the backdrop and its palette.
// The track archive <name>.rbx lies in the Data folder of the game. The original copies it from the CD and opens it as
// a resource block (OpenTrackCopy, Track::Reload in src/sim/track.cpp); the backdrop is the single frame of
// track.bmx (LoadBackdrop), 2400 x 1800 pixels prerendered in 8 bit. Its palette is track.plx, the same bytes as
// load<number>.plx in main.rbx that Track::LoadPalette loads.
#include <string>

#include "data/bitmap.h"

namespace funk {

struct Track {
    std::string name;
    IndexedImage backdrop;
    Palette palette{};
};

bool load_track(const std::string& data_dir, const std::string& name, Track& out, std::string& error);

}  // namespace funk
