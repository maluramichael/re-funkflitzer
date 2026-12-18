#include "sim/weapons.h"

#include <cmath>
#include <string>

#include "sim/pickups.h"
#include "sim/race_sim.h"
#include "sim/x87.h"

// The machine code of src/sim/weapons.cpp keeps what it computes in registers: a value that is not stored stays a
// double (53 bits) until it is stored in a float. D() widens a float, F() is the store. The distances the weapons
// compare are the square roots of the squares of the differences of two floats, each difference kept at 53 bits and
// the squares summed x, y, z; only Explode stores its distance in a float. The cheats of the original that scale the
// gravity (flags 0x200 and 0x400 of g_cheats) are not part of the port.

namespace funk::sim {

namespace {

constexpr double kDegree = 0.017453292519943295;
constexpr double kPi = 3.141592653589793;
constexpr double kTwoPi = 6.2831854820251465;  // the float 6.2831855f
constexpr float kSpinStep = 0.034906585f;

inline double D(float v) {
    return v;
}
inline float F(double v) {
    return static_cast<float>(v);
}

const char* const kNames[8] = {nullptr, "TURBO", "ROCKET", "BOMB", "OIL", "BUBBLE", "MONEY", "OCTOPUS"};

// g_oilSounds, g_trapSounds, g_explosionSounds (0x00462e30)
constexpr int kOilSounds[3] = {0xcf9, 0xcfa, 0xcfb};
constexpr int kTrapSounds[6] = {0xbd3, 0xbd4, 0xbd5, 0xbd6, 0xbd7, 0xbd8};
constexpr int kExplosionSounds[10] = {0xcf5, 0xcf6, 0xcf7, 0xcf8, 0xcf9, 0xcfa, 0xcfb, 0xcfc, 0xcf4, 0xcf3};

// a sound of a weapon: in full for a human driver, else by the place in the view
void play(RaceSim& sim, const Vehicle& by, int sound, const Vec3& at) {
    if (by.is_human()) {
        sim.sound.start(sound);
    } else {
        sim.sound.start_at(sound, at.x, at.y, at.z);
    }
}

// the squares of the differences, summed x, y, z (the root is the caller's)
double squares(const Vec3& a, const Vec3& b) {
    const double x = D(b.x) - a.x;
    const double y = D(b.y) - a.y;
    const double z = D(b.z) - a.z;
    return x * x + y * y + z * z;
}

// Vehicle::GetDirection (0x004230c0): the first column of the matrix
Vec3 direction(const Vehicle& v) {
    return Vec3{v.matrix[0], v.matrix[2], v.matrix[6]};
}

SimModel& model_of(RaceSim& sim, int slot) {
    return sim.models[static_cast<std::size_t>(slot)];
}

}  // namespace

// 0x00418ec0: the bomb falls behind the vehicle
void Weapon::drop(RaceSim& sim) {
    SimModel& m = model_of(sim, model);
    const std::string name = std::string(kNames[type]) + "X";
    m.load(sim.track_assets, name.c_str(), nullptr, nullptr);
    m.rotation = Vec3{0.0f, 0.0f, 0.0f};
    timer = -1;
    state = 1;

    const Vehicle& v = sim.vehicles[static_cast<std::size_t>(vehicle)];
    const Vec3 dir = direction(v);
    const double behind = -D(sim.car_types[static_cast<std::size_t>(v.type)].length);
    position.x = F(D(dir.x) * behind);
    position.y = F(D(dir.y) * behind);
    position.z = F(D(dir.z) * behind);
    position.x = F(D(v.position.x) + position.x);
    position.y = F(D(v.position.y) + position.y);
    position.z = F(D(v.position.z) + position.z);
    play(sim, v, 0xbcb, position);

    velocity = dir;
    const double slow = D(sim.route.frame_time) * D(-0.1f);
    velocity.x = F(D(velocity.x) * slow);
    velocity.y = F(D(velocity.y) * slow);
    velocity.z = F(D(velocity.z) * slow);
    velocity.z = F(D(sim.route.frame_time) * -D(sim.route.unk0x10f0) * D(0.2f));

    m.transparent_parts = sim.track_assets.fuse_part(name) ? 1u << sim.track_assets.fuse_part(name) : 0u;
    m.stipple_parts = 0;
}

// 0x00419080
void Weapon::update_drop(RaceSim& sim) {
    if (state < 5) {
        const Vehicle& own = sim.vehicles[static_cast<std::size_t>(vehicle)];
        for (const Vehicle& v : sim.vehicles) {
            if (&v != &own && std::sqrt(squares(v.position, position)) < 5.0f) {
                state = 4;
                timer = 1;
            }
        }
    }

    SimModel& m = model_of(sim, model);
    switch (state) {
        case 1:
        case 2:
        case 3: {
            const double gravity = D(sim.route.gravity);
            velocity.z = F(D(velocity.z) + (velocity.z > 0.0f ? gravity * 0.75 : gravity));

            const float old_x = position.x;
            const float old_y = position.y;
            position.x = F(D(position.x) + velocity.x);
            position.y = F(D(position.y) + velocity.y);
            position.z = F(D(position.z) + velocity.z);

            const int surface = sim.grid.get_type(position);
            if (surface < 0x100 && !sim.route.surfaces[static_cast<std::size_t>(surface)]) {
                position.x = old_x;
                position.y = old_y;
            }

            const float ground = sim.grid.get_height(position);
            if (position.z < ground) {
                if (++state == 4) timer = static_cast<int>(sim.random.step() % 60 + 300);

                velocity.z = F(D(velocity.z) * -0.5f);
                position.z = ground;
                const float y = velocity.y;
                const float x = velocity.x;

                const float speed = F(std::sqrt(D(velocity.x) * velocity.x + D(velocity.y) * velocity.y) * 0.5f);
                const double turn = static_cast<double>(sim.random.step() % 360) * kDegree;
                const double angle = x87::plus_atan2(turn, y, x);
                velocity.x = F(x87::times_cos(angle, speed));
                velocity.y = F(x87::times_sin(angle, speed));
            }

            m.position = position;
            m.rotation.z = F(D(m.rotation.z) + kSpinStep);
            if (sim.frame_flag(4)) m.frame++;
            break;
        }
        case 4:
            if (sim.frame_flag(4)) m.frame++;
            if (timer == 1) {
                m.load(sim.track_assets, "boomX", "boomX", "boomX_");
                m.transparent_parts = ~0u;
                m.stipple_parts = ~0u;
                m.rotation.z = 0.0f;
                m.frame = 0;
                timer = -1;
                state = 5;
                explode(sim, 0xbcc, vehicle, position);
            }
            break;
        case 5:
            if (sim.frame_flag(4)) m.frame++;
            if (!m.has_texture() || m.frame == static_cast<std::uint32_t>(m.texture_frames)) {
                m.clear();
                timer = 1;
            }
            break;
        default:
            break;
    }
}

// 0x004193a0
void explode(RaceSim& sim, int sound, int vehicle, const Vec3& position) {
    const Vehicle& caused = sim.vehicles[static_cast<std::size_t>(vehicle)];
    play(sim, caused, 0xbca, position);
    float nearest = 100.0f;

    for (Vehicle& v : sim.vehicles) {
        if ((v.unk0x134 & 0x20) != 0x20) {
            const float distance = F(std::sqrt(squares(v.position, position)));

            if (&v != &caused && distance < nearest) nearest = distance;

            if (distance < 15.0f) {
                float force = 1.0f;
                if (distance > 5.0f) force = F(1.0 - (D(distance) - 5.0f) * D(0.1f));

                double scaled = force;
                if (v.is_computer()) {
                    const double mult = v.unk0x0c == 0 ? D(sim.route.easy_computer_explosion_mult)
                                                       : D(sim.route.computer_explosion_mult);
                    scaled = mult * force;
                    v.unk0x464 = 120;
                    v.unk0x470 = 0;
                    v.unk0x474 = 0;
                }

                force = F(D(sim.route.frame_time) * scaled * 60.0f);
                v.set_value(0x139, x87::ftol((-D(sim.route.unk0x10f0) * 5.0f) * D(force)));

                for (float* axis : {&v.spin.x, &v.spin.y, &v.spin.z}) {
                    const int r = sim.random.range(-10, 10);
                    *axis = F(D(*axis) + (static_cast<double>(r) * kDegree) * D(force));
                }
            }
        }
    }

    if (nearest < 15.0f && caused.is_human()) {
        const unsigned count = sound == 0xbca ? 10u : 8u;  // a rocket has more to say than a bomb
        sim.sound.start(kExplosionSounds[sim.random.step() % count]);
    }
}

// 0x00419650
void Weapon::start_turbo(RaceSim& sim) {
    SimModel& m = model_of(sim, model);
    m.load(sim.track_assets, "turboX", "turbo1X", "turbo2X");
    m.transparent_parts = ~0u;
    m.stipple_parts = ~0u;
    m.rotation.z = 0.0f;
    m.frame = 0;

    Vehicle& v = sim.vehicles[static_cast<std::size_t>(vehicle)];
    const Vec3 dir = direction(v);
    const double behind = D(sim.car_types[static_cast<std::size_t>(v.type)].length) * -0.5f;
    position.x = F(D(dir.x) * behind);
    position.y = F(D(dir.y) * behind);
    position.z = F(D(dir.z) * behind);
    position.x = F(D(v.position.x) + position.x);
    position.y = F(D(v.position.y) + position.y);
    position.z = F(D(v.position.z) + position.z);
    m.position = position;
    state = 1;
    timer = -1;

    if (v.is_human()) {
        sim.sound.start(0xbcd);
        if (sim.random.step() % 100 < 10) sim.sound.start(0xcfe);
    }

    v.unk0xc4 |= 1;
}

// 0x00419790
void Weapon::update_turbo(RaceSim& sim) {
    SimModel& m = model_of(sim, model);
    if (state == 1) {
        if (sim.frame_flag(2)) {
            m.frame++;
            if (!m.has_texture() || m.frame == static_cast<std::uint32_t>(m.texture_frames)) {
                m.clear();
                timer = -1;
                state = 2;
            }
        }
    } else if (state == 2) {
        sim.vehicles[static_cast<std::size_t>(vehicle)].unk0xc4 &= ~1;
        timer = 1;
        state = 3;
    }
}

// 0x00419820
void Weapon::fire_rocket(RaceSim& sim) {
    SimModel& m = model_of(sim, model);
    const std::string name = std::string(kNames[type]) + "X";
    m.load(sim.track_assets, name.c_str(), nullptr, nullptr);
    timer = 600;
    state = 1;
    const Vehicle& v = sim.vehicles[static_cast<std::size_t>(vehicle)];
    m.frame = 0;
    position = direction(v);
    m.rotation = Vec3{0.0f, 0.0f, -x87::atan2_f(position.y, position.x)};
    const double length = D(sim.car_types[static_cast<std::size_t>(v.type)].length);
    position.x = F(D(position.x) * length);
    position.y = F(D(position.y) * length);
    position.z = F(D(position.z) * length);
    position.x = F(D(v.position.x) + position.x);
    position.y = F(D(v.position.y) + position.y);
    position.z = F(D(v.position.z) + position.z);
    sim.sound.start_at(0xbc9, position.x, position.y, position.z);
    waypoint = static_cast<unsigned>(v.waypoint);

    const int fuse = sim.track_assets.fuse_part(name);
    m.transparent_parts = fuse ? 1u << fuse : 0u;
    m.stipple_parts = 0;
}

// 0x00419970
void Weapon::update_rocket(RaceSim& sim) {
    target = -1;
    const Vehicle& own = sim.vehicles[static_cast<std::size_t>(vehicle)];
    for (const Vehicle& v : sim.vehicles) {
        if (&v != &own && (v.unk0x134 & 0x20) != 0x20) {
            if (target < 0 || v.rank < sim.vehicles[static_cast<std::size_t>(target)].rank) target = v.index;
        }
    }
    if (target < 0) target = vehicle;

    SimModel& m = model_of(sim, model);
    switch (state) {
        case 2:
            if (sim.frame_flag(4)) m.frame++;
            if (!m.has_texture() || m.frame == static_cast<std::uint32_t>(m.texture_frames)) {
                m.clear();
                timer = 1;
            }
            break;
        case 1: {
            if (sim.frame_flag(4)) m.frame++;

            const int surface = sim.grid.get_type(position);
            int point = sim.route.points[waypoint];
            if (surface == point) {
                waypoint++;
                if (waypoint >= static_cast<unsigned>(sim.route.count)) {
                    waypoint = static_cast<unsigned>(sim.route.loop);
                    point = sim.route.points[waypoint];
                }
            }

            // the goal is the pivot of the part of the way, or the target when that is nearer; the distance to the
            // part is measured from the differences stored as floats
            const Vec3& pivot = sim.track_model.parts[static_cast<std::size_t>(point)].pivot;
            const Vec3& aim = sim.vehicles[static_cast<std::size_t>(target)].position;
            const double to_x = D(aim.x) - position.x;
            const double to_y = D(aim.y) - position.y;
            const double target_distance = std::sqrt(to_x * to_x + to_y * to_y);
            const float pivot_y = F(D(pivot.y) - position.y);
            const float pivot_x = F(D(pivot.x) - position.x);
            const double pivot_distance = std::sqrt(D(pivot_x) * pivot_x + D(pivot_y) * pivot_y);
            const bool use_target = !(pivot_distance <= target_distance);
            const double goal_x = (use_target ? D(aim.x) : D(pivot.x)) - position.x;
            const double goal_y = (use_target ? D(aim.y) : D(pivot.y)) - position.y;

            float& rotation = m.rotation.z;
            double angle = -x87::plus_atan2(D(rotation), goal_y, goal_x);
            while (angle > kPi) angle -= kTwoPi;
            while (angle < -kPi) angle += kTwoPi;

            const double turned = angle * D(sim.route.frame_time) * 6.0f + D(rotation);
            rotation = F(turned);

            const float speed = F(D(sim.route.frame_time) * 90.0f);
            velocity.x = F(x87::times_cos(-turned, speed));
            velocity.y = F(x87::times_sin(-D(rotation), speed));
            velocity.z = 0.0f;
            position.x = F(D(velocity.x) + position.x);
            position.y = F(D(velocity.y) + position.y);

            float height = F((sim.grid.get_height_exact(position) + 1.0f) - D(position.z));

            const double hit_x = D(aim.x) - position.x;
            const double hit_y = D(aim.y) - position.y;
            const bool near_target = std::sqrt(hit_x * hit_x + hit_y * hit_y) < 5.0f;

            if (timer != 1 && !(height > 5.0f) &&
                (surface >= 0x100 || sim.route.surfaces[static_cast<std::size_t>(surface)]) && !near_target) {
                double rise = D(height) + 4.0f;
                rise = rise >= 5.0f ? 5.0 : (rise > -0.25f ? rise : D(-0.25f));
                position.z = F(rise + D(position.z));
                if (sim.frame_flag(2)) {
                    const float length = std::hypot(sim.track_assets.rocket_min_x, sim.track_assets.rocket_min_y);
                    const float heading = -rotation;
                    const Vec3 from{position.x - std::cos(heading) * length, position.y - std::sin(heading) * length,
                                    position.z};
                    trail.add(&from, velocity, true);
                }
            } else {
                trail.clear();
                target = -1;
                m.load(sim.track_assets, "boomX", "boomX", "boomX_");
                timer = -1;
                state = 2;
                m.transparent_parts = ~0u;
                m.stipple_parts = ~0u;
                m.rotation.z = 0.0f;
                m.frame = 0;
                explode(sim, 0xbca, vehicle, position);
            }

            m.position = position;
            break;
        }
        default:
            break;
    }
}

// 0x00419df0
void Weapon::start_bubble(RaceSim& sim) {
    SimModel& m = model_of(sim, model);
    m.transparent_parts = 0;
    m.stipple_parts = 0;
    m.rotation.z = 0.0f;
    m.frame = 0;
    m.own_part = 2;
    m.part_rotation = Vec3{0.0f, 0.0f, 0.0f};
    m.pose_frame = 0;
    m.color = rgb_color(0, 50, 0);  // g_weaponColors[0]
    m.part_color = rgb_color(0, 50, 0);

    Vehicle& v = sim.vehicles[static_cast<std::size_t>(vehicle)];
    position = v.position;
    m.position = position;
    state = 0;
    unk0x0c = 0;
    timer = 600;
    v.unk0x134 |= 0x20;
    sound = v.is_human() ? 0xbce : 0;
    sim.sound.start(sound, true, 100);
}

// 0x00419ee0
void Weapon::update_bubble(RaceSim& sim) {
    if (state < 4) {
        Vehicle& v = sim.vehicles[static_cast<std::size_t>(vehicle)];
        if (timer == 1) {
            model_of(sim, model).clear();
            v.unk0x134 &= ~0x20;
            if (sound) sim.sound.stop(sound);
            state = 4;
        }
    }
}

// 0x00419f40
void Weapon::start_oil(RaceSim& sim) {
    state = 1;
    timer = 60;

    const Vehicle& v = sim.vehicles[static_cast<std::size_t>(vehicle)];
    const Vec3 dir = direction(v);
    const double behind = D(sim.car_types[static_cast<std::size_t>(v.type)].length) * -0.5f;
    position.x = F(D(dir.x) * behind);
    position.y = F(D(dir.y) * behind);
    position.z = F(D(dir.z) * behind);
    position.x = F(D(v.position.x) + position.x);
    position.y = F(D(v.position.y) + position.y);
    position.z = F(D(v.position.z) + position.z);
    position.z = F(sim.grid.get_height_exact(position) + D(0.1f));

    SimModel& m = model_of(sim, model);
    m.position = position;
    m.rotation = Vec3{0.0f, 0.0f, 0.0f};
    m.transparent_parts = 0;
    m.stipple_parts = 0;
    state = 2;
    timer = -1;
}

// 0x0041a030: state 1 is never entered (StartOil goes straight to state 2), its fall is left out
void Weapon::update_oil(RaceSim& sim) {
    SimModel& m = model_of(sim, model);
    switch (state) {
        case 2:
            m.clear();
            m.load(sim.track_assets, "splashX", nullptr, nullptr);
            m.transparent_parts = ~0u;
            m.frame = 0;
            state = 3;
            timer = -1;
            if (sim.vehicles[static_cast<std::size_t>(vehicle)].is_human()) sim.sound.start(0xbd1);
            break;
        case 3:
            if (sim.frame_flag(2)) {
                m.frame++;
                if (m.frame == 20) {
                    state = 4;
                    timer = 180;
                }
            }
            break;
        case 4:
            if (timer == 1) {
                state = 5;
                timer = -1;
            }
            break;
        case 5:
            if (sim.frame_flag(2)) {
                m.frame++;
                if (m.frame >= static_cast<std::uint32_t>(m.texture_frames)) {
                    m.clear();
                    state = 6;
                    timer = 1;
                }
            }
            break;
        default:
            break;
    }
}

// 0x0041a360
void Weapon::draw_oil(RaceSim& sim) {
    if (state >= 3) {
        for (Vehicle& v : sim.vehicles) {
            if (v.index != vehicle && std::sqrt(squares(v.position, position)) < 7.0f) {
                target = v.index;
                if ((v.unk0x134 & 0x20) != 0x20) {
                    if (v.is_human() && v.spin_time <= 0) sim.sound.start(kOilSounds[sim.random.step() % 3]);
                    v.spin_around(90);
                }
            }
        }
    }
}

// 0x0041a450
void Weapon::start_octopus() {
    timer = 240;
    target = -1;
    state = 0;
    sound = 0;
}

// 0x0041a470
void Weapon::update_octopus(RaceSim& sim) {
    if (!state && timer == 1) {
        if (sound) sim.sound.stop(sound);
        state = 1;
    }
}

// 0x0041a4a0: the arcs between the octopus and the vehicles near it, and the shock they give
void Weapon::draw_octopus(RaceSim& sim) {
    const Vehicle& own = sim.vehicles[static_cast<std::size_t>(vehicle)];
    int caught = 0;

    for (Vehicle& v : sim.vehicles) {
        if (v.index != vehicle && std::sqrt(squares(v.position, own.position)) < 25.0f) {
            caught++;
            target = v.index;

            const float rise = (v.position.z - own.position.z) * (1.0f / 3.0f);
            for (int n = 0; n < 2; n++) {
                const unsigned shade = sim.random.step() & 3;
                if (!shade) continue;
                Arc arc;
                arc.shade = static_cast<int>(shade);
                Vec3 at = own.position;
                arc.points[0] = at;
                for (int k = 4; k > 1; k--) {
                    const float x = v.position.x - at.x;
                    const float y = v.position.y - at.y;
                    const float length = std::hypot(x, y) / static_cast<float>(k);
                    const float angle = std::atan2(y, x) + ((sim.random.step() & 1) ? 0.3926991f : -0.3926991f);
                    at.x += std::cos(angle) * length;
                    at.y += std::sin(angle) * length;
                    arc.points[static_cast<std::size_t>(5 - k)] = at;
                    at.z += rise;
                }
                arc.points[4] = v.position;
                sim.weapons.arcs.push_back(arc);
            }

            if ((v.unk0x134 & 0x20) != 0x20) v.shock(15);
        }
    }

    if (!caught) {
        for (int n = 0; n < 2; n++) {
            const unsigned shade = sim.random.step() & 3;
            if (!shade) continue;
            Arc arc;
            arc.shade = static_cast<int>(shade);
            arc.ring = true;
            float angle = static_cast<float>(static_cast<double>(sim.random.step() % 45) * kDegree);
            for (Vec3& p : arc.points) {
                p = own.position;
                p.x += std::cos(angle) * 3.0f;
                p.y += std::sin(angle) * 3.0f;
                p.z += static_cast<float>(sim.random.step() % 100) * 0.01f + 0.2f;
                angle += 1.2566371f;
            }
            sim.weapons.arcs.push_back(arc);
        }
    }

    if (!state && own.is_human()) {
        const int wanted = caught ? 0xbd0 : 0xbcf;
        if (wanted != sound) {
            if (sound) sim.sound.stop(sound);
            sound = wanted;
        }
        sim.sound.update(sound, true, 100);
    }
}

// 0x0041a8d0
bool Weapon::start(RaceSim& sim, int vehicle_index, int weapon_type) {
    stop(sim);
    model = sim.add_model();
    if (model < 0) return false;

    vehicle = vehicle_index;
    type = weapon_type;
    state = 0;
    trail.clear();
    switch (type) {
        case 1:
            start_turbo(sim);
            break;
        case 2:
            fire_rocket(sim);
            break;
        case 3:
            drop(sim);
            break;
        case 5:
            start_bubble(sim);
            break;
        case 4:
            start_oil(sim);
            break;
        case 7:
            start_octopus();
            break;
        default:
            stop(sim);
            break;
    }
    return true;
}

// 0x0041a9a0
void Weapon::stop(RaceSim& sim) {
    type = 0;
    state = 0;
    trail.clear();
    if (model >= 0) {
        sim.remove_model(model);
        model = -1;
    }
}

// 0x0041a9e0
void Weapon::update(RaceSim& sim) {
    if (timer > 0) {
        timer--;
        if (timer == 0) {
            stop(sim);
            return;
        }
    }

    switch (type) {
        case 1:
            update_turbo(sim);
            break;
        case 2:
            update_rocket(sim);
            break;
        case 3:
            update_drop(sim);
            break;
        case 5:
            update_bubble(sim);
            break;
        case 4:
            update_oil(sim);
            break;
        case 7:
            update_octopus(sim);
            break;
        default:
            break;
    }
}

// 0x0041ab50
void WeaponList::clear(RaceSim& sim) {
    for (Weapon& w : items) {
        if (w.type) w.stop(sim);
    }
}

// 0x0041ab80
bool WeaponList::use(RaceSim& sim, int vehicle, int type) {
    for (Weapon& w : items) {
        if (!w.type) return w.start(sim, vehicle, type);
    }
    return false;
}

// 0x0041abb0
bool WeaponList::is_using(int vehicle) const {
    for (const Weapon& w : items) {
        if (w.type && w.vehicle == vehicle) return true;
    }
    return false;
}

// 0x0041abe0
void WeaponList::update(RaceSim& sim) {
    for (Weapon& w : items) {
        if (w.type) w.update(sim);
    }
}

// 0x0041ac50: the sparks are in the race picture. The original picks what a shocked driver says with a random number
// when the sound card is free, which the engine cannot repeat: the frame counter picks here.
void WeaponList::draw(RaceSim& sim) {
    arcs.clear();
    for (Weapon& w : items) {
        switch (w.type) {
            case 7:
                w.draw_octopus(sim);
                break;
            case 4:
                w.draw_oil(sim);
                break;
            default:
                break;
        }
    }

    bool caught = false;
    bool skids = false;
    for (const Vehicle& v : sim.vehicles) {
        if (!v.is_human()) continue;
        if (v.bubble_shock_time > 0 || v.shock_time > 0 || v.red_shock_time > 0) {
            caught = true;
        } else if (v.spin_time > 0) {
            skids = true;
        }
    }
    if (caught) {
        if (!trap_sound) trap_sound = kTrapSounds[sim.frames % 6];
        sim.sound.update(trap_sound, false, 100);
    } else if (trap_sound) {
        sim.sound.stop(trap_sound);
        trap_sound = 0;
    }
    if (skids) {
        sim.sound.update(0xbd2, true, 100);
    } else if (skidding) {
        sim.sound.stop(0xbd2);
    }
    skidding = skids;
}

}  // namespace funk::sim
