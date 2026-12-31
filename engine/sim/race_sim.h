#pragma once
// The race simulation: the track data a vehicle needs, the vehicles and the clock of the race (Vehicles, Race,
// Route and the globals around g_vehicles in src/sim). One RaceSim is one race; nothing in it is global.
#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "audio/sound_command.h"
#include "data/inifile.h"
#include "data/model.h"
#include "flow/cheats.h"
#include "sim/car_type.h"
#include "sim/grid.h"
#include "sim/pickups.h"
#include "sim/random.h"
#include "sim/route.h"
#include "sim/script_vm.h"
#include "sim/track_parts.h"
#include "sim/vehicle.h"
#include "sim/weapons.h"

namespace funk::sim {

constexpr int kDemoMode = 4;  // Race::m_mode of the demo the main menu starts

// Race (src/sim/race.h): what the game ini says about the kind of race
struct RaceRules {
    int mode = 0;  // m_mode, 2 = race against friends, kDemoMode
    int type = 1;  // m_unk0x04, 0 = open end, 1 = laps, 3 = score
    int time = 0;  // m_time
    int laps = 1;  // m_laps
};

// Where the pictures of a vehicle come from (the archives and entries the draw calls name)
struct CarAssets {
    std::string model_archive;  // file name of the archive in the Data folder
    std::string model_entry;
    std::string shadow_entry;     // in the same archive as the model
    std::string texture_archive;  // the archive of the track
    std::string texture_entry;
    std::string shadow_texture_entry;
};

// One car of the field as the menus set it up (the View of a player or an opponent, ShowTrackSelection).
struct SimDriver {
    std::string name;                    // View::m_name; a computer reads its upgrades and AI under this section
    bool human = false;                  // a player; they come before the computer cars, player 1 first
    int type = 0;                        // Vehicle::m_type: 0 buggy, 1 stadium truck, 2 monster truck, 3 baja
    int paint = 1;                       // Vehicle::m_unk0x08
    bool normal = true;                  // Vehicle::m_unk0x0c, false = easy
    std::array<int, 3> levels{0, 0, 0};  // of a human: the profile's levels of the type
    int grid = -1;                       // View::m_number: the place on the grid, -1 the index of the car
};

struct SimOptions {
    std::string game_dir;  // holds RCRacers.ini and Data/
    std::string track = "FROGPOND";
    std::uint32_t seed = 0x00dc046e;  // the state of g_random when the race state 5 starts
    int vehicle_count = 1;            // vehicles, 1 to 4
    // vehicle 0 is a human driver with the car of the profile (View of the first player); the others are computers
    bool human = false;
    int human_type = 0;                        // Vehicle::m_type
    int human_paint = 1;                       // Vehicle::m_unk0x08
    int human_difficulty = 1;                  // Vehicle::m_unk0x0c, 0 = easy
    std::array<int, 3> human_levels{0, 0, 0};  // g_profile.m_levels of the type, raised to the RaceComputer minimum
    std::string human_name = "Player";         // View::m_name
    // the computer driver steers the human car (control 2, as the key Trick2 sets it), with the settings of the AI
    bool autopilot = false;
    int laps = 0;  // laps of the race, 0 = raceLength of [Prefs]
    int mode = 0;  // Race::m_mode: 0 against the computer, 1 a cup, 2 against a friend, kDemoMode
    // the race type (0 fixed laps, Race::m_unk0x04 == 1) and boxes of the option pages; -1: [Prefs] of RCRacers.ini
    int race_type = -1;
    int power_ups = -1;
    int game_pad = -1;  // the GamePad switch of the controls page; -1: [Prefs] of RCRacers.ini
    // false: no vehicle picks up a box (PickupSlot::Collect returns at once). The first traces of the original were
    // recorded with Collect cut out by a breakpoint; they only match with this set.
    bool collect_pickups = true;
    // the field from the menus; when it is empty the fields above describe it (as in the recorded runs: computer cars
    // of the driver "Homer" in buggies)
    std::vector<SimDriver> drivers;
};

class RaceSim {
public:
    // Loads the track archive, its grid, script table and model, the car models and the game ini, then sets up the
    // vehicles like Vehicles::Load. false with the reason in `error`.
    bool load(const SimOptions& options, std::string& error);

    // One logic step: the clock moves on, then Vehicles::OnStep (0x00422df0) runs. The original runs the script
    // (Script::OnFrame) before the vehicles in every step; here it runs at the end of the step before, so that the
    // state after a step is the one the trace of the original records at the start of the next one (the trace is
    // taken inside Vehicles::OnStep, after the script of that step). load() runs the script up to the first step.
    void step();

    // Vehicles::IsOver (0x00423040): every vehicle has finished and the end delay ran out; the race (Race::Update,
    // state 5) then ends.
    bool is_over() const;
    // the vehicles of the humans, player 1 first: whose keys and whose view. They are the first vehicles, wherever they
    // stand on the grid (Vehicle::view_number)
    std::vector<int> players() const;
    // the vehicle of player 1, else 0
    int player() const;
    bool is_demo() const { return race.mode == kDemoMode; }
    // g_camera: the vehicle a demo shows, the next one after every 600 steps (Vehicles::UpdateRanking 0x004228c0)
    int demo_car() const;

