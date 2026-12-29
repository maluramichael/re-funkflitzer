#pragma once
// The rules of a cup (Players, src/sim/players.cpp) on the cup a player carries in the file (PlayerFile::cup): the
// sixteen players, qualifying and heats on every track, points, prizes and the lap times of the heats nobody watches.
// The menus call these where the original calls the methods of g_profile.m_cup.
#include <random>
#include <string>
#include <vector>

#include "data/inifile.h"
#include "data/playerfile.h"
#include "flow/race_setup.h"
#include "flow/tracks.h"

namespace funk {

// <game_dir>/RCRacers.ini, empty if it cannot be read.
IniFile read_game_ini(const std::string& game_dir);

// The four kinds of cups (g_trackListNames, 0x46a724): amateur, pro, super and random tracks.
const char* cup_kind_name(int mode);  // GetTrackListName, 0x428800
const char* cup_kind_text(int mode);  // GetTrackListText, 0x428810

// The tracks of the cup kind `mode` (TrackList::Load and Select, the sections Circuit1, Circuit2 and SuperCircuit of
// RCRacers.ini; the random cup is four different tracks of the super cup, TrackList::Shuffle 0x4312f0). Tracks without
// a script in Data/ are left out, as TrackList::Has does.
std::vector<CupTrack> cup_tracks(int mode, const IniFile& game_ini, const TrackList& tracks, std::mt19937& random);

class CupRules {
public:
    // `game_ini` is RCRacers.ini (lap times and upgrades of the computer players).
    CupRules(const IniFile& game_ini, std::mt19937& random) : ini_(game_ini), random_(random) {}

    // Players::Begin (0x427df0): the player and the fifteen computer players, then the first track. false if the kind
    // has no tracks.
    bool begin(PlayerFile& profile, int mode, std::vector<CupTrack> tracks);
    // Players::StartTrack (0x427ed0): who drives the qualifying with whom.
    void start_track(PlayerFile& profile, int track);
    // Players::NextTrack (0x428170)
    bool next_track(PlayerFile& profile);
    // Players::DrawHeats (0x428190): the heats by the times of the qualifying.
    static void draw_heats(Cup& cup);
    // Players::GetPrize (0x428230): places 0 to 15 of a heat, -1 to -3 the first three of the cup.
    static int prize(const Cup& cup, int place);
    // Players::GetLaps (0x4287c0): the race length, the qualifying 6/10 of it.
    static int laps(const Cup& cup, int race_length);
    // Players::GetName (0x428790): "A-HAUPT" to "D-HAUPT" or "QUALIFIZIERUNG".
    static const char* stage_name(const Cup& cup);

    // Players::SetupTrack and SetupViews (0x427cb0, 0x427d30): the race of the player's group, the player first; the
    // place on the grid is the position in the group, the player is a human, the others computer players.
    RaceSetup race(const PlayerFile& profile, const TrackList& tracks, int race_length) const;
    // Players::Evaluate (0x428270): times of the own group from `result`, the others from their lap times on the
    // track; then points and prizes. `fixed_laps` is Race::m_unk0x04 == 1 (raceType 0).
    void evaluate(PlayerFile& profile, const RaceSetup& setup, const RaceResult& result, bool fixed_laps);

    // LoadUpgrades (0x41d4b0): tires, shocks and motor of a computer player, `difficulty` 0 is easy.
    void upgrades(const std::string& name, int difficulty, int levels[3]) const;

private:
    int lap_time(int difficulty, float best, float middle, float worst);

    const IniFile& ini_;
    std::mt19937& random_;
};

// The comparisons of the cup lists (0x427cd0, 0x427ce0, 0x427d00), less than zero when `a` comes first.
int compare_points(const CupPlayer& a, const CupPlayer& b);
int compare_times(const CupPlayer& a, const CupPlayer& b);
int compare_heats(const CupPlayer& a, const CupPlayer& b);
// The indices of the players in the order of `compare` (sort_entries).
std::vector<int> sort_cup(const Cup& cup, int (*compare)(const CupPlayer&, const CupPlayer&));

}  // namespace funk
