#include "sim/route.h"

#include <cstdio>
#include <cstring>

namespace funk::sim {

namespace {

const struct SurfaceName {
    const char* name;
    int surface;
} kSurfaceNames[] = {
    {"bo_", 0},     {"tp_", 1},    {"sh_", 2},    {"s_bark", 3}, {"s_dirt", 4}, {"s_grass", 5},
    {"s_water", 6}, {"s_wood", 7}, {"s_rock", 8}, {"s_sand", 9}, {nullptr, 10},
};

int clamp_percent(int v) {
    return v >= 100 ? 100 : (v > 0 ? v : 0);
}

std::string numbered(const char* format, int n) {
    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), format, n);
    return buffer;
}

bool equal_nocase(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        const auto lower = [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c + 32) : c; };
        if (lower(a[i]) != lower(b[i])) return false;
    }
    return true;
}

}  // namespace

int find_part(const Model& model, const std::string& name) {
    for (std::size_t i = 1; i < model.parts.size(); ++i)
        if (equal_nocase(model.parts[i].name, name)) return static_cast<int>(i);
    return 0;
}

Vec3 part_center(const Model& model, int part) {
    if (part < 0 || static_cast<std::size_t>(part) >= model.parts.size()) return Vec3{};
    const ModelPart& p = model.parts[static_cast<std::size_t>(part)];
    return Vec3{to_float((static_cast<double>(p.min.x) + p.max.x) * 0.5),
                to_float((static_cast<double>(p.min.y) + p.max.y) * 0.5),
                to_float((static_cast<double>(p.min.z) + p.max.z) * 0.5)};
}

// the middle of a part of the track, the way leads through it
static Vec3 pivot_of(const Model& model, int part) {
    if (part < 0 || static_cast<std::size_t>(part) >= model.parts.size()) return Vec3{};
    return model.parts[static_cast<std::size_t>(part)].pivot;
}

void Route::load_physics(const IniFile& ini, const std::string& track_name, const Model& model) {
    gravity_percent = clamp_percent(ini.get_int(track_name, "Gravity", 10));

    frame_time = ini.get_float("Physics", "LogicTimeStep", 0.01667f);
    // the step is still in the register
    const double step = divisor(ini.get_double(track_name, "LogicTimeStep", frame_time), 0.01667f);
    frame_time = static_cast<float>(step);

    const double pull = static_cast<double>(gravity_percent) * -3.84f;
    unk0x10f0 = to_float(pull);
    gravity = to_float(step * step * pull);

    turnover_time = ini.get_int("Physics", "TurnoverTime", 30);
    recover_time = ini.get_int("Physics", "RecoverTime", 60);
    human_mass_mult = ini.get_float("Physics", "HumanMassMult", 1.0f);
    easy_human_mass_mult = ini.get_float("Physics", "EasyHumanMassMult", 1.0f);
    computer_explosion_mult = ini.get_float("Physics", "ComputerExplosionMult", 1.0f);
    easy_computer_explosion_mult = ini.get_float("Physics", "EasyComputerExplosionMult", 1.0f);
    computer_slow_down = ini.get_float("Physics", "ComputerSlowDown", 1.0f);
    easy_computer_slow_down = ini.get_float("Physics", "EasyComputerSlowDown", 1.0f);
    human_speed_up = ini.get_float("Physics", "HumanSpeedUp", 1.0f);
    easy_human_speed_up = ini.get_float("Physics", "EasyHumanSpeedUp", 1.0f);

    surfaces.fill(0);
    const int part_count = static_cast<int>(model.parts.size()) - 1;
    for (int i = 1; i <= part_count && i < static_cast<int>(surfaces.size()); i++) {
        const std::string& name = model.parts[static_cast<std::size_t>(i)].name;
        surfaces[static_cast<std::size_t>(i)] = 10;
        for (int j = 0; kSurfaceNames[j].name; j++) {
            const std::size_t length = std::strlen(kSurfaceNames[j].name);
            if (name.size() >= length && !std::memcmp(name.data(), kSurfaceNames[j].name, length)) {
                surfaces[static_cast<std::size_t>(i)] = kSurfaceNames[j].surface;
                break;
            }
        }
    }
}

void Route::load(const IniFile& ini, const std::string& track_name, const Model& model, int race_type) {
    load_physics(ini, track_name, model);

    score_part = race_type == 3 ? find_part(model, "Score") : 0;
    count = 0;
    loop = 0;

    const int capacity = static_cast<int>(points.size());
    if (race_type == 0 || race_type == 1) {
        int part = find_part(model, numbered("tp_%02d", 1));
        int part2 = find_part(model, numbered("tp2_%02d", count + 1));
        while (part && count < capacity - 1) {
            const std::size_t at = static_cast<std::size_t>(count);
            points[at] = part;
            points2[at] = part2;
            positions[at] = pivot_of(model, part);
            directions[at] = pivot_of(model, part2);
            subtract(directions[at], positions[at]);
            count++;
            part = find_part(model, numbered("tp_%02d", count + 1));
            part2 = find_part(model, numbered("tp2_%02d", count + 1));
        }
        part = find_part(model, "tp_finish");
        part2 = find_part(model, "tp2_finish");
        const std::size_t at = static_cast<std::size_t>(count);
        if (part) {
            points[at] = part;
            points2[at] = part2;
            positions[at] = pivot_of(model, part);
            directions[at] = pivot_of(model, part2);
            subtract(directions[at], positions[at]);
        } else {
            points[at] = -1;
            points2[at] = -1;
        }
        count++;
    }

    char name[] = "Start?";
    for (int i = 0; i < 4; i++) {
        name[5] = static_cast<char>(i + '1');
        int ahead = find_part(model, name);
        starts[static_cast<std::size_t>(i)] = part_center(model, ahead);
        int look;
        if (race_type == 3) {
            look = find_part(model, "Score");
        } else {
            look = find_part(model, "Start1");
            ahead = find_part(model, "Start3");
        }
        start_directions[static_cast<std::size_t>(i)] = part_center(model, look);
        subtract(start_directions[static_cast<std::size_t>(i)], part_center(model, ahead));
    }
}

Vec3 Route::get_point(int index, float part) const {
    if (index < 0 || index >= static_cast<int>(directions.size())) return Vec3{};
    const std::size_t i = static_cast<std::size_t>(index);
    Vec3 point = directions[i];
    point.x = to_float(static_cast<double>(point.x) * part);
    point.y = to_float(static_cast<double>(point.y) * part);
    point.z = to_float(static_cast<double>(point.z) * part);
    add(point, positions[i]);
    return point;
}

}  // namespace funk::sim
