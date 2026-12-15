#include "sim/race_sim.h"

#include <cstdio>
#include <fstream>
#include <iterator>

#include "data/bitmap.h"
#include "data/grid.h"
#include "data/resblock.h"
#include "data/script.h"

namespace funk::sim {

namespace {

bool read_whole_file(const std::string& path, std::vector<std::uint8_t>& bytes) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    bytes.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    return true;
}

}  // namespace

// Vehicles::Load (0x004210b0) for computer vehicles, Race::Start (0x00413800) for the rules. The race starts in the
// state the original has at the start of race state 5: the clock shows the frame before the first step of the sign.
bool RaceSim::load(const SimOptions& options, std::string& error) {
    track_name = options.track;
    const std::string data_dir = options.game_dir + "/Data";

    std::vector<std::uint8_t> ini_bytes;
    if (!read_whole_file(options.game_dir + "/RCRacers.ini", ini_bytes)) {
        error = "cannot read " + options.game_dir + "/RCRacers.ini";
        return false;
    }
    if (!game_ini.parse(Blob{ini_bytes.data(), ini_bytes.size()}, error)) return false;

    ResBlock track_block;
    if (!track_block.load(data_dir + "/" + track_name + ".rbx")) {
        error = track_block.error();
        return false;
    }
    if (!read_model(track_block.find("track.mod"), track_model, error)) {
        error = track_name + ": track.mod: " + error;
        return false;
    }
    TrackGrid raw_grid;
    if (!read_grid(track_block.find("track.grd"), raw_grid, error)) {
        error = track_name + ": track.grd: " + error;
        return false;
    }
    grid = Grid(std::move(raw_grid));

    std::vector<std::uint8_t> script_bytes;
    if (!read_whole_file(data_dir + "/" + track_name + ".cs", script_bytes)) {
        error = "cannot read " + data_dir + "/" + track_name + ".cs";
        return false;
    }
    ScriptData script;
    if (!read_script(Blob{script_bytes.data(), script_bytes.size()}, script, error)) {
        error = track_name + ".cs: " + error;
        return false;
    }
    track_parts.load(script);

    physics_mode = game_ini.get_int("Prefs", "physicsMode", 1);
    race.mode = 0;
    race.type = game_ini.get_int("Prefs", "raceType", 0) ? 0 : 1;
    race.laps = game_ini.get_int("Prefs", "raceLength", 1);
    race.time = race.laps * 3600;

    route.load(game_ini, track_name, track_model, race.type);
    car_types = init_car_types(game_ini, grid.scale(), race.mode);

    ResBlock main_block;
    if (!main_block.load(data_dir + "/main.rbx")) {
        error = main_block.error();
        return false;
    }

    random = Random(options.seed);
    effect_random = Random();
    frames = 367;  // the first step runs at frame 368
    running = false;
    sign_active = true;
    sign_no = -1;
    step_frame = 368;
    race_time = 0;
    open_end = race.time;
    end_delay = -1;

    // the splash of the water, its frames are what Billboard::Next counts
    int splash_count = 0;
    const Blob splash = track_block.find("splash.bmx");
    if (splash) splash_count = frame_count(splash);

    const int count = options.vehicle_count < 1 ? 1 : (options.vehicle_count > 4 ? 4 : options.vehicle_count);
    vehicles.assign(static_cast<std::size_t>(count), Vehicle{});
    car_models.assign(static_cast<std::size_t>(count), Model{});
    car_assets.assign(static_cast<std::size_t>(count), CarAssets{});

    for (int i = 0; i < count; i++) {
        Vehicle& v = vehicles[static_cast<std::size_t>(i)];
        v.sim = this;
        v.index = i;
        v.type = 0;
        v.unk0x08 = 1;
        v.unk0x0c = 1;
        v.view_number = i;
        v.view_flags = 2;
        for (int& level : v.levels) level = 4;

        // Vehicle::Setup looks for the model of the paint first and then for the one of the type
        const std::string base = car_types[static_cast<std::size_t>(v.type & 3)].name;
        const std::string paint(1, static_cast<char>(v.unk0x08 + 0x40));
        CarAssets& assets = car_assets[static_cast<std::size_t>(i)];
        Blob model;
        for (const std::string& name : {base + paint + ".mod", base + ".mod"}) {
            for (int from_track = 0; from_track < 2 && !model; from_track++) {
                model = (from_track ? track_block : main_block).find(name);
                if (model) {
                    assets.model_archive = from_track ? track_name + ".rbx" : "main.rbx";
                    assets.model_entry = name;
                }
            }
            if (model) break;
        }
        assets.shadow_entry = base + "_.mod";
        assets.texture_archive = track_name + ".rbx";
        assets.texture_entry = base + paint + ".bmx";
        assets.shadow_texture_entry = "sh" + std::to_string((v.type & 3) + 1) + "_" + paint + "_.bmx";
        if (!read_model(model, car_models[static_cast<std::size_t>(i)], error)) {
            error = base + ".mod: " + error;
            return false;
        }
        v.model_index = i;
        if (i == 0) {
            std::string ignored;
            read_model(main_block.find(base + "_.mod"), shadow_model, ignored);
        }
        v.setup();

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

        v.control = 2;
        v.load_ai(game_ini);
        // LoadUpgrades and the settings of the driver, the section of the first computer driver
        const char* name = "Homer";
        v.levels[0] = game_ini.get_int(name, "Tires", 4);
        v.levels[1] = game_ini.get_int(name, "Shocks", 4);
        v.levels[2] = game_ini.get_int(name, "Motor", 4);
        for (int& level : v.levels) level = level < 0 ? 0 : (level > 4 ? 4 : level);
        v.ai_delay = game_ini.get_int(name, "AIDelay", 0);
        v.ai_throttle = game_ini.get_float(name, "AIThrottle", 1.0f);
    }
    return true;
}

// 0x00422df0 Vehicles::OnStep (race state 5)
void RaceSim::step() {
    frames++;

    for (Vehicle& v : vehicles) {
        if ((v.unk0x134 & 2) != 2) v.on_step();
    }

    if (sign_active) {
        if (frames >= step_frame) {
            sign_no++;
            if (sign_no >= 4) {
                sign_active = false;
            } else if (sign_no <= 0) {
                step_frame = frames + 90;
            } else {
                step_frame = frames + 90;
                if (sign_no == 3) running = true;
            }
        }
    }

    if (running) {
        race_time++;
        if (open_end > 0) open_end--;
    }

    update_ranking();
}

// 0x004228c0 Vehicles::UpdateRanking
void RaceSim::update_ranking() {
    if (race.type == 3 && !open_end) {
        end_delay = 0;
    } else if (end_delay > 0) {
        end_delay--;
    }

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
        order[k]->rank = rank;
        rank++;
        // the end delay of a computer vehicle (the estimate of its finish time) only runs out in a race that is
        // over; end_delay stays -1 without a human vehicle
    }
}

}  // namespace funk::sim
