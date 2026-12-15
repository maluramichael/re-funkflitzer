#include "sim/sim_dump.h"

#include <cstdio>
#include <cstring>
#include <ostream>

namespace funk::sim {

namespace {

std::uint32_t bits(float v) {
    std::uint32_t u;
    std::memcpy(&u, &v, sizeof u);
    return u;
}

float real(std::uint32_t u) {
    float v;
    std::memcpy(&v, &u, sizeof v);
    return v;
}

std::uint32_t whole(int v) {
    return static_cast<std::uint32_t>(v);
}

// every field of the block, offset by offset; Put writes a value, Get reads it
struct Put {
    VehicleWords& w;
    void f(std::size_t off, float v) { w[off / 4] = bits(v); }
    void i(std::size_t off, int v) { w[off / 4] = whole(v); }
    void v3(std::size_t off, const Vec3& v) {
        f(off, v.x);
        f(off + 4, v.y);
        f(off + 8, v.z);
    }
    void v2(std::size_t off, const Vec2& v) {
        f(off, v.x);
        f(off + 4, v.y);
    }
};

struct Get {
    const VehicleWords& w;
    float f(std::size_t off) const { return real(w[off / 4]); }
    int i(std::size_t off) const { return static_cast<int>(w[off / 4]); }
    Vec3 v3(std::size_t off) const { return Vec3{f(off), f(off + 4), f(off + 8)}; }
    Vec2 v2(std::size_t off) const { return Vec2{f(off), f(off + 4)}; }
};

}  // namespace

const std::vector<DumpField>& dump_fields() {
    static const std::vector<DumpField> fields = {
        {"pos", 0x1C, 3, 'f'},        {"mat", 0x28, 9, 'f'},         {"vel", 0x4C, 3, 'f'},
        {"spin", 0x58, 3, 'f'},       {"u64", 0x64, 3, 'f'},         {"prevwp", 0x90, 1, 'i'},
        {"wp", 0x94, 1, 'i'},         {"side", 0x98, 1, 'f'},        {"fwd", 0x9C, 1, 'f'},
        {"speedshare", 0xBC, 1, 'f'}, {"uc4", 0xC4, 1, 'i'},         {"contact", 0xC8, 1, 'i'},
        {"load", 0xCC, 2, 'f'},       {"speed", 0xD4, 1, 'f'},       {"wheelangle", 0xDC, 4, 'f'},
        {"wheel", 0x12C, 1, 'f'},     {"throttle", 0x130, 1, 'f'},   {"flags", 0x134, 1, 'x'},
        {"progframe", 0x430, 1, 'i'}, {"lap", 0x434, 1, 'i'},        {"progress", 0x43C, 1, 'f'},
        {"rank", 0x440, 1, 'i'},      {"driveframe", 0x44C, 1, 'i'}, {"aithrottle", 0x470, 1, 'f'},
        {"aiwheel", 0x474, 1, 'f'},   {"aim", 0x48C, 3, 'f'},        {"slot", 0x454, 3, 'i'},
    };
    return fields;
}

void vehicle_to_words(const Vehicle& v, VehicleWords& words) {
    Put p{words};
    p.i(0x00, v.index);
    p.i(0x04, v.type);
    p.i(0x08, v.unk0x08);
    p.i(0x0c, v.unk0x0c);
    for (int k = 0; k < 3; k++) p.i(0x10 + 4 * static_cast<std::size_t>(k), v.levels[k]);
    p.v3(0x1c, v.position);
    for (std::size_t k = 0; k < 9; k++) p.f(0x28 + 4 * k, v.matrix[k]);
    p.v3(0x4c, v.velocity);
    p.v3(0x58, v.spin);
    p.v3(0x64, v.unk0x64);
    p.f(0x74, v.radius);
    for (std::size_t k = 0; k < 4; k++) p.i(0x78 + 4 * k, v.wheel_parts[k]);
    p.i(0x88, v.steering_part);
    p.i(0x90, v.previous_waypoint);
    p.i(0x94, v.waypoint);
    p.f(0x98, v.side_force);
    p.f(0x9c, v.forward_force);
    p.f(0xa0, v.unk0xa0);
    p.f(0xa4, v.unk0xa4);
    p.f(0xa8, v.unk0xa8);
    p.v2(0xac, v.side_axis);
    p.v2(0xb4, v.forward_axis);
    p.f(0xbc, v.speed_share);
    p.f(0xc0, v.unk0xc0);
    p.i(0xc4, v.unk0xc4);
    p.i(0xc8, v.wheel_contact);
    p.v2(0xcc, v.load);
    p.f(0xd4, v.speed);
    p.f(0xd8, v.unk0xd8);
    for (std::size_t k = 0; k < 4; k++) p.f(0xdc + 4 * k, v.wheel_angle[k]);
    p.i(0xec, v.flip_frame);
    words[0xf0 / 4] = static_cast<std::uint32_t>(v.unk0xf0[0]) | static_cast<std::uint32_t>(v.unk0xf0[1]) << 8 |
                      static_cast<std::uint32_t>(v.unk0xf0[2]) << 16 | static_cast<std::uint32_t>(v.unk0xf0[3]) << 24;
    p.i(0xf4, v.spin_time);
    p.i(0xf8, v.bubble_shock_time);
    p.i(0xfc, v.red_shock_time);
    p.i(0x100, v.shock_time);
    p.i(0x104, v.unk0x104);
    p.i(0x108, v.unk0x108);
    p.v3(0x10c, v.overlap_position);
    p.v2(0x118, v.wall_normal);
    p.f(0x120, v.wall_speed);
    p.i(0x124, v.wall_frames);
    p.i(0x128, v.control);
    p.f(0x12c, v.wheel);
    p.f(0x130, v.throttle);
    p.i(0x134, v.unk0x134);
    p.v2(0x144, v.sway);
    p.v2(0x14c, v.sway_velocity);
    p.i(0x430, v.progress_frame);
    p.i(0x434, static_cast<int>(v.lap));
    p.i(0x438, v.score);
    p.f(0x43c, v.progress);
    p.i(0x440, static_cast<int>(v.rank));
    p.i(0x444, static_cast<int>(v.previous_rank));
    p.i(0x448, static_cast<int>(v.rank_frame));
    p.i(0x44c, v.drive_frame);
    p.i(0x450, v.index);
    p.i(0x454, v.pickup.type);
    p.i(0x458, v.pickup.cooldown);
    p.i(0x45c, v.pickup.count);
    p.i(0x464, v.unk0x464);
    p.i(0x468, v.ai_delay);
    p.f(0x46c, v.ai_throttle);
    p.f(0x470, v.unk0x470);
    p.f(0x474, v.unk0x474);
    p.f(0x478, v.throttle_bleed_wheel_thresh);
    p.f(0x47c, v.throttle_bleed_wheel_amount);
    p.f(0x480, v.max_throttle_accel);
    p.f(0x484, v.dir_to_wheel_ratio);
    p.f(0x488, v.corner_cut_amount);
    p.v3(0x48c, v.aim);
}

void vehicle_from_words(Vehicle& v, const VehicleWords& words) {
    const Get g{words};
    v.type = g.i(0x04);
    v.unk0x08 = g.i(0x08);
    v.unk0x0c = g.i(0x0c);
    for (int k = 0; k < 3; k++) v.levels[k] = g.i(0x10 + 4 * static_cast<std::size_t>(k));
    v.position = g.v3(0x1c);
    for (std::size_t k = 0; k < 9; k++) v.matrix[k] = g.f(0x28 + 4 * k);
    v.velocity = g.v3(0x4c);
    v.spin = g.v3(0x58);
    v.unk0x64 = g.v3(0x64);
    v.radius = g.f(0x74);
    v.previous_waypoint = g.i(0x90);
    v.waypoint = g.i(0x94);
    v.side_force = g.f(0x98);
    v.forward_force = g.f(0x9c);
    v.unk0xa0 = g.f(0xa0);
    v.unk0xa4 = g.f(0xa4);
    v.unk0xa8 = g.f(0xa8);
    v.side_axis = g.v2(0xac);
    v.forward_axis = g.v2(0xb4);
    v.speed_share = g.f(0xbc);
    v.unk0xc0 = g.f(0xc0);
    v.unk0xc4 = g.i(0xc4);
    v.wheel_contact = g.i(0xc8);
    v.load = g.v2(0xcc);
    v.speed = g.f(0xd4);
    v.unk0xd8 = g.f(0xd8);
    for (std::size_t k = 0; k < 4; k++) v.wheel_angle[k] = g.f(0xdc + 4 * k);
    v.flip_frame = g.i(0xec);
    const std::uint32_t f0 = words[0xf0 / 4];
    for (int k = 0; k < 4; k++) v.unk0xf0[k] = static_cast<std::uint8_t>(f0 >> (8 * k));
    v.spin_time = g.i(0xf4);
    v.bubble_shock_time = g.i(0xf8);
    v.red_shock_time = g.i(0xfc);
    v.shock_time = g.i(0x100);
    v.unk0x104 = g.i(0x104);
    v.unk0x108 = g.i(0x108);
    v.overlap_position = g.v3(0x10c);
    v.wall_normal = g.v2(0x118);
    v.wall_speed = g.f(0x120);
    v.wall_frames = g.i(0x124);
    v.control = g.i(0x128);
    v.wheel = g.f(0x12c);
    v.throttle = g.f(0x130);
    v.unk0x134 = g.i(0x134);
    v.sway = g.v2(0x144);
    v.sway_velocity = g.v2(0x14c);
    v.progress_frame = g.i(0x430);
    v.lap = static_cast<unsigned>(g.i(0x434));
    v.score = g.i(0x438);
    v.progress = g.f(0x43c);
    v.rank = static_cast<unsigned>(g.i(0x440));
    v.previous_rank = static_cast<unsigned>(g.i(0x444));
    v.rank_frame = static_cast<unsigned>(g.i(0x448));
    v.drive_frame = g.i(0x44c);
    v.pickup.type = g.i(0x454);
    v.pickup.cooldown = g.i(0x458);
    v.pickup.count = g.i(0x45c);
    v.unk0x464 = g.i(0x464);
    v.ai_delay = g.i(0x468);
    v.ai_throttle = g.f(0x46c);
    v.unk0x470 = g.f(0x470);
    v.unk0x474 = g.f(0x474);
    v.throttle_bleed_wheel_thresh = g.f(0x478);
    v.throttle_bleed_wheel_amount = g.f(0x47c);
    v.max_throttle_accel = g.f(0x480);
    v.dir_to_wheel_ratio = g.f(0x484);
    v.corner_cut_amount = g.f(0x488);
    v.aim = g.v3(0x48c);
}

void write_record(std::ostream& out, const RaceSim& sim, bool raw) {
    char text[64];
    std::snprintf(text, sizeof text, "step %u running %d racetime %u random %08x\n", sim.frames + 1,
                  sim.running ? 1 : 0, sim.race_time, sim.random.state);
    out << text;
    for (const Vehicle& v : sim.vehicles) {
        VehicleWords words{};
        vehicle_to_words(v, words);
        out << "vehicle " << v.index;
        for (const DumpField& f : dump_fields()) {
            out << ' ' << f.name << '=';
            for (int k = 0; k < f.count; k++) {
                const std::uint32_t u = words[f.offset / 4 + static_cast<std::size_t>(k)];
                if (k) out << ',';
                if (f.kind == 'f') {
                    std::snprintf(text, sizeof text, "%.9g", static_cast<double>(real(u)));
                } else if (f.kind == 'i') {
                    std::snprintf(text, sizeof text, "%d", static_cast<int>(u));
                } else {
                    std::snprintf(text, sizeof text, "%x", u);
                }
                out << text;
            }
        }
        out << '\n';
        if (raw) {
            out << "raw " << v.index << ' ';
            for (std::uint32_t u : words) {
                std::snprintf(text, sizeof text, "%08x", u);
                out << text;
            }
            out << '\n';
        }
    }
}

}  // namespace funk::sim
