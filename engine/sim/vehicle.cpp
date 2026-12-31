// The rules, the input and the computer driver of a vehicle (src/sim/vehicle.cpp). Sounds are only asked for
// (RaceSim::sound), and every call of the random generators that picks a sound stays, so the numbers the physics sees
// are the same.
#include <cctype>
#include <cmath>
#include <cstdio>

#include "gfx/camera.h"
#include "sim/race_sim.h"
#include "sim/x87.h"

namespace funk::sim {

namespace {

inline double D(float v) {
    return v;
}
inline float F(double v) {
    return static_cast<float>(v);
}

// what is said at the finish line and when a lap is over (src/sim/vehicle.cpp, from 0x00462f90)
constexpr int kBadSounds[5] = {0xcdd, 0xcde, 0xcdf, 0xce0, 0xce1};
constexpr int kWinSounds[8] = {0xccb, 0xccc, 0xccd, 0xcce, 0xccf, 0xcc8, 0xcc4, 0xcd0};  // g_firstSounds is the same
constexpr int kLastSounds[3] = {0xce3, 0xce4, 0xce5};
constexpr int kCloseSounds[2] = {0xcc9, 0xcca};
constexpr int kLeadSounds[2] = {0xca6, 0xcc5};
constexpr int kLostSounds[2] = {0xcf0, 0xcf1};
struct LapSounds {
    unsigned count;
    int sounds[4];
};
constexpr LapSounds kLapSounds[7] = {{4, {0xc85, 0xc86, 0xc87, 0xc88}},
                                     {2, {0xc89, 0xc8a}},
                                     {1, {0xc8b}},
                                     {1, {0xc8c}},
                                     {1, {0xc8d}},
                                     {1, {0xc8e}},
                                     {1, {0xc8f}}};
// a driver with one of these names is announced under it, `other` = 0: there is only one sound
struct NameSounds {
    const char* name;
    int sound;
    int other;
};
constexpr NameSounds kNameSounds[] = {{"Jaz", 0xcab, 0xcac},   {"Turlo", 0xcad, 0xcae}, {"Cameron", 0xcaf, 0},
                                      {"Rayla", 0xcb0, 0},     {"Ski", 0xcb1, 0},       {"Servo", 0xcb2, 0xcb3},
                                      {"Sarge", 0xcb4, 0xcb5}, {"Ace", 0xcb6, 0xcb7},   {"Cyberfish", 0xcb8, 0},
                                      {"Racer XXL", 0xcb9, 0}, {"Endo", 0xcba, 0xcbb},  {"Herb", 0xcbc, 0},
                                      {"Louie", 0xcbd, 0},     {"Flash", 0xcbe, 0},     {"Tony", 0xcbf, 0}};

// _strcmpi of the original
bool equal_ignoring_case(const std::string& a, const char* b) {
    std::size_t i = 0;
    for (; i < a.size() && b[i]; i++) {
        if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i]))) {
            return false;
        }
    }
    return i == a.size() && !b[i];
}

// 0x00421d70 Matrix3::Rotate as think calls it: the sine and the cosine are stored
void turn_by(Matrix3& m, float angle) {
    const float sine = x87::sin_f(angle);
    const float cosine = x87::cos_f(angle);
    for (const std::size_t i : {std::size_t{0}, std::size_t{2}, std::size_t{6}}) {
        const float a = m[i];
        const float b = m[i + 1];
        m[i] = F(D(a) * cosine - D(sine) * b);
        m[i + 1] = F(D(cosine) * b + D(a) * sine);
    }
}

Vec3 way_between(const Vec3& from, const Vec3& to) {
    return Vec3{F(D(to.x) - from.x), F(D(to.y) - from.y), F(D(to.z) - from.z)};
}

constexpr float kLaneWidth = 3.6000001f;

