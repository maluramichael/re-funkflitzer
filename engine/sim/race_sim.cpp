#include "sim/race_sim.h"
#include "re/ci_path.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>

#include "data/bitmap.h"
#include "data/grid.h"
#include "data/resblock.h"
#include "data/script.h"
#include "sim/x87.h"

namespace funk::sim {

namespace {

constexpr std::uint32_t kLoadFrame = 367;  // the clock after load(), the first step runs at frame 368

bool read_whole_file(const std::string& path, std::vector<std::uint8_t>& bytes) {
    std::ifstream in(re::ci_path(path), std::ios::binary);
    if (!in) return false;
    bytes.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    return true;
}

bool read_game_ini(const std::string& game_dir, IniFile& ini, std::string& error) {
    std::vector<std::uint8_t> bytes;
    if (!read_whole_file(game_dir + "/RCRacers.ini", bytes)) {
        error = "cannot read " + game_dir + "/RCRacers.ini";
        return false;
    }
    return ini.parse(Blob{bytes.data(), bytes.size()}, error);
}

// the archive of the track with its model and grid
bool read_track(RaceSim& sim, const std::string& data_dir, ResBlock& block, std::string& error) {
    const std::string& name = sim.track_name;
    if (!block.load(data_dir + "/" + name + ".rbx")) {
        error = block.error();
        return false;
    }
    if (!read_model(block.find("track.mod"), sim.track_model, error)) {
        error = name + ": track.mod: " + error;
        return false;
    }
    TrackGrid raw_grid;
    if (!read_grid(block.find("track.grd"), raw_grid, error)) {
        error = name + ": track.grd: " + error;
        return false;
    }
    sim.grid = Grid(std::move(raw_grid));
    return true;
}

// the script of the track
bool read_track_script(const std::string& name, const std::string& data_dir, ScriptData& script, std::string& error) {
    std::vector<std::uint8_t> script_bytes;
    if (!read_whole_file(data_dir + "/" + name + ".cs", script_bytes)) {
        error = "cannot read " + data_dir + "/" + name + ".cs";
        return false;
    }
    if (!read_script(Blob{script_bytes.data(), script_bytes.size()}, script, error)) {
        error = name + ".cs: " + error;
        return false;
    }
    return true;
}

// the boxes of the option pages, or [Prefs] of RCRacers.ini
void set_rules(RaceSim& sim, const SimOptions& options) {
    const IniFile& ini = sim.game_ini;
    sim.power_ups = (options.power_ups >= 0 ? options.power_ups : ini.get_int("Prefs", "powerUps", 1)) != 0;
    sim.collect_pickups = options.collect_pickups;
    sim.game_pad = (options.game_pad >= 0 ? options.game_pad : ini.get_int("Prefs", "GamePad", 0)) != 0;
    sim.physics_mode = ini.get_int("Prefs", "physicsMode", 1);
    RaceRules& race = sim.race;
    race.mode = options.mode;
    race.type = (options.race_type >= 0 ? options.race_type : ini.get_int("Prefs", "raceType", 0)) ? 0 : 1;
    race.laps = options.laps > 0 ? options.laps : ini.get_int("Prefs", "raceLength", 1);
    race.time =
        static_cast<int>(static_cast<std::uint32_t>(race.laps) * 3600u);  // any number can stand in the settings
}

// the flicker draws of one draw pass between two steps, -1 if they are not known
int flickers_of_pass(const RaceSim::Gap& gap, int pass) {
    int flickers = -1;
    if (gap.flickers >= 0 && gap.draws > 0)
        flickers = gap.flickers / gap.draws + (pass == 0 ? gap.flickers % gap.draws : 0);
    if (gap.pass_flickers.size() == static_cast<std::size_t>(gap.draws))
        flickers = gap.pass_flickers[static_cast<std::size_t>(pass)];
    return flickers;
}

// the field: from the menus, or as in the recorded runs
std::vector<SimDriver> field_of(const SimOptions& options) {
    std::vector<SimDriver> field = options.drivers;
    if (field.empty()) {
        const int n = options.vehicle_count < 1 ? 1 : (options.vehicle_count > 4 ? 4 : options.vehicle_count);
        for (int i = 0; i < n; i++) {
            SimDriver d;
            d.name = "Homer";
            if (options.human && i == 0) {
                d.human = true;
                d.name = options.human_name;
                d.type = options.human_type;
                d.paint = options.human_paint;
                d.normal = options.human_difficulty != 0;
                d.levels = options.human_levels;
            }
            field.push_back(d);
        }
    }
    if (field.size() > 4) field.resize(4);
    return field;
}

int clamp_level(int level) {
    return level < 0 ? 0 : (level > 4 ? 4 : level);
}

void place_driver(RaceSim& sim, Vehicle& v, int index, const SimDriver& driver) {
    v.sim = &sim;
    v.index = index;
    v.type = driver.type & 3;
    v.unk0x08 = driver.paint;
    v.unk0x0c = driver.normal ? 1 : 0;
    v.view_number = driver.grid < 0 ? index : driver.grid;
    v.view_name = driver.name;
    v.view_flags = driver.human ? 0 : 2;
    for (int& level : v.levels) level = 4;
    if (!driver.human) return;
    // race mode 0: the levels of the profile, at least the minimum of RaceComputer, then clamped to 0..4
    const IniFile& ini = sim.game_ini;
    const int minimum[3] = {ini.get_int("RaceComputer", "MinTires", 2), ini.get_int("RaceComputer", "MinShocks", 2),
                            ini.get_int("RaceComputer", "MinMotor", 2)};
    for (int k = 0; k < 3; k++) {
        int level = driver.levels[static_cast<std::size_t>(k)];
        if (sim.race.mode == 0 && level < minimum[k]) level = minimum[k];
        v.levels[k] = clamp_level(level);
    }
}

struct CarArchives {
    const ResBlock& track;
    const ResBlock& main;
    const std::string& track_name;
};

// Vehicle::Setup looks for the model of the paint first and then for the one of the type
Blob find_car_model(const std::string& base, const std::string& paint, const CarArchives& archives, CarAssets& assets) {
    Blob model;
    for (const std::string& name : {base + paint + ".mod", base + ".mod"}) {
        for (int from_track = 0; from_track < 2 && !model; from_track++) {
            model = (from_track ? archives.track : archives.main).find(name);
            if (model) {
                assets.model_archive = from_track ? archives.track_name + ".rbx" : "main.rbx";
                assets.model_entry = name;
            }
        }
        if (model) break;
    }
    return model;
}

bool load_car(RaceSim& sim, Vehicle& v, const CarArchives& archives, std::string& error) {
    const std::size_t i = static_cast<std::size_t>(v.index);
    const std::string base = sim.car_types[static_cast<std::size_t>(v.type & 3)].name;
    const std::string paint(1, static_cast<char>(v.unk0x08 + 0x40));
    CarAssets& assets = sim.car_assets[i];
    const Blob model = find_car_model(base, paint, archives, assets);
    assets.shadow_entry = base + "_.mod";
    assets.texture_archive = sim.track_name + ".rbx";
    // a computer car has a lettered paint, a human one the numbered paint of the profile
    const std::string paint_name = v.is_human() ? std::to_string(v.unk0x08) : paint;
    assets.texture_entry = base + paint_name + ".bmx";
    assets.shadow_texture_entry = "sh" + std::to_string((v.type & 3) + 1) + "_" + paint_name + "_.bmx";
    if (!read_model(model, sim.car_models[i], error)) {
        error = base + ".mod: " + error;
        return false;
    }
    v.model_index = v.index;
    std::string ignored;
    read_model(archives.main.find(base + "_.mod"), sim.shadow_models[i], ignored);
    return true;
}

void start_on_grid(Vehicle& v, int splash_count) {
    v.unk0x134 = 0;
    v.waypoint = 0;
    v.previous_waypoint = 0;
    v.lap = 0;
    v.score = 0;
    v.progress = 0;
    v.rank = 0;
    v.previous_rank = 0;
    v.rank_frame = 0;
    v.progress_frame = 0;
    v.drive_frame = 0;
    v.splash_frames = splash_count;
}

// LoadUpgrades (0x0041d4b0) and the settings of the driver under its name, the easy ones for an easy race; the
// autopilot keeps the car of the profile and drives with the settings of the driver "Homer"
void load_driver_settings(Vehicle& v, const IniFile& ini, bool human) {
    const std::string name = human ? std::string("Homer") : v.view_name;
    const std::string easy = v.unk0x0c ? "" : "Easy";
    if (!human) {
        v.levels[0] = ini.get_int(name, easy + "Tires", 4);
        v.levels[1] = ini.get_int(name, easy + "Shocks", 4);
        v.levels[2] = ini.get_int(name, easy + "Motor", 4);
        for (int& level : v.levels) level = clamp_level(level);
    }
    v.ai_delay = ini.get_int(name, easy + "AIDelay", 0);
    v.ai_throttle = ini.get_float(name, easy + "AIThrottle", 1.0f);
}

bool load_script(RaceSim& sim, const ScriptData& data, const ResBlock& track_block, std::string& error) {
    if (sim.script.load(sim, data, track_block, error)) return true;
    error = sim.track_name + ".cs: " + error;
    return false;
}

// Script::Load runs the start code of the track, and the script runs from the first frame of the race (368) on, after
// the vehicles of the frame before: the recorded state of a frame already holds the script of that frame, so a step
// here is the vehicles of frame n and then the script of frame n + 1. The start code uses random numbers too, and the
// seed is the state the original had after it: a first load counts its draws, the random state goes back by as many
// steps, and the second load draws the same numbers as the original. What the start code changed on the parts and
// vehicles is undone in between.
bool run_start_code(RaceSim& sim, const ScriptData& data, const ResBlock& track_block, std::string& error) {
    const std::uint32_t seed_state = sim.random.state;
    const std::vector<TrackPart> parts_before = sim.track_parts.parts;
    const std::vector<Vehicle> vehicles_before = sim.vehicles;
    sim.reset_models();
    if (!load_script(sim, data, track_block, error)) return false;
    Random counter(seed_state);
    int draws = 0;
    while (counter.state != sim.random.state && draws < 1000000) {
        counter.step();
        draws++;
    }
    if (draws > 0 && draws < 1000000) {
        sim.track_parts.parts = parts_before;
        sim.vehicles = vehicles_before;
        sim.reset_models();
        sim.random.state = seed_state;
        for (int i = 0; i < draws; i++) sim.random.state = Random::back(sim.random.state);
        if (!load_script(sim, data, track_block, error)) return false;
    }
    sim.script.run_frame(sim.frames + 1);
    sim.random.state = seed_state;
    sim.sound.commands.clear();  // what the start code asked for is not heard, the race starts later
    sim.engine_sounds = {};
    return true;
}

}  // namespace

// Vehicles::Load (0x004210b0) for computer vehicles, Race::Start (0x00413800) for the rules. The race starts in the
// state the original has at the start of race state 5: the clock shows the frame before the first step of the sign.
bool RaceSim::load(const SimOptions& options, std::string& error) {
    cheats = {};  // Vehicles::Load clears them (0x00427b60)
    message.clear();
    track_name = options.track;
    const std::string data_dir = options.game_dir + "/Data";

    if (!read_game_ini(options.game_dir, game_ini, error)) return false;
    ResBlock track_block;
    ScriptData script_data;
    if (!read_track(*this, data_dir, track_block, error)) return false;
    if (!read_track_script(track_name, data_dir, script_data, error)) return false;
    track_parts.load(script_data);

    track_assets.load(track_block);
    set_rules(*this, options);
    route.load(game_ini, track_name, track_model, race.type);
    car_types = init_car_types(game_ini, grid.scale(), race.mode);

    ResBlock main_block;
    if (!main_block.load(data_dir + "/main.rbx")) {
        error = main_block.error();
        return false;
    }

    random = Random(options.seed);
    effect_random = Random();
    frames = kLoadFrame;
    running = false;
    sign_active = true;
    sign_no = -1;
    step_frame = 368;
    race_time = 0;
    open_end = race.time;
    end_delay = -1;

    // the splash of the water, its frames are what Billboard::Next counts
    const Blob splash = track_block.find("splash.bmx");
    const int splash_count = splash ? frame_count(splash) : 0;

    const std::vector<SimDriver> field = field_of(options);
    const std::size_t count = field.size();
    vehicles.assign(count, Vehicle{});
    car_models.assign(count, Model{});
    car_assets.assign(count, CarAssets{});
    shadow_models.assign(count, Model{});

    const CarArchives archives{track_block, main_block, track_name};
    for (std::size_t i = 0; i < count; i++) {
        const SimDriver& driver = field[i];
        Vehicle& v = vehicles[i];
        place_driver(*this, v, static_cast<int>(i), driver);
        if (!load_car(*this, v, archives, error)) return false;
        v.setup();
        start_on_grid(v, splash_count);
        if (driver.human && !options.autopilot) {
            v.control = 0;  // throttle and wheel; 1 (Trick1) steers by screen direction, which this port does not do
            continue;
        }
        v.control = 2;
        v.load_ai(game_ini);
        load_driver_settings(v, game_ini, driver.human);
    }
    return run_start_code(*this, script_data, track_block, error);
}

// 0x00422df0 Vehicles::OnStep (race state 5)
void RaceSim::step() {
    frames++;
    pickups.update(*this);

    for (Vehicle& v : vehicles) {
        if ((v.unk0x134 & 2) != 2) {
            current_vehicle = &v;
            v.on_step();
            current_vehicle = nullptr;
        }
    }

    // the next sign comes after 90 frames, and not before the announcer has said the line of this one
    if (sign_active && frames >= step_frame && (!sound.announcer_done || sound.announcer_done())) next_start_sign();
    if (running) count_race_time();

    update_ranking();

    // the end of the frame (WeaponList::Draw) and the start of the next one (Vehicle::OnInput) come before its script
    for (int i = 0; i < gap.draws; i++) draw_pass(flickers_of_pass(gap, i));
    if (gap.frame_start) begin_frame();
    script.run_frame(frames + 1);
    update_engine_sounds();
}

void RaceSim::next_start_sign() {
    static constexpr int kStartSounds[3] = {0xc81, 0xc82, 0xc83};
    sign_no++;
    if (sign_no >= 4) {
        sign_active = false;
        remove_model(0);  // g_models.Remove(g_startSign)
    } else if (sign_no <= 0) {
        sound.start(0xc84);
        step_frame = frames + 90;
    } else {
        sound.start(kStartSounds[sign_no - 1]);
        step_frame = frames + 90;
        if (sign_no == 3) {
            running = true;
            sound.start(0xbba);
        }
    }
}

void RaceSim::count_race_time() {
    race_time++;
    if (open_end <= 0) return;
    open_end--;
    if (race.type != 0) return;
    if (open_end == 0) sound.start(0xbbb);
    if (open_end > 0 && open_end % 3600 == 0) {
        // the minutes left of an open end race
        static constexpr int kMinuteSounds[4][2] = {{0xc96, 0xc97}, {0xc94, 0xc95}, {0xc92, 0xc93}, {0xc90, 0xc91}};
        const int minutes = open_end / 3600;
        if ((minutes == race.time / 10800 || minutes == race.time / 7200) && minutes >= 1 && minutes <= 4) {
            sound.start(kMinuteSounds[minutes - 1][random.step() & 1]);
        }
    }
}

// VModelList::Add(0)
int RaceSim::add_model() {
    for (std::size_t i = 0; i < models.size(); i++) {
        if (!models[i].used) {
            models[i] = SimModel{};
            models[i].used = true;
            models[i].flags = 1;
            return static_cast<int>(i);
        }
    }
    return -1;
}

void RaceSim::remove_model(int slot) {
    if (slot >= 0 && static_cast<std::size_t>(slot) < models.size())
        models[static_cast<std::size_t>(slot)] = SimModel{};
}

// Script::Load resets the models and the pickups, then Vehicles::Load takes the slot of the start sign and one for the
// picture of each vehicle; the start code of the script adds the boxes after them
void RaceSim::reset_models() {
    for (SimModel& m : models) m = SimModel{};
    pickups = Pickups{};
    weapons = WeaponList{};
    add_model();  // g_startSign
    for (std::size_t i = 0; i < vehicles.size(); i++) {
        SimModel& picture = models[static_cast<std::size_t>(add_model())];
        picture.flags |= 0xe;
        picture.transparent_parts = ~0u;
    }
}

// Vehicle::OnInput: the fire flag of the computer drivers ends with the frame; a human clears it in on_input
void RaceSim::begin_frame() {
    for (Vehicle& v : vehicles) {
        if ((v.unk0x134 & 2) != 2 && v.control == 2) v.unk0x134 &= ~0x10;
    }
}

void RaceSim::draw_pass(int flickers) {
    // Vehicle::OnDraw: a vehicle with the horn on (the bubble) flickers, the coin is a random number. Whether a vehicle
    // is in the view (bit 0 of its flags, set by Vehicles::Prepare from the camera) is not simulated: all are.
    if (flickers < 0) {
        flickers = 0;
        for (const Vehicle& v : vehicles) {
            if ((v.unk0x134 & 2) != 2 && (v.unk0x134 & 0x20) == 0x20) flickers++;
        }
    }
    for (int i = 0; i < flickers; i++) random.step();
    weapons.draw(*this);
}

// Vehicles::IsOver: AllStopped, no end delay left (the start sound has long been played)
std::vector<int> RaceSim::players() const {
    std::vector<int> humans;
    for (const Vehicle& v : vehicles) {
        if (v.is_human()) humans.push_back(v.index);
    }
    return humans;
}

int RaceSim::player() const {
    const std::vector<int> humans = players();
    return humans.empty() ? 0 : humans.front();
}

int RaceSim::demo_car() const {
    constexpr std::uint32_t kStepsPerCar = 600;  // g_cameraTime
    return static_cast<int>((frames - kLoadFrame) / kStepsPerCar % vehicles.size());
}

bool RaceSim::is_over() const {
    for (const Vehicle& v : vehicles) {
        if (!v.is_finished()) return false;
    }
    return end_delay == 0;
}

// 0x004228c0 Vehicles::UpdateRanking
void RaceSim::update_ranking() {
    if (race.type == 3 && !open_end) {
        end_delay = 0;
    } else if (end_delay > 0) {
        end_delay--;
    }

    if (cheats.win) win_at_once();

    bool taken[6] = {false, false, false, false, false, false};
    Vehicle* order[4] = {nullptr, nullptr, nullptr, nullptr};
    std::size_t sorted = 0;

    for (Vehicle& v : vehicles) {
        if (v.is_finished()) {
            if (v.rank < 6) taken[v.rank] = true;
        } else {
            if (race.type == 3) {
                v.progress = static_cast<float>(v.score);
            } else {
                v.update_progress();
            }

            std::size_t k;
            for (k = 0; k < sorted; k++) {
                if (v.progress > order[k]->progress) {
                    for (std::size_t j = sorted; j > k; j--) order[j] = order[j - 1];
                    break;
                }
            }
            order[k] = &v;
            sorted++;
        }
    }

    unsigned rank = 1;
    for (std::size_t k = 0; k < sorted; k++) {
        while (rank < 5 && taken[rank]) rank++;
        Vehicle& placed = *order[k];
        placed.rank = rank;
        rank++;

        // the end delay ran out: a computer vehicle still on the course finishes with an estimate of its time
        if (!end_delay && placed.is_computer() && !placed.is_finished()) {
            placed.finish();
            if (route.count > 1) estimate_finish_time(placed);
        }
    }

    announce_leader();
}

// WIN in Vehicles::UpdateRanking: player 1 wins the running race, unless a car has finished already
void RaceSim::win_at_once() {
    Vehicle& first = vehicles[static_cast<std::size_t>(player())];
    if (!may_cheat(first.view_name)) return;
    cheats.win = false;
    const bool done = std::any_of(vehicles.begin(), vehicles.end(), [](const Vehicle& v) { return v.is_finished(); });
    if (done || !running) return;
    first.rank = 1;
    first.finish();
    end_delay = 0;
}

void RaceSim::type_cheat(int vk, int ch) {
    Cheats::Toggle toggle = cheats.key(vk, ch);
    if (toggle.message.empty()) return;
    message = std::move(toggle.message);
    message_end = frames + 180;  // Messages::Show(text, 180)
    sound.start(toggle.sound);
}

// the end of Vehicles::UpdateRanking: one second after a human has taken the lead the announcer says so, but not when
// its rank had changed in the three seconds before
void RaceSim::announce_leader() {
    static constexpr int kLeaderSounds[2] = {0xce6, 0xce7};
    constexpr int kTookLead = 0x200;
    for (Vehicle& v : vehicles) {
        if (!v.is_human()) continue;
        if (v.rank != v.previous_rank) {
            const bool took_lead = v.rank == 1 && v.rank_frame && frames > v.rank_frame + 180;
            v.unk0x134 = took_lead ? v.unk0x134 | kTookLead : v.unk0x134 & ~kTookLead;
            v.previous_rank = v.rank;
            v.rank_frame = frames;
        } else if ((v.unk0x134 & kTookLead) && frames == v.rank_frame + 60) {
            sound.start(kLeaderSounds[random.step() & 1]);
        }
    }
}

// the estimate in Vehicles::UpdateRanking, after the machine code: the length of a leg is summed from the differences
// in the register, the rest of the current leg is compared with a length from the stored x difference
void RaceSim::estimate_finish_time(Vehicle& placed) const {
    float total = 0.0f;
    float left = 0.0f;
    for (int point = placed.lap > 0 ? route.loop : 0; point < route.count; point++) {
        const Vec3 from = route.get_point(point, 0.0f);
        const int next = point + 1 >= route.count ? route.loop : point + 1;
        const Vec3 to = route.get_point(next, 0.0f);
        const double dy = static_cast<double>(to.y) - from.y;
        const double dx = static_cast<double>(to.x) - from.x;
        const float dx_stored = static_cast<float>(dx);
        total = static_cast<float>(std::sqrt(dx * dx + dy * dy) + total);
        const double length = std::sqrt(static_cast<double>(dx_stored) * dx_stored + dy * dy);
        if (point == placed.waypoint - 1) {
            const double rest_y = static_cast<double>(to.y) - placed.position.y;
            const double rest_x = static_cast<double>(to.x) - placed.position.x;
            left = static_cast<float>(std::sqrt(rest_x * rest_x + rest_y * rest_y));
            if (!(left < length)) {
                left = static_cast<float>(length);
            } else if (left <= 0.0f) {
                left = 0.0f;
            }
        } else if (point >= placed.waypoint) {
            left = static_cast<float>(length + left);
        }
    }

    double progress = 1.0f - static_cast<double>(left) / total;
    if (progress >= 1.0f) {
        progress = 1.0f;
    } else if (progress <= 0.0f) {
        progress = 0.0f;
    }
    const double laps = progress + static_cast<int>(placed.lap);
    if (laps > 0.0f) {
        placed.view_laps = race.type == 0 ? placed.lap + 1 : static_cast<unsigned>(race.laps);
        const std::uint64_t time = static_cast<std::uint64_t>(placed.view_laps) * race_time;
        placed.view_time = x87::ftol(static_cast<double>(static_cast<std::uint32_t>(time)) / laps);
    }
}

}  // namespace funk::sim
