#include "sim/resync.h"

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

struct FieldStat {
    std::size_t steps = 0;
    unsigned first = 0;
    double worst = 0;
    unsigned worst_at = 0;
};

using Stats = std::map<std::string, FieldStat>;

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

}  // namespace

ResyncResult run_resync(RaceSim& sim, std::istream& trace, std::ostream& out, double tolerance, bool free_run,
                        unsigned from) {
    std::vector<Record> records;
    std::string line;
    while (std::getline(trace, line)) {
        if (line.compare(0, 5, "step ") == 0) {
            std::istringstream in(line);
            std::string word, random;
            Record r;
            in >> word >> r.label >> word >> r.running >> word >> r.race_time >> word >> random;
            r.random = static_cast<std::uint32_t>(std::stoul(random, nullptr, 16));
            r.raw.resize(sim.vehicles.size());
            r.has_raw.assign(sim.vehicles.size(), false);
            records.push_back(std::move(r));
        } else if (line.compare(0, 4, "raw ") == 0 && !records.empty()) {
            const std::size_t space = line.find(' ', 4);
            if (space == std::string::npos) continue;
            const std::size_t index = static_cast<std::size_t>(std::stoul(line.substr(4, space - 4)));
            if (index < sim.vehicles.size() && parse_raw(line.substr(space + 1), records.back().raw[index])) {
                records.back().has_raw[index] = true;
            }
        }
    }

    ResyncResult result;
    result.records = records.size();
    Stats stats;
    std::size_t printed = 0;

    for (std::size_t t = 0; t + 1 < records.size(); t++) {
        const Record& now = records[t];
        const Record& next = records[t + 1];
        bool complete = true;
        for (std::size_t i = 0; i < sim.vehicles.size(); i++) complete = complete && now.has_raw[i] && next.has_raw[i];
        if (!complete || next.label != now.label + 1 || now.label < from) continue;

        if (!free_run || result.steps == 0) {
            sim.frames = now.label - 1;
            sim.running = now.running != 0;
            sim.race_time = now.race_time;
            sim.random.state = now.random;
            // a free run keeps the start sign of the loaded race, it starts the race by itself
            if (!free_run) sim.sign_active = false;
            for (std::size_t i = 0; i < sim.vehicles.size(); i++) vehicle_from_words(sim.vehicles[i], now.raw[i]);
        } else {
            // the input of a human driver is not simulated: it comes from the trace (wheel 0x12c, throttle 0x130 and
            // the fire bit 0x10 of 0x134, as Vehicle::OnInput left them before the step)
            for (std::size_t i = 0; i < sim.vehicles.size(); i++) {
                Vehicle& v = sim.vehicles[i];
                if (!v.is_human()) continue;
                std::memcpy(&v.wheel, &now.raw[i][0x12c / 4], 4);
                std::memcpy(&v.throttle, &now.raw[i][0x130 / 4], 4);
                v.unk0x134 = static_cast<int>((static_cast<std::uint32_t>(v.unk0x134) & ~0x10u) |
                                              (now.raw[i][0x134 / 4] & 0x10u));
            }
        }
        sim.step();
        result.steps++;

        bool differs = false;
        for (std::size_t i = 0; i < sim.vehicles.size(); i++) {
            differs =
                compare_vehicle(next.raw[i], sim.vehicles[i], i, next.label, tolerance, stats, printed, out) || differs;
        }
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