// Part of think (0x00420570): the nearest human vehicle less than 36 ahead in the lane of `self`, `along_way` turns x
// into the direction it steers to. The distances stay in the register.
const Vehicle* human_ahead(const Vehicle& self, const Matrix3& along_way) {
    const auto magnitude = [](const Vec3& v) { return std::sqrt(D(v.z) * v.z + D(v.y) * v.y + D(v.x) * v.x); };
    const auto distance_to = [&self](const Vehicle& other) {
        const double x = D(other.position.x) - self.position.x;
        const double y = D(other.position.y) - self.position.y;
        const double z = D(other.position.z) - self.position.z;
        return std::sqrt(x * x + y * y + z * z);
    };
    const Vehicle* nearest = nullptr;
    for (const Vehicle& other : self.sim->vehicles) {
        if (other.index == self.index || !other.is_human()) continue;
        const Vec3 way = way_between(self.position, other.position);
        if (!(magnitude(way) < 36.0f)) continue;
        const Vec3 offset = apply_matrix(way, along_way);
        const double across = std::fabs(D(offset.y));
        const bool in_lane = offset.x > across && across < kLaneWidth;
        // the turned offset is what the original compares with the way to the nearest one so far
        if (in_lane && (!nearest || magnitude(offset) < distance_to(*nearest))) nearest = &other;
    }
    return nearest;
}

// Part of OnStep: GHOST gives the immunity of the bubble and takes it back, also from a bubble that still runs.
void update_ghost(Vehicle& v) {
    if (v.sim->cheats.ghost) {
        v.unk0x134 |= 0x20;
    } else if (v.ghost) {
        v.unk0x134 &= ~0x20;
    }
    v.ghost = v.sim->cheats.ghost;
}

// Part of OnStep: with WAR a vehicle always has a rocket.
void update_war(Vehicle& v) {
    if (!v.pickup.type && v.sim->cheats.war && !v.sim->weapons.is_using(v.index)) v.pickup.fill(2);
}

bool ahead_at_finish(const Vehicle& other, const Vehicle& self) {
    const RaceSim& sim = *self.sim;
    if (sim.race.type == 3 && other.view_time > self.score) return true;
    if (other.view_laps > self.lap ||
        (other.view_laps == self.lap && static_cast<unsigned>(other.view_time) < sim.race_time)) {
        return true;
    }
    return other.index < self.index && other.view_laps == self.lap &&
           static_cast<std::uint32_t>(other.view_time) == sim.race_time;
}

unsigned place_at_finish(const Vehicle& self) {
    const RaceSim& sim = *self.sim;
    unsigned place = 1;
    for (const Vehicle& other : sim.vehicles) {
        if (other.index == self.index) continue;
        if (other.is_finished()) {
            if (ahead_at_finish(other, self)) place++;
        } else if (sim.race.type == 0 && other.lap >= self.lap) {
            place++;
        }
    }
    return place;
}

// the sound of the place at the end of a race over laps
void place_sound_after_laps(Vehicle& v) {
    RaceSim& sim = *v.sim;
    if (v.rank <= 1) {
        v.winner_sound();
        return;
    }
    int gap = 0;
    for (const Vehicle& other : sim.vehicles) {
        if (other.rank == v.rank - 1) {
            gap = v.view_time - other.view_time;
            break;
        }
    }
    if (v.rank == 3) {
        if (sim.random.step() % 100 < 50) sim.sound.start(kBadSounds[sim.random.step() % 5]);
    } else if (v.rank == 4 && gap >= 180) {
        if (sim.random.step() % 100 < 50) sim.sound.start(kLastSounds[sim.random.step() % 3]);
    }
}

// the sound of the place at the end of an open end race
void place_sound_open_end(Vehicle& v) {
    RaceSim& sim = *v.sim;
    if (v.rank <= 1) {
        sim.sound.start(kWinSounds[sim.random.step() & 7]);
    } else if (v.rank >= 3 && sim.random.step() % 100 < 50) {
        sim.sound.start(kBadSounds[sim.random.step() % 5]);
    }
}

// the picture and sound of the lap; a spoken number of laps left takes a random one of its sounds
void show_lap(Vehicle& v) {
    RaceSim& sim = *v.sim;
    const unsigned laps = static_cast<unsigned>(sim.race.laps);
    const unsigned left = laps - v.lap;
    char name[20] = "lap";  // the picture without a number, from lap 11 on
    if (left == 1) {
        std::snprintf(name, sizeof name, "lap_fin");
    } else if (v.lap + 1 <= 10) {
        std::snprintf(name, sizeof name, "lap_%02u", v.lap + 1);
    }
    v.show_picture("lap", name);
    sim.sound.start(left == 1 ? 0xbbb : 0xbb9);
    if ((left == 1 || v.lap == laps / 3 || v.lap == laps / 2) && left >= 1 && left <= 7) {
        const LapSounds& said = kLapSounds[left - 1];
        sim.sound.start(said.sounds[sim.random.step() % said.count]);
    }
}

