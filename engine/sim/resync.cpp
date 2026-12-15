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

}  // namespace

ResyncResult run_resync(RaceSim& sim, std::istream& trace, std::ostream& out, double tolerance) {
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
    std::map<std::string, FieldStat> stats;
    std::size_t printed = 0;
    char text[160];

    for (std::size_t t = 0; t + 1 < records.size(); t++) {
        const Record& now = records[t];
        const Record& next = records[t + 1];
        bool complete = true;
        for (std::size_t i = 0; i < sim.vehicles.size(); i++) complete = complete && now.has_raw[i] && next.has_raw[i];
        if (!complete || next.label != now.label + 1) continue;

        sim.frames = now.label - 1;
        sim.running = now.running != 0;
        sim.race_time = now.race_time;
        sim.random.state = now.random;
        sim.sign_active = false;
        for (std::size_t i = 0; i < sim.vehicles.size(); i++) vehicle_from_words(sim.vehicles[i], now.raw[i]);
        sim.step();
        result.steps++;

        bool differs = false;
        for (std::size_t i = 0; i < sim.vehicles.size(); i++) {
            VehicleWords mine = next.raw[i];
            vehicle_to_words(sim.vehicles[i], mine);
            for (const DumpField& f : dump_fields()) {
                double worst = 0;
                for (int k = 0; k < f.count; k++) {
                    const std::size_t at = f.offset / 4 + static_cast<std::size_t>(k);
                    const std::uint32_t a = next.raw[i][at];
                    const std::uint32_t b = mine[at];
                    double err;
                    if (f.kind == 'f') {
                        const double x = real(a);
                        const double y = real(b);
                        err = (a == b) ? 0.0 : std::fabs(x - y);
                        if (std::isnan(err)) err = 1e30;
                    } else {
                        err = a == b ? 0.0 : 1.0;
                    }
                    if (err > worst) worst = err;
                }
                const double limit = f.kind == 'f' ? tolerance : 0.0;
                if (worst > limit) {
                    differs = true;
                    FieldStat& s = stats[std::string(f.name)];
                    if (s.steps == 0) s.first = next.label;
                    s.steps++;
                    if (worst > s.worst) {
                        s.worst = worst;
                        s.worst_at = next.label;
                    }
                    if (printed < 40) {
                        printed++;
                        out << "step " << next.label << " vehicle " << i << ' ' << f.name << ": recorded";
                        for (int k = 0; k < f.count; k++) {
                            const std::uint32_t u = next.raw[i][f.offset / 4 + static_cast<std::size_t>(k)];
                            if (f.kind == 'f')
                                std::snprintf(text, sizeof text, "%c%.9g", k ? ',' : ' ', static_cast<double>(real(u)));
                            else if (f.kind == 'i')
                                std::snprintf(text, sizeof text, "%c%d", k ? ',' : ' ', static_cast<int>(u));
                            else
                                std::snprintf(text, sizeof text, "%c%x", k ? ',' : ' ', u);
                            out << text;
                        }
                        out << " engine";
                        for (int k = 0; k < f.count; k++) {
                            const std::uint32_t u = mine[f.offset / 4 + static_cast<std::size_t>(k)];
                            if (f.kind == 'f')
                                std::snprintf(text, sizeof text, "%c%.9g", k ? ',' : ' ', static_cast<double>(real(u)));
                            else if (f.kind == 'i')
                                std::snprintf(text, sizeof text, "%c%d", k ? ',' : ' ', static_cast<int>(u));
                            else
                                std::snprintf(text, sizeof text, "%c%x", k ? ',' : ' ', u);
                            out << text;
                        }
                        out << '\n';
                    }
                }
            }
        }
        if (differs) result.differing++;
    }

    out << "resync: " << result.records << " records, " << result.steps << " steps compared, " << result.differing
        << " steps differ (tolerance " << tolerance << ")\n";
    for (const auto& entry : stats) {
        std::snprintf(text, sizeof text, "  %-12s differs in %zu steps, first at %u, largest %.6g at %u\n",
                      entry.first.c_str(), entry.second.steps, entry.second.first, entry.second.worst,
                      entry.second.worst_at);
        out << text;
    }
    return result;
}

}  // namespace funk::sim