    // the track
    Model track_model;
    Grid grid;
    Route route;
    TrackPartList track_parts;
    std::array<CarType, 4> car_types{};
    std::vector<Model> car_models;      // the model of every vehicle, Vehicle::model_index
    std::vector<CarAssets> car_assets;  // for drawing
    std::vector<Model> shadow_models;   // the model of the shadow of each vehicle (empty when there is none)
    IniFile game_ini;
    std::string track_name;
    float max_step_height = 6.0f;  // g_maxStepHeight
    int physics_mode = 1;          // g_prefs.m_physicsMode
    RaceRules race;

    // the pickups and weapons (g_pickups, g_weapons) and the 32 model slots (g_models) they share with the start sign
    // and the pictures of the vehicles
    TrackAssets track_assets;
    std::array<SimModel, 32> models{};
    Pickups pickups;
    WeaponList weapons;
    bool power_ups = true;        // g_prefs.m_powerUps, [Prefs] powerUps
    bool collect_pickups = true;  // see SimOptions
    bool game_pad = false;        // g_prefs.m_gamePad, [Prefs] GamePad
    int add_model();              // VModelList::Add(0): the first free slot, -1 if all 32 are taken
    void remove_model(int slot);  // VModelList::Remove
    // Vehicle::m_picture: the arrow and the messages above the view of a vehicle. It keeps the flag "hidden", only the
    // view of its own vehicle draws it (Vehicles::Prepare 0x00421ac0 sets the flag per view).
    static constexpr std::size_t picture_slot(int vehicle) { return static_cast<std::size_t>(vehicle) + 1; }
    SimModel& picture_of(const Vehicle& v) { return models[picture_slot(v.index)]; }
    const SimModel& picture_of(const Vehicle& v) const { return models[picture_slot(v.index)]; }
    void reset_models();  // what Script::Load does before the start code: the sign and the pictures

    // What happens between two steps in the original, where the frame has more or fewer steps than the clock owes:
    // `draws` runs of WeaponList::Draw (once per view and rendered frame) and Vehicle::OnInput (message 0x1001, once at
    // the start of a frame; it clears the fire flag of the vehicles). step() does both once before the script of the
    // next step, a runner that replays a trace sets them for the step first.
    // `flickers` is the number of random numbers the drawing of the vehicles drew in all of them (Vehicle::OnDraw draws
    // one for each vehicle with the horn on that is in the view), -1 = one for each such vehicle and pass.
    struct Gap {
        int draws = 1;
        bool frame_start = true;
        int flickers = -1;
        std::vector<int> pass_flickers;  // the flicker draws of each pass, if known (then `draws` is its size)
    } gap;
    void begin_frame();            // Vehicle::OnInput of the computer drivers
    void draw_pass(int flickers);  // Vehicles::Draw (the flicker) and WeaponList::Draw of one view

    // the clock (g_raceClock) and the globals of vehicle.cpp
    std::uint32_t frames = 0;
    bool running = false;             // g_running
    bool sign_active = true;          // g_startSign is still there
    int sign_no = -1;                 // g_signNo
    std::uint32_t step_frame = 0;     // g_stepFrame
    std::uint32_t race_time = 0;      // g_raceTime
    int open_end = 0;                 // g_openEnd
    int end_delay = -1;               // g_endDelay
    const Vehicle* leader = nullptr;  // g_leader, the last leader a human player was told about
    Random random;                    // g_random
    Random effect_random;             // g_effectRandom

    Cheats cheats;                  // g_cheats, typed during the race
    std::string message;            // Messages::Show (0x00414dc0): the line over the race
    std::uint32_t message_end = 0;  // the clock at which it goes
    // One entry of WindowInput::keys: a finished cheat word shows its message and asks for its sound.
    void type_cheat(int vk, int ch);

    // The sounds the race asks for (StartSound, UpdateSound and the like of the original), in the order they are asked.
    // Off unless the app plays or records sound; it never changes the state of the race.
    audio::SoundLog sound;

    // EngineSound (src/sim/enginesound.cpp): the state of the engine sound of one vehicle
    struct EngineSound {
        Vec3 position;
        float rpm = 0.0f;  // -1 to 1
        float side_load = 0.0f;
        float push = 0.0f;
    };
    std::array<EngineSound, 4> engine_sounds{};

    std::vector<Vehicle> vehicles;
    Vehicle* current_vehicle = nullptr;  // g_vehicles.m_current, the vehicle whose step runs
    ScriptVm script;                     // the code of the track

    // FrameClock::m_flags: bit n is set when the frame counter is a multiple of n
    bool frame_flag(int n) const { return frames % static_cast<unsigned>(n) == 0; }

    // 0x0040c540 UpdateEngineSound: the engine sound of a vehicle follows the vehicle
    void update_engine_sound(const Vehicle& vehicle);
    // 0x0040c670 UpdateEngineSounds: the two engine loops by the loudest vehicle in view
    void update_engine_sounds();

private:
    void next_start_sign();
    void count_race_time();  // the race clock and the minutes left of an open end race
    void update_ranking();   // 0x004228c0
    void win_at_once();
    void announce_leader();
    void estimate_finish_time(Vehicle& placed) const;
};

}  // namespace funk::sim