// the announcement of a new leader: a random choice for the own lead and for some named drivers
void announce_new_leader(Vehicle& v) {
    RaceSim& sim = *v.sim;
    const Vehicle* leader = &v;
    for (const Vehicle& other : sim.vehicles) {
        if (other.is_finished()) {
            leader = nullptr;
            break;
        }
        if (other.rank < leader->rank) leader = &other;
    }
    if (leader && leader != sim.leader) {
        if (leader == &v) {
            sim.sound.start(kLeadSounds[sim.random.step() & 1]);
        } else {
            // g_nameSounds: the names with a second sound roll for it
            for (const NameSounds& named : kNameSounds) {
                if (equal_ignoring_case(leader->view_name, named.name)) {
                    sim.sound.start(((sim.random.step() & 1) && named.other) ? named.other : named.sound);
                    break;
                }
            }
        }
    }
    sim.leader = leader;
}

}  // namespace

// WinnerSound (inline in Finish): a close second place or a clear win
void Vehicle::winner_sound() {
    for (const Vehicle& other : sim->vehicles) {
        if (!other.is_finished() && other.lap == static_cast<unsigned>(sim->race.laps - 1) &&
            other.waypoint == sim->route.count - 1) {
            sim->sound.start(kCloseSounds[sim->random.step() & 1]);
            return;
        }
    }
    sim->sound.start(kWinSounds[sim->random.step() & 7]);
}

// 0x0041deb0: the vehicle is over the line
void Vehicle::finish() {
    if (is_finished()) return;

    const unsigned rank_no = place_at_finish(*this);
    if (rank != rank_no) rank = rank_no;

    view_flags |= 1;
    view_rank = static_cast<int>(rank);
    unk0x134 &= ~0x40;
    static constexpr const char* kRankNames[4] = {"first", "second", "third", "forth"};  // g_rankNames
    show_picture("finish", kRankNames[(rank - 1) & 3]);

    switch (sim->race.type) {
        case 3:
            view_time = score;
            break;
        case 1:
            view_time = static_cast<int>(sim->race_time);
            view_laps = static_cast<unsigned>(sim->race.laps);
            if (is_human()) {
                place_sound_after_laps(*this);
                sim->end_delay = 180;
            } else if (sim->race.mode == 4) {
                sim->end_delay = 180;
            }
            break;
        case 0:
            view_time = static_cast<int>(sim->race_time);
            view_laps = lap;
            if (is_human()) {
                place_sound_open_end(*this);
                sim->end_delay = 180;
            }
            break;
        default:
            break;
    }
}

// 0x0041e2b0
void Vehicle::count_lap() {
    if (is_finished()) return;

    lap++;

    if (sim->race.type == 1) {
        if (lap >= static_cast<unsigned>(sim->race.laps)) {
            finish();
        } else if (is_human()) {
            show_lap(*this);
        } else {
            sim->sound.start_at(0xbb9, position.x, position.y, position.z);
        }
    } else if (sim->race.type == 0) {
        if (sim->open_end == 0) {
            finish();
        } else if (is_human()) {
            sim->sound.start(0xbb9);
        } else {
            sim->sound.start_at(0xbb9, position.x, position.y, position.z);
        }
    }

    if (is_human() && sim->race.mode != 2) announce_new_leader(*this);
}

// 0x0041e5e0
void Vehicle::enter_part(int part) {
    // a part with a task starts it, the task runs in the next frame of the script
    const TrackPart* entered = sim->track_parts.get(part);
    if (entered && entered->task) sim->script.start_task(entered->task);

    switch (sim->race.type) {
        case 3:
            if (part == sim->route.score_part) unk0x134 |= 4;
            break;
        case 0:
        case 1:
            if (part == sim->route.points[static_cast<std::size_t>(waypoint) % sim->route.points.size()]) {
                if ((unk0x134 & 0x40) == 0x40) {
                    unk0x134 &= ~0x40;
                    sim->picture_of(*this).clear();  // the arrow goes
                }
                progress_frame = static_cast<int>(sim->frames);
                drive_frame = static_cast<int>(sim->frames);
                previous_waypoint = waypoint;
                waypoint++;

                if (static_cast<unsigned>(waypoint) >= static_cast<unsigned>(sim->route.count)) {
                    waypoint = sim->route.loop;
                    count_lap();
                }
            }
            break;
        default:
            break;
    }
}

