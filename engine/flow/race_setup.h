#pragma once
// The contract between the menus and the race. The menus fill a RaceSetup, hand it to a RaceRunner and show the
// RaceResult it returns on the results screen and the podium. Neither side includes the other: `engine/ui` and
// `engine/flow` know nothing about `engine/sim`, the app plugs a runner in.
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace funk {

enum class RaceKind {
    Single,  // "Gegen den Computer" and "Streckenrennen": one track, one human against computer cars
    Friend,  // "Gegen einen Freund": two humans, computer cars fill up the field
    Cup,     // a track of a cup (circuit); the points of the cup are kept by the flow
};

// One car of the race. The entries are in the order of the players: player 1, player 2 (against a friend), then the
// computer cars. The index is that of the vehicle, which gives it its colour, and what RacerResult::entry refers to.
struct RacerEntry {
    std::string name;
    bool human = false;
    int vehicle = 1;  // 1 buggy, 2 stadium truck, 3 monster truck, 4 baja (g_vehicleType in src)
    int paint = 1;    // 1 to 6
    // Upgrade levels 0 to 4 of the car (Profile::m_levels of a human, the table of the computer driver otherwise).
    int tires = 0;
    int shocks = 0;
    int motor = 0;
    int grid = -1;  // View::m_number: the place on the grid from 0, -1 the index of the entry
};

struct RaceSetup {
    RaceKind kind = RaceKind::Single;
    std::string track;        // file name without extension, e.g. "FROGPOND"
    std::string track_title;  // as the menus show it, e.g. "Froschteich"
    int laps = 5;             // Prefs::m_raceLength
    bool power_ups = true;    // Prefs::m_powerUps: boxes on the track
    bool show_names = true;   // Prefs::m_showNames: the drivers' names next to the cars
    bool show_map = true;     // Prefs::m_showMap: the track map at the bottom right
    bool ambient = true;      // Prefs::m_ambient: the ambient sprites of the track
    int gamma = 50;           // Prefs::m_gamma, the track's GammaOffset comes on top
    bool flip_view = true;    // Prefs::m_flipView: player 1 at the right (half of the screen, else the status text)
    bool fixed_laps = true;   // Race::m_unk0x04 == 1: the race is over after `laps` laps (raceType 0)
    bool game_pad = false;    // Prefs::m_gamePad: an input of a human above 0.1 counts as 1
    bool easy = true;         // difficulty (PlayerFile::difficulty == 0)
    int cup = 0;              // 1 to 8 when kind is Cup, else 0
    int cup_track = 0;        // index of the track inside the cup
    std::string cup_stage;    // CupRules::stage_name: the qualifying or the heat
    bool cup_heats = false;   // Players::m_inHeats: not the qualifying
    bool demo = false;        // Race::m_mode == 4: computer cars only, any key ends it, no results
    std::vector<RacerEntry> entries;
};

// What the race reports per car. Times are in logic ticks of 1/60 s like `View::m_unk0x20` in src/sim/view.h.
struct RacerResult {
    int entry = 0;                    // index into RaceSetup::entries
    int laps_done = 0;                // laps completed, the field is sorted by this first
    std::uint32_t time = 0;           // ticks until the car finished (or the race ended)
    std::vector<std::uint32_t> laps;  // ticks of each completed lap
};

struct RaceResult {
    bool finished = false;  // false when the human left the race
    // Best first: more laps done wins, then the shorter time (CompareViews, 0x0042f060).
    std::vector<RacerResult> order;
};

// Runs one race. The real race lives in engine/sim, the stub below keeps the menu flow testable without it.
class RaceRunner {
public:
    virtual ~RaceRunner() = default;
    virtual RaceResult run(const RaceSetup& setup) = 0;
};

// Returns at once with a plausible result: the human is somewhere in the field, times grow with the place. Same
// setup, same result.
class StubRaceRunner : public RaceRunner {
public:
    RaceResult run(const RaceSetup& setup) override;
};

}  // namespace funk
