#include "sim/resync.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <istream>
#include <map>
#include <ostream>
#include <sstream>
#include <string>
#include <vector>

#include "sim/sim_dump.h"

namespace funk::sim {

namespace {

struct Record {
    unsigned label = 0;
    int running = 0;
    unsigned race_time = 0;
    std::uint32_t random = 0;
    unsigned draws = 0;  // cumulative runs of WeaponList::Draw and Vehicle::OnInput up to this step (0 = not recorded)
    unsigned inputs = 0;
    unsigned flickers = 0;
    bool has_flickers = false;
    std::vector<int> passes;  // flicker draws before each WeaponList::Draw until the next step, if recorded
    bool has_passes = false;
    bool has_frames = false;
    std::vector<std::uint32_t> pickups;  // 0x7a dwords of g_pickups, empty = not recorded
    struct WeaponRecord {
        std::size_t index = 0;
        std::vector<std::uint32_t> words;  // 0x67 dwords of the Weapon, then the 22 of its VModel
    };
    std::vector<WeaponRecord> weapons;
    std::vector<VehicleWords> raw;
    std::vector<bool> has_raw;
};

bool parse_raw(const std::string& text, VehicleWords& words) {
    if (text.size() < kVehicleWords * 8) return false;
    for (std::size_t k = 0; k < kVehicleWords; k++) {
        unsigned long v = 0;
        for (std::size_t c = 0; c < 8; c++) {
            const char ch = text[k * 8 + c];
            unsigned d;
            if (ch >= '0' && ch <= '9') {
                d = static_cast<unsigned>(ch - '0');
            } else if (ch >= 'a' && ch <= 'f') {
                d = static_cast<unsigned>(ch - 'a' + 10);
            } else {
                return false;
            }
            v = v * 16 + d;
        }
        words[k] = static_cast<std::uint32_t>(v);
    }
    return true;
}

float real(std::uint32_t u) {
    float v;
    std::memcpy(&v, &u, sizeof v);
    return v;
}

struct Injection {
    std::size_t step, vehicle;
    int type;
};

struct FieldStat {
    std::size_t steps = 0;
    unsigned first = 0;
    double worst = 0;
    unsigned worst_at = 0;
};

using Stats = std::map<std::string, FieldStat>;

// the hex of a dump line as dwords
std::vector<std::uint32_t> parse_words(const std::string& text) {
    std::vector<std::uint32_t> words;
    for (std::size_t at = 0; at + 8 <= text.size(); at += 8) {
        words.push_back(static_cast<std::uint32_t>(std::stoul(text.substr(at, 8), nullptr, 16)));
    }
    return words;
}

constexpr std::uint32_t kFirstModel = 0x10d1e78;  // g_models, VModel is 0x58 bytes
constexpr std::uint32_t kFirstVehicle = 0x10d7db8;
constexpr std::size_t kPickupWords = 0x7a;
constexpr std::size_t kWeaponWords = 0x67;

int model_slot(std::uint32_t pointer) {
    if (pointer < kFirstModel || pointer >= kFirstModel + 32 * 0x58) return -1;
    return static_cast<int>((pointer - kFirstModel) / 0x58);
}

// the files a weapon of that type and state has loaded (the original keeps pointers, the engine the names)
void restore_model(RaceSim& sim, SimModel& m, int type, int state) {
    switch (type) {
        case 1:
            m.load(sim.track_assets, "turboX", "turbo1X", "turbo2X");
            break;
        case 2:
            if (state == 1) {
                m.load(sim.track_assets, "ROCKETX", nullptr, nullptr);
            } else {
                m.load(sim.track_assets, "boomX", "boomX", "boomX_");
            }
            break;
        case 3:
            if (state >= 5) {
                m.load(sim.track_assets, "boomX", "boomX", "boomX_");
            } else {
                m.load(sim.track_assets, "BOMBX", nullptr, nullptr);
            }
            break;
        case 4:
            m.load(sim.track_assets, "splashX", nullptr, nullptr);
            break;
        default:
            break;
    }
}

// the last entry of the record for that weapon slot
const Record::WeaponRecord* find_weapon(const Record& record, std::size_t index) {
    const Record::WeaponRecord* found = nullptr;
    for (const Record::WeaponRecord& entry : record.weapons) {
        if (entry.index == index) found = &entry;
    }
    return found;
}

// the pickups and the weapons of a record become the state of the engine (the single-step run)
void load_pickups_and_weapons(RaceSim& sim, const Record& record) {
    const std::vector<std::uint32_t>& pickups = record.pickups;
    if (pickups.size() >= kPickupWords) {
        for (std::size_t i = 0; i < sim.pickups.items.size(); i++) {
            Pickup& p = sim.pickups.items[i];
            p.type = static_cast<int>(pickups[i * 6]);
            p.time = static_cast<int>(pickups[i * 6 + 1]);
            std::memcpy(&p.position.x, &pickups[i * 6 + 2], 4);
            std::memcpy(&p.position.y, &pickups[i * 6 + 3], 4);
            std::memcpy(&p.position.z, &pickups[i * 6 + 4], 4);
        }
        sim.pickups.frame = static_cast<int>(pickups[0x1e0 / 4]);
        sim.pickups.next_frame = pickups[0x1e4 / 4];
    }
    if (pickups.size() < kPickupWords) return;  // the weapons are dumped with the pickups
    for (std::size_t i = 0; i < sim.weapons.items.size(); i++) {
        Weapon& w = sim.weapons.items[i];
        const Record::WeaponRecord* entry = find_weapon(record, i);
        const std::vector<std::uint32_t>* words = entry ? &entry->words : nullptr;
        if (!words || words->size() < kWeaponWords + 22) {
            if (w.type) w.stop(sim);
            w = Weapon{};
            continue;
        }
        const std::vector<std::uint32_t>& d = *words;
        w.vehicle = static_cast<int>(d[0]);
        w.type = static_cast<int>(d[1]);
        w.state = static_cast<int>(d[2]);
        w.unk0x0c = static_cast<int>(d[3]);
        w.timer = static_cast<int>(d[4]);
        w.sound = static_cast<int>(d[5]);
        std::memcpy(static_cast<void*>(&w.position), &d[6], 12);
        std::memcpy(static_cast<void*>(&w.velocity), &d[9], 12);
        const int slot = model_slot(d[0x30 / 4]);
        w.model = slot;
        w.target = d[0x194 / 4] >= kFirstVehicle ? static_cast<int>((d[0x194 / 4] - kFirstVehicle) / 0x498) : -1;
        w.waypoint = d[0x198 / 4];
        if (slot >= 0) {
            const std::uint32_t* m = d.data() + kWeaponWords;
            SimModel& model = sim.models[static_cast<std::size_t>(slot)];
            model = SimModel{};
            if (m[0x44 / 4]) restore_model(sim, model, w.type, w.state);
            model.used = true;
            model.flags = m[0];
            model.stipple_parts = m[1];
            model.transparent_parts = m[2];
            model.frame = m[3];
            model.color = static_cast<int>(m[4]);
            std::memcpy(static_cast<void*>(&model.position), &m[5], 12);
            std::memcpy(static_cast<void*>(&model.rotation), &m[8], 12);
            model.own_part = static_cast<int>(m[11]);
            std::memcpy(static_cast<void*>(&model.part_rotation), &m[12], 12);
            model.pose_frame = static_cast<int>(m[15]);
            model.part_color = static_cast<int>(m[16]);
        }
    }
}

bool pickup_matches(const Pickup& p, const std::vector<std::uint32_t>& recorded, std::size_t i) {
    std::uint32_t pos[3];
    std::memcpy(pos, &p.position, 12);
    return static_cast<std::uint32_t>(p.type) == recorded[i * 6] &&
           static_cast<std::uint32_t>(p.time) == recorded[i * 6 + 1] && pos[0] == recorded[i * 6 + 2] &&
           pos[1] == recorded[i * 6 + 3] && pos[2] == recorded[i * 6 + 4];
}

// A Weapon keeps what an earlier use of its slot left in the fields the new one does not set, so only the fields that
// its type writes are compared.
bool weapon_matches(const Weapon& w, const std::vector<std::uint32_t>& d) {
    if (!w.type || d.size() < kWeaponWords) return false;
    std::uint32_t mine[11] = {static_cast<std::uint32_t>(w.vehicle), static_cast<std::uint32_t>(w.type),
                              static_cast<std::uint32_t>(w.state),   static_cast<std::uint32_t>(w.unk0x0c),
                              static_cast<std::uint32_t>(w.timer),   static_cast<std::uint32_t>(w.sound)};
    std::memcpy(&mine[6], &w.position, 12);
    std::uint32_t velocity[3];
    std::memcpy(velocity, &w.velocity, 12);
    const unsigned type = static_cast<unsigned>(w.type);
    auto equal = [&](std::size_t k) { return mine[k] == d[k]; };
    if (!(equal(0) && equal(1) && equal(2) && equal(4))) return false;
    if (type == 5 && !(equal(3) && equal(5))) return false;
    if (type == 7 && !equal(5)) return false;
    if (type >= 1 && type <= 5 && !(equal(6) && equal(7) && equal(8))) return false;
    const bool moves = type == 3 || (type == 2 && w.timer < 600);
    if (moves && !(velocity[0] == d[9] && velocity[1] == d[10] && velocity[2] == d[11])) return false;
    return type != 2 || w.waypoint == d[0x198 / 4];
}

// the weapons and pickups of the engine against a record; the number of the differing things per kind
void compare_world(const RaceSim& sim, const Record& next, Stats& stats, unsigned label, std::ostream& out,
                   std::size_t& printed, bool& differs) {
    auto note = [&](const char* name, const std::string& text) {
        differs = true;
        FieldStat& s = stats[name];
        if (s.steps == 0) s.first = label;
        s.steps++;
        if (printed < 40) {
            printed++;
            out << "step " << label << ' ' << name << ": " << text << '\n';
        }
    };
    char text[200];
    // a trace from before the frame counters of a race with a human driver is compared without the random state: the
    // sounds of a human driver have draws that are not found yet (h1 is a number off in a few steps)
    const bool human =
        std::any_of(sim.vehicles.begin(), sim.vehicles.end(), [](const Vehicle& v) { return v.is_human(); });
    const bool compare_random = next.has_frames || !human;
    if (compare_random && sim.random.state != next.random) {
        std::snprintf(text, sizeof text, "recorded %08x engine %08x", next.random, sim.random.state);
        note("random", text);
    }
    if (next.pickups.size() < kPickupWords) return;
    for (std::size_t i = 0; i < sim.pickups.items.size(); i++) {
        const Pickup& p = sim.pickups.items[i];
        if (!pickup_matches(p, next.pickups, i)) {
            std::snprintf(text, sizeof text, "pickup %zu recorded type %u time %u engine type %d time %d", i,
                          next.pickups[i * 6], next.pickups[i * 6 + 1], p.type, p.time);
            note("pickups", text);
        }
    }
    if (static_cast<std::uint32_t>(sim.pickups.frame) != next.pickups[0x1e0 / 4] ||
        sim.pickups.next_frame != next.pickups[0x1e4 / 4]) {
        note("pickups", "animation frame");
    }
    // the weapons: a type of 0 is not dumped
    for (std::size_t i = 0; i < sim.weapons.items.size(); i++) {
        const Weapon& w = sim.weapons.items[i];
        const Record::WeaponRecord* r = find_weapon(next, i);
        if (!r) {
            if (w.type) {
                std::snprintf(text, sizeof text, "weapon %zu engine type %d state %d, recorded none", i, w.type,
                              w.state);
                note("weapons", text);
            }
            continue;
        }
        const std::vector<std::uint32_t>& d = r->words;
        if (!weapon_matches(w, d)) {
            std::snprintf(text, sizeof text,
                          "weapon %zu recorded type %u state %u timer %d engine type %d state %d timer %d", i,
                          d.size() > 1 ? d[1] : 0, d.size() > 2 ? d[2] : 0, d.size() > 4 ? static_cast<int>(d[4]) : 0,
                          w.type, w.state, w.timer);
            note("weapons", text);
        }
    }
}

void print_words(const VehicleWords& w, const DumpField& f, std::ostream& out) {
    char text[40];
    for (int k = 0; k < f.count; k++) {
        const std::uint32_t u = w[f.offset / 4 + static_cast<std::size_t>(k)];
        if (f.kind == 'f')
            std::snprintf(text, sizeof text, "%c%.9g", k ? ',' : ' ', static_cast<double>(real(u)));
        else if (f.kind == 'i')
            std::snprintf(text, sizeof text, "%c%d", k ? ',' : ' ', static_cast<int>(u));
        else
            std::snprintf(text, sizeof text, "%c%x", k ? ',' : ' ', u);
        out << text;
    }
}

// compares the vehicle with the recorded block, adds to the field statistics and prints the first differences
bool compare_vehicle(const VehicleWords& recorded, const Vehicle& vehicle, std::size_t index, unsigned label,
                     double tolerance, Stats& stats, std::size_t& printed, std::ostream& out) {
    bool differs = false;
    VehicleWords mine = recorded;
    vehicle_to_words(vehicle, mine);
    // the input of a human driver (wheel, throttle, fire) changes between the steps, the next step brings it along
    VehicleWords want = recorded;
    if (vehicle.is_human()) {
        want[0x12c / 4] = mine[0x12c / 4];
        want[0x130 / 4] = mine[0x130 / 4];
        want[0x134 / 4] = (want[0x134 / 4] & ~0x10u) | (mine[0x134 / 4] & 0x10u);
    }
    for (const DumpField& f : dump_fields()) {
        double worst = 0;
        for (int k = 0; k < f.count; k++) {
            const std::size_t at = f.offset / 4 + static_cast<std::size_t>(k);
            // bit 0x1 of the flags at 0x134 is set by Vehicles::Prepare (0x00421ac0) when the vehicle is off the
            // screen: drawing state the simulation never reads
            const std::uint32_t ignore = f.offset == 0x134 ? 1u : 0u;
            const std::uint32_t a = want[at] & ~ignore;
            const std::uint32_t b = mine[at] & ~ignore;
            double err;
            if (f.kind == 'f') {
                err = (a == b) ? 0.0 : std::fabs(static_cast<double>(real(a)) - real(b));
                if (std::isnan(err)) err = 1e30;
            } else {
                err = a == b ? 0.0 : 1.0;
            }
            if (err > worst) worst = err;
        }
        if (worst <= (f.kind == 'f' ? tolerance : 0.0)) continue;
        differs = true;
        FieldStat& s = stats[std::string(f.name)];
        if (s.steps == 0) s.first = label;
        s.steps++;
        if (worst > s.worst) {
            s.worst = worst;
            s.worst_at = label;
        }
        if (printed >= 40) continue;
        printed++;
        out << "step " << label << " vehicle " << index << ' ' << f.name << ": recorded";
        print_words(want, f, out);
        out << " engine";
        print_words(mine, f, out);
        out << '\n';
    }
    return differs;
}

void print_stats(const Stats& stats, std::ostream& out) {
    char text[160];
    for (const auto& entry : stats) {
        std::snprintf(text, sizeof text, "  %-12s differs in %zu steps, first at %u, largest %.6g at %u\n",
                      entry.first.c_str(), entry.second.steps, entry.second.first, entry.second.worst,
                      entry.second.worst_at);
        out << text;
    }
}

std::vector<Injection> parse_injections(const std::string& inject) {
    std::vector<Injection> injections;
    std::istringstream list(inject);
    std::string item;
    while (std::getline(list, item, ',')) {
        unsigned long n = 0, v = 0;
        int t = 0;
        if (std::sscanf(item.c_str(), "%lu:%lu:%d", &n, &v, &t) == 3) injections.push_back({n, v, t});
    }
    return injections;
}

void read_step_value(const std::string& key, const std::string& token, Record& r) {
    if (key == "passes") {
        r.has_passes = true;
        std::istringstream list(token);
        std::string item;
        while (token != "-" && std::getline(list, item, ',')) r.passes.push_back(std::stoi(item));
        return;
    }
    const unsigned value = static_cast<unsigned>(std::stoul(token));
    if (key == "draws") r.draws = value;
    if (key == "flickers") {
        r.flickers = value;
        r.has_flickers = true;
    }
    if (key == "inputs") {
        r.inputs = value;
        r.has_frames = true;
    }
}

Record parse_step_line(const std::string& line, std::size_t vehicles) {
    std::istringstream in(line);
    std::string word, random;
    Record r;
    in >> word >> r.label >> word >> r.running >> word >> r.race_time >> word >> random;
    r.random = static_cast<std::uint32_t>(std::stoul(random, nullptr, 16));
    std::string key, token;
    while (in >> key >> token) read_step_value(key, token, r);
    r.raw.resize(vehicles);
    r.has_raw.assign(vehicles, false);
    return r;
}

// a pickups, weapon or raw line that belongs to the step line before it
void read_detail_line(const std::string& line, Record& r, std::size_t vehicles) {
    if (line.compare(0, 8, "pickups ") == 0) {
        r.pickups = parse_words(line.substr(8));
    } else if (line.compare(0, 7, "weapon ") == 0) {
        const std::size_t space = line.find(' ', 7);
        if (space == std::string::npos) return;
        Record::WeaponRecord w;
        w.index = static_cast<std::size_t>(std::stoul(line.substr(7, space - 7)));
        w.words = parse_words(line.substr(space + 1));
        r.weapons.push_back(std::move(w));
    } else if (line.compare(0, 4, "raw ") == 0) {
        const std::size_t space = line.find(' ', 4);
        if (space == std::string::npos) return;
        const std::size_t index = static_cast<std::size_t>(std::stoul(line.substr(4, space - 4)));
        if (index < vehicles && parse_raw(line.substr(space + 1), r.raw[index])) r.has_raw[index] = true;
    }
}

std::vector<Record> read_records(std::istream& trace, std::size_t vehicles) {
    std::vector<Record> records;
    std::string line;
    while (std::getline(trace, line)) {
        if (line.compare(0, 5, "step ") == 0) {
            records.push_back(parse_step_line(line, vehicles));
        } else if (!records.empty()) {
            read_detail_line(line, records.back(), vehicles);
        }
    }
    return records;
}

bool both_have_raw(const Record& now, const Record& next, std::size_t vehicles) {
    for (std::size_t i = 0; i < vehicles; i++) {
        if (!now.has_raw[i] || !next.has_raw[i]) return false;
    }
    return true;
}

void load_record(RaceSim& sim, const Record& now, bool free_run) {
    sim.frames = now.label - 1;
    sim.running = now.running != 0;
    sim.race_time = now.race_time;
    sim.random.state = now.random;
    // a free run keeps the start sign of the loaded race, it starts the race by itself
    if (!free_run) sim.sign_active = false;
    for (std::size_t i = 0; i < sim.vehicles.size(); i++) vehicle_from_words(sim.vehicles[i], now.raw[i]);
    load_pickups_and_weapons(sim, now);
}

// The input of a human driver is not simulated: it comes from the trace (wheel 0x12c, throttle 0x130 and the fire bit
// 0x10 of 0x134, as Vehicle::OnInput left them before the step).
void take_human_input(RaceSim& sim, const Record& now) {
    for (std::size_t i = 0; i < sim.vehicles.size(); i++) {
        Vehicle& v = sim.vehicles[i];
        if (!v.is_human()) continue;
        std::memcpy(&v.wheel, &now.raw[i][0x12c / 4], 4);
        std::memcpy(&v.throttle, &now.raw[i][0x130 / 4], 4);
        v.unk0x134 =
            static_cast<int>((static_cast<std::uint32_t>(v.unk0x134) & ~0x10u) | (now.raw[i][0x134 / 4] & 0x10u));
    }
}

// what lies between this step and the next in the original: the draws of the weapons and the frame start
RaceSim::Gap gap_between(const Record& now, const Record& next) {
    RaceSim::Gap gap;
    if (!now.has_frames || !next.has_frames || next.label != now.label + 1) return gap;
    gap.draws = static_cast<int>(next.draws - now.draws);
    gap.frame_start = next.inputs != now.inputs;
    if (now.has_flickers && next.has_flickers) gap.flickers = static_cast<int>(next.flickers - now.flickers);
    if (now.has_passes) {
        gap.draws = static_cast<int>(now.passes.size());
        gap.pass_flickers = now.passes;
    }
    return gap;
}

// The slots the trace was made with: the debugger set them at the start of step N, before it dumped record N, so the
// engine has them after the step that leads to record N.
void inject_pickups(RaceSim& sim, const std::vector<Injection>& injections, std::size_t record) {
    for (const Injection& in : injections) {
        if (in.step == record && in.vehicle < sim.vehicles.size()) {
            PickupSlot& slot = sim.vehicles[in.vehicle].pickup;
            slot.type = in.type;
            slot.cooldown = 0;
            slot.count = 1;
        }
    }
}

}  // namespace

ResyncResult run_resync(RaceSim& sim, std::istream& trace, std::ostream& out, double tolerance, bool free_run,
                        unsigned from, const std::string& inject) {
    const std::vector<Injection> injections = parse_injections(inject);
    const std::vector<Record> records = read_records(trace, sim.vehicles.size());

    ResyncResult result;
    result.records = records.size();
    Stats stats;
    std::size_t printed = 0;

    for (std::size_t t = 0; t + 1 < records.size(); t++) {
        const Record& now = records[t];
        const Record& next = records[t + 1];
        if (!both_have_raw(now, next, sim.vehicles.size()) || next.label != now.label + 1 || now.label < from) continue;

        if (!free_run || result.steps == 0) {
            load_record(sim, now, free_run);
        } else {
            take_human_input(sim, now);
        }
        sim.gap = gap_between(now, next);
        sim.step();
        result.steps++;
        inject_pickups(sim, injections, t + 2);

        bool differs = false;
        for (std::size_t i = 0; i < sim.vehicles.size(); i++) {
            differs =
                compare_vehicle(next.raw[i], sim.vehicles[i], i, next.label, tolerance, stats, printed, out) || differs;
        }
        compare_world(sim, next, stats, next.label, out, printed, differs);
        if (differs) result.differing++;
        if (free_run && !result.over_at && sim.is_over()) result.over_at = next.label;
    }

    // a free run goes on past the trace for at most 400 steps to see when the race would be over
    if (free_run && !result.over_at && result.steps) {
        for (unsigned extra = 1; extra <= 400 && !result.over_at; extra++) {
            sim.step();
            if (sim.is_over()) result.over_at = sim.frames + 1;
        }
    }

    out << (free_run ? "free run: " : "resync: ") << result.records << " records, " << result.steps
        << " steps compared, " << result.differing << " steps differ (tolerance " << tolerance << ")\n";
    print_stats(stats, out);
    if (result.over_at) out << "race over after step " << result.over_at << "\n";
    return result;
}

ResyncResult run_fncheck(RaceSim& sim, std::istream& calls, const std::string& function, std::ostream& out,
                         double tolerance) {
    // the functions of a vehicle without arguments that a recorded call can run
    static const std::map<std::string, void (Vehicle::*)()> kFunctions = {
        {"41e9f0", &Vehicle::on_step},       {"41fb90", &Vehicle::update_progress},
        {"41fd80", &Vehicle::update_sway},   {"424450", &Vehicle::ground},
        {"424df0", &Vehicle::move},          {"424ee0", &Vehicle::fly},
        {"4253a0", &Vehicle::tumble},        {"4260f0", &Vehicle::unk0x004260f0},
        {"427a70", &Vehicle::unk0x00427a70}, {"411990", &Vehicle::push_out_of_wall},
    };
    ResyncResult result;
    const auto found = kFunctions.find(function);
    if (found == kFunctions.end() || sim.vehicles.empty()) {
        out << "fncheck: no function " << function << '\n';
        return result;
    }
    Stats stats;
    std::size_t printed = 0;
    std::string line;
    while (std::getline(calls, line)) {
        std::istringstream in(line);
        std::string word, random_in, random_out, before, after;
        unsigned label = 0;
        if (!(in >> word >> label >> random_in >> random_out >> before >> after) || word != "call") continue;
        VehicleWords in_words{}, out_words{};
        if (!parse_raw(before, in_words) || !parse_raw(after, out_words)) continue;
        result.records++;
        sim.frames = label;
        // the captures start after the start lights: the race is running (g_running), g_raceTime is not recorded
        sim.running = true;
        sim.random.state = static_cast<std::uint32_t>(std::stoul(random_in, nullptr, 16));
        Vehicle& vehicle = sim.vehicles[0];
        vehicle_from_words(vehicle, in_words);
        (vehicle.*(found->second))();
        result.steps++;
        bool differs = compare_vehicle(out_words, vehicle, 0, label, tolerance, stats, printed, out);
        if (sim.random.state != static_cast<std::uint32_t>(std::stoul(random_out, nullptr, 16))) {
            differs = true;
            stats["random"].steps++;
        }
        if (differs) result.differing++;
    }
    out << "fncheck " << function << ": " << result.steps << " calls compared, " << result.differing
        << " differ (tolerance " << tolerance << ")\n";
    print_stats(stats, out);
    return result;
}

}  // namespace funk::sim