// 0x0041e6d0
void Vehicle::load_ai(const IniFile& ini) {
    ai_throttle = ini.get_float("AI", "AIThrottle", 1.0f);
    ai_delay = ini.get_int("AI", "AIDelay", 0);
    unk0x464 = 0;
    unk0x470 = 0;
    unk0x474 = 0;
    load_driving(ini, "AI");
}

// 0x0041e750
void Vehicle::load_driving(const IniFile& ini, const char* section) {
    throttle_bleed_wheel_thresh = ini.get_float(section, "ThrottleBleedWheelThresh", throttle_bleed_wheel_thresh);
    throttle_bleed_wheel_amount = ini.get_float(section, "ThrottleBleedWheelAmount", throttle_bleed_wheel_amount);
    max_throttle_accel = ini.get_float(section, "MaxThrottleAccel", max_throttle_accel);
    dir_to_wheel_ratio = ini.get_float(section, "DirToWheelRatio", dir_to_wheel_ratio);
    corner_cut_amount = ini.get_float(section, "CornerCutAmount", corner_cut_amount);
}

// 0x0041e7f0 Vehicle::OnInput: the control messages of the frame. ControlMap reports a held key every frame and a
// released one once with 0; of Accelerate and Brake, and of TurnLeft and TurnRight, only the first held one counts.
void Vehicle::on_input(const DriverKeys& keys) {
    unk0x134 &= ~0x10;

    // With the GamePad switch an input counts as 1 above 0.1, else as 0. The original makes the result from an int, so
    // it has no -0 then.
    const bool digital = sim != nullptr && sim->game_pad;
    const auto towards = [digital](float value, int sign) {
        if (digital) return static_cast<float>(value > 0.1f ? sign : 0);
        return sign < 0 ? -value : value;
    };

    if (keys.accelerate) {
        throttle = towards(keys.accelerate_value, 1);
        throttle_key = 1;
    } else if (keys.brake) {
        throttle = towards(keys.brake_value, -1);
        throttle_key = 2;
    } else if (throttle_key) {
        throttle = towards(0.0f, throttle_key == 2 ? -1 : 1);  // the release of Brake sets -value
        throttle_key = 0;
    }

    if (keys.left) {
        wheel = towards(keys.left_value, -1);
        wheel_key = 3;
    } else if (keys.right) {
        wheel = towards(keys.right_value, 1);
        wheel_key = 4;
    } else if (wheel_key) {
        wheel = towards(0.0f, wheel_key == 3 ? -1 : 1);
        wheel_key = 0;
    }

    if (keys.fire) unk0x134 |= 0x10;
}

// 0x0041e9f0 Vehicle::OnStep
void Vehicle::on_step() {
    update_ghost(*this);
    unk0x134 &= ~4;

    float throttle_in = 0.0f;
    float wheel_in = 0.0f;
    bool fire = false;
    switch (control) {
        case 2:
            think(&throttle_in, &wheel_in, &fire);
            if (fire) unk0x134 |= 0x10;
            break;
        case 0:
            throttle_in = throttle;
            wheel_in = -wheel;
            break;
        default:
            break;  // 1, steering by screen direction with any device (Trick1), is not built
    }

    set_throttle(throttle_in);
    set_wheel(wheel_in);

    if (!(unk0x134 & 8) && sim->running) {
        unk0x004234b0();
        sim->update_engine_sound(*this);  // UpdateEngineSound (0x0040c540)
    } else {
        drive_frame = static_cast<int>(sim->frames);
    }

    pickup.use(*sim, *this, (unk0x134 & 0x10) == 0x10);
    update_war(*this);

    update_sway();
    update_effects();

    if ((unk0x134 & 0x80) == 0x80 && sim->frame_flag(3)) {
        // Billboard::Next: true when the animation starts over
        if (splash_frames <= 0 || ++splash_frame >= splash_frames) splash_frame = 0;
        if (splash_frame == 0) unk0x134 &= ~0x80;
    }

    if (!(unk0x134 & 0x40)) {
        if (!sim->running) progress_frame = static_cast<int>(sim->frames);
        // a human vehicle that has not got on for a while gets the arrow
        if (is_human() && !is_finished() && sim->frames > static_cast<std::uint32_t>(progress_frame + 180)) {
            show_picture("arrow", nullptr);
            sim->picture_of(*this).flags &= ~4u;  // it stands in the world, not fixed to the view
            unk0x134 |= 0x40;
        }
    }

    if ((unk0x134 & 0x40) == 0x40) {
        if (sim->frames == static_cast<std::uint32_t>(progress_frame + 360) && load.x > 0.1f) {
            sim->sound.start(kLostSounds[sim->random.step() & 1]);
        }
    }
    step_picture();

    const int part = sim->track_parts.find_at(sim->track_model, position);
    if (part) enter_part(part);

    pickup.collect(*sim, *this);
}

