#pragma once
// What the menus know while the program goes from the main menu to a race and back (g_unk0x010dac60 and g_profile in
// the original, src/menus/signin.h).
#include <string>
#include <vector>

#include "data/playerfile.h"
#include "flow/players.h"
#include "flow/race_setup.h"
#include "flow/tracks.h"

namespace funk {

struct Session {
    Session(const std::string& game_dir, std::string save_dir) : players(game_dir, std::move(save_dir)), tracks(game_dir) {}

    PlayerBook players;
    TrackList tracks;
    int mode = 0;          // 0 against the computer, 1 circuit, 2 against a friend, 4 the attract mode
    int human_count = 1;   // m_players: the humans of the race
    int player = 1;        // m_player: the seat that is choosing, from 1
    std::vector<PlayerFile> profiles;  // by seat - 1
    RaceSetup race;        // filled in by the menus, run by the race
    RaceResult result;     // of the last race

    PlayerFile& profile(int seat) {
        if (profiles.size() < static_cast<std::size_t>(seat)) profiles.resize(static_cast<std::size_t>(seat));
        return profiles[static_cast<std::size_t>(seat - 1)];
    }
};

}  // namespace funk
