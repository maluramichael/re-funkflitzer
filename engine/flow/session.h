#pragma once
// What the menus know while the program goes from the main menu to a race and back (g_unk0x010dac60 and g_profile in
// the original, src/menus/signin.h).
#include <array>
#include <cstddef>
#include <functional>
#include <random>
#include <string>
#include <vector>

#include "data/controls.h"
#include "data/playerfile.h"
#include "flow/cup.h"
#include "flow/players.h"
#include "flow/prefs.h"
#include "flow/race_setup.h"
#include "flow/tracks.h"
#include "platform/input.h"

namespace funk {

struct Session {
    Session(const std::string& game_dir, const std::string& save_dir)
        : players(game_dir, save_dir),
          tracks(game_dir),
          prefs(Prefs::load(game_dir, save_dir)),
          game_dir(game_dir),
          save_dir(save_dir),
          game_ini(read_game_ini(game_dir)),
          bindings{load_player_controls(game_dir, save_dir, 1), load_player_controls(game_dir, save_dir, 2)} {}

    PlayerBook players;
    TrackList tracks;
    Prefs prefs;
    std::string game_dir;
    std::string save_dir;                     // where players and preferences are written, empty: nowhere
    IniFile game_ini;                         // RCRacers.ini: the tracks of the cups, lap times of the computer
    std::array<ControlBindings, 2> bindings;  // of player 1 and 2, what the controls page changes
    bool original = false;                    // original mode: the menus leave out what the engine adds
    bool demo_allowed = true;                 // false in unattended runs: the main menu starts no demo race
    std::function<bool(int)> key_down;        // whether a virtual key is held, set by the window; none: no key
    // ControlMap::GetValue (0x0044f980): how far player 1 or 2 (0 or 1) holds a control, 0 to 1; set by the window,
    // none: nothing is held
    std::function<float(std::size_t, DriveControl)> control_value;
    // Joystick1 (0) to Joystick4 as they are now, set by the window; none: no joystick
    std::function<JoystickState(int)> joystick;
    bool joystick_present(int index) const { return joystick && joystick(index).present; }
    std::mt19937 random{std::random_device{}()};  // the grid and the computer cars; tests seed it
    CupRules cup() { return CupRules(game_ini, random); }
    int cup_kind = 0x6a7;              // g_trackKind: the button of the cup kind chosen last
    bool play_intro_film = false;      // the logos ran without a skip: Intro.avi comes before the main menu
    std::string delete_name;           // g_selectedName: the player delete_player.tbi asks about
    int cup_stage = 0;                 // the list heat_results.tbi shows: 0 qualifying, 1 heats, 2 the end of the cup
    int mode = 0;                      // 0 against the computer, 1 circuit, 2 against a friend, 4 the attract mode
    int human_count = 1;               // m_players: the humans of the race
    int binding_player = 0;            // g_bindingPlayer: 0 or 1, the player the controls and tuning pages show
    int player = 1;                    // m_player: the seat that is choosing, from 1
    std::vector<PlayerFile> profiles;  // by seat - 1
    RaceSetup race;                    // filled in by the menus, run by the race
    RaceResult result;                 // of the last race

    PlayerFile& profile(int seat) {
        if (profiles.size() < static_cast<std::size_t>(seat)) profiles.resize(static_cast<std::size_t>(seat));
        return profiles[static_cast<std::size_t>(seat - 1)];
    }
};

}  // namespace funk