// 0x0041fb90
void Vehicle::update_progress() {
    progress = F(D(static_cast<float>(lap)) * 1000.0f + static_cast<double>(static_cast<unsigned>(waypoint)));

    if (sim->route.count > 1) {
        int previous = waypoint - 1;
        if (previous < 0) previous = sim->route.count - 1;

        const Vec3 last = sim->route.get_point(previous, 0.0f);
        const Vec3 next = sim->route.get_point(waypoint, 0.0f);
        // after the machine code: leg_x and both lengths stay in the register
        const float y = F(D(next.y) - position.y);
        const float x = F(D(next.x) - position.x);
        const float leg_y = F(D(next.y) - last.y);
        const double leg_x = D(next.x) - last.x;
        const double done = std::sqrt(D(x) * x + D(y) * y);
        const double leg = std::sqrt(leg_x * leg_x + D(leg_y) * leg_y);
        double ratio = done / leg;

        if (ratio >= 1.0f) {
            ratio = 1.0f;
        } else if (ratio <= 0.0f) {
            ratio = 0.0f;
        }

        progress = F((1.0f - ratio) + progress);
    }
}

// 0x0041fd80
void Vehicle::update_sway() {
    Vec2 push;

    if ((unk0xc4 & 4) != 4 && sim->running) {
        const float side = load.x;
        const double angle = std::atan2(static_cast<double>(-side), static_cast<double>(-load.y)) + 1.5707963267948966;
        push.x = F(std::cos(angle));
        push.y = F(std::sin(angle));
        const float len = F(std::fabs(D(side)));
        push.x *= len;
        const float across = push.y;
        push.y = across * len;
    } else {
        push.x = 0.0f;
        push.y = 0.0f;
    }

    push.x -= sway.x;
    push.y -= sway.y;
    push.x -= sway_velocity.x;
    push.y -= sway_velocity.y;

    if (!(std::fabs(D(push.x)) < 1e-6 && std::fabs(D(push.y)) < 1e-6)) {
        const float raw_y = push.y;
        const float push_x = push.x;
        const float push_y = raw_y;
        const float scale =
            F(0.04f / D(F(std::sqrt(static_cast<double>(push_y) * push_y + static_cast<double>(push_x) * push_x))));
        push.x *= scale;
        const float y = push.y;
        push.y = y * scale;
    }

    sway_velocity.x += push.x;
    sway_velocity.y += push.y;
    sway.x += sway_velocity.x;
    sway.y += sway_velocity.y;
}

// 0x0041fea0: the flags of the surface, the splash and the dust behind the rear wheels
void Vehicle::update_effects() {
    const int surface =
        sim->route.surfaces[static_cast<std::size_t>(sim->grid.get_type(position)) % sim->route.surfaces.size()];

    if (surface == 2) {
        unk0x134 |= 0x100;
    } else {
        unk0x134 &= ~0x100;
    }

    if ((unk0xc4 & 4) != 4 && surface == 6) {
        const float level = sim->grid.height_at(sim->grid.get_index(position)) + 2.0f;

        if (position.z < level) {
            if (!(unk0x134 & 0x80)) {
                // a human vehicle plays the splash and one time in ten a second sound
                if (is_human()) {
                    sim->sound.start(0xbea);
                    if (sim->random.step() % 100 < 10) sim->sound.start(0xcff);
                }
                unk0x134 |= 0x80;
                splash_frame = 0;
                splash_position = Vec3{position.x, position.y, level};
            }
            sink(0x78);
        }
    }

    if (!(sim->frames & 1)) {
        if ((unk0x134 & 8) != 8 && is_moving() && wheel_parts[3] && wheel_parts[2]) {
            if (surface == 4 || surface == 3 || surface == 9) {
                // the dust: the speed of its puff is a random number
                Vec3 puff_speed;
                if (sim->running) {
                    const float back = static_cast<float>(sim->random.step() % 5) * -0.1f;
                    puff_speed = Vec3{matrix[0] * back, matrix[2] * back, matrix[6] * back};
                }
                add_dust(puff_speed);
                return;
            }
        }
        for (Trail& trail : trails) trail.add(nullptr, Vec3{}, true);
    }
}

