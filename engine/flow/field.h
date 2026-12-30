#pragma once
// The field of a race (ShowTrackSelection, 0x430030 in src/menus/signin.cpp, which builds the views of a race): the
// humans of the session, the computer cars after them, and the place of each on the grid.
#include "flow/session.h"

namespace funk {

// Fills session.race.entries from the profiles of the seats 1 to human_count and the opponents table of the game
// (0x46a5f8).
void build_field(Session& session);

// The demo of the main menu (StartDemo, 0x004303d0): a random track of the super cup and four different computer cars.
// The track is empty when the game has none. Of the session only the random numbers move on.
RaceSetup demo_field(Session& session);

// What the option pages say about every race, also those of a cup: boxes, names, map, sides, kind of the end.
void apply_prefs(RaceSetup& race, const Prefs& prefs);

}  // namespace funk