// one puff behind each rear wheel, at the middle of the wheel
void Vehicle::add_dust(const Vec3& puff_speed) {
    const Model& model = sim->car_models[static_cast<std::size_t>(model_index)];
    Matrix3 turn = matrix;
    swap_axes(turn);
    for (std::size_t i = 0; i < trails.size(); i++) {
        const int part = wheel_parts[3 - i];
        if (part >= static_cast<int>(model.parts.size())) continue;
        const ModelPart& rim = model.parts[static_cast<std::size_t>(part)];
        const Vec3 center{(rim.min.x + rim.max.x) * 0.5f, (rim.min.y + rim.max.y) * 0.5f,
                          (rim.min.z + rim.max.z) * 0.5f};
        Vec3 at = transform(center, turn);
        at.x += position.x;
        at.y += position.y;
        at.z += position.z;
        trails[i].add(&at, puff_speed, true);
    }
}

// Part of think: a human vehicle in the way moves the aim. An easy computer goes around it, with HITME every computer
// heads for it. false: the way is free.
bool Vehicle::steer_by_human(float heading, Vec2& aim_flat) const {
    Matrix3 along_way{};
    set_identity(along_way);
    turn_by(along_way, 1.5707964f);
    turn_by(along_way, -heading);
    const Vehicle* human = human_ahead(*this, along_way);
    if (!human) return false;

    Vec3 offset = apply_matrix(way_between(position, human->position), along_way);
    if (!sim->cheats.hitme) {
        const double aside = offset.x < kLaneWidth ? offset.x : kLaneWidth;
        offset.y = F(offset.y > 0.0f ? offset.y - aside : offset.y + aside);
    }
    swap_axes(along_way);
    aim_flat = apply_matrix(Vec2{offset.x, offset.y}, along_way);
    return true;
}

// 0x00420570: where to steer to, how much to give gas
void Vehicle::think(float* throttle_out, float* wheel_out, bool* fire) {
    if (!sim->running) return;

    const Route& route = sim->route;
    const CarType& car = *car_type;

    // how far across the way the vehicle aims
    float part = F(D(static_cast<float>(ai_delay)) * 0.05f);
    if (unk0x0c == 0) {
        if (part >= 1.0f) {
            part = 1.0f;
        } else if (part <= 0.0f) {
            part = 0.0f;
        }
    } else {
        if (part >= 0.5f) {
            part = 0.5f;
        } else if (part <= 0.0f) {
            part = 0.0f;
        }
    }

    Vec3 aim_point = route.get_point(waypoint, part);
    Vec2 aim_flat{aim_point.x, aim_point.y};

    // no progress for a while: put back on the way
    // the frames are compared unsigned, as in the original
    if (sim->frames - static_cast<std::uint32_t>(drive_frame) > 600u) {
        Vec3 from = route.get_point(previous_waypoint, part);
        from.z = F(sim->grid.get_height_exact(from) + 12.0f);

        if (previous_waypoint == waypoint) {
            const Vec3 next = route.get_point(previous_waypoint + 1, part);
            aim_flat = Vec2{next.x, next.y};
        }

        unk0x00423120(from);
        set(from, aim_flat.x - from.x, aim_flat.y - from.y, 0.0f);
        unk0x004231a0(from);
        drive_frame = static_cast<int>(sim->frames);
    }

    aim_flat.x -= position.x;
    aim_flat.y -= position.y;
    float heading = x87::atan2_f(aim_flat.x, -D(aim_flat.y));
    if ((unk0x0c == 0 || sim->cheats.hitme) && steer_by_human(heading, aim_flat)) {
        heading = x87::atan2_f(aim_flat.x, -D(aim_flat.y));
    }

    aim.x = aim_flat.x;
    aim.y = aim_flat.y;
    aim.z = 0.0f;
    add(aim, position);

    // the own heading stays in the register at 64 bits; the turn is heading minus it, rounded once
    const double angle = std::asin(static_cast<double>(matrix[5]));
    double turn;
    if (!(std::fabs(angle - 90.0f) < 1e-6) && !(std::fabs(angle - -90.0f) < 1e-6)) {
        turn = x87::minus_atan2(heading, matrix[3], -D(matrix[2]));
    } else {
        turn = x87::minus_atan2(heading, matrix[0], matrix[1]);
    }
    while (turn > 3.141592653589793) turn -= 6.2831855f;
    while (turn < -3.141592653589793) turn += 6.2831855f;

    if (unk0x474 != 0.0f && (unk0x474 > 0.0f) != (turn > 0.0f)) unk0x474 = 0;

    if (--unk0x464 <= 0) {
        const float throttle_wanted = ai_throttle;
        unk0x470 = throttle_wanted;
        unk0x464 = ai_delay;
        const double wanted_wheel = turn * dir_to_wheel_ratio / car.turning;
        unk0x474 = F(wanted_wheel);

        if (ai_delay > 0) unk0x474 = F(wanted_wheel / (ai_delay + 1));

        float wheel_value = unk0x474;
        if (wheel_value >= 1.0f) {
            wheel_value = 1.0f;
        } else if (wheel_value <= -1.0f) {
            wheel_value = -1.0f;
        }
        unk0x474 = wheel_value;

        // slower through sharp bends
        if (std::fabs(D(unk0x474)) > throttle_bleed_wheel_thresh) {
            unk0x470 = F((1.0 - (std::fabs(D(unk0x474)) - throttle_bleed_wheel_thresh) * throttle_bleed_wheel_amount /
                                    (1.0 - throttle_bleed_wheel_thresh)) *
                         throttle_wanted);
        }

        // the throttle the body is pushed with at the moment
        // the difference stays in the register
        const double change = D(unk0x470) - load.x;
        unk0x470 = F(D(load.x) + (change < max_throttle_accel ? change : D(max_throttle_accel)));

        // what a computer vehicle does with the pickup it holds; every compare is made on the registers
        switch (pickup.type) {
            case 1:
                if (std::fabs(D(unk0x474)) < D(0.2f) &&
                    std::sqrt(D(aim_flat.y) * aim_flat.y + D(aim_flat.x) * aim_flat.x) > 60.0f)
                    *fire = true;
                break;
            case 2:
                if (rank > 1) {
                    const Vehicle* ahead = this;
                    for (const Vehicle& other : sim->vehicles) {
                        if (other.rank < rank) ahead = &other;
                    }
                    const double dx = D(ahead->position.x) - position.x;
                    const double dy = D(ahead->position.y) - position.y;
                    const double dz = D(ahead->position.z) - position.z;
                    if (std::fabs(D(unk0x474)) < D(0.2f) && std::sqrt(dx * dx + dy * dy + dz * dz) > 24.0f)
                        *fire = true;
                }
                break;
            case 3:
                for (const Vehicle& other : sim->vehicles) {
                    if (other.index == index) continue;
                    Vec3 offset;
                    set(offset, F(D(other.position.x) - position.x), F(D(other.position.y) - position.y),
                        F(D(other.position.z) - position.z));
                    offset = apply_matrix(offset, matrix);
                    if (D(offset.x) < -std::fabs(D(offset.y))) {
                        const double y = offset.y;
                        const double z = offset.z;
                        double sum = z * z;
                        sum += static_cast<double>(offset.x) * offset.x;
                        sum += y * y;
                        const double distance = std::sqrt(sum);
                        if (distance > 24.0f && distance < 120.0f) *fire = true;
                    }
                }
                break;
            case 4:
                if (std::fabs(D(unk0x474)) > 0.5) *fire = true;
                break;
            case 5:
                if ((unk0x134 & 0x20) != 0x20) *fire = true;
                break;
            case 7:
                for (const Vehicle& other : sim->vehicles) {
                    if (other.index == index) continue;
                    const double dx = D(other.position.x) - position.x;
                    const double dy = D(other.position.y) - position.y;
                    const double dz = D(other.position.z) - position.z;
                    if (std::sqrt(dx * dx + dy * dy + dz * dz) < 25.0f) *fire = true;
                }
                break;
            default:
                break;
        }
    }

    *throttle_out = unk0x470;
    *wheel_out = unk0x474;
}

}  // namespace funk::sim
