// The rules and the computer driver of a vehicle (src/sim/vehicle.cpp). The vehicles of this simulation are computer
// vehicles; the branches for a human player (input, pictures, sounds, the arrow) are left out. Every call of the
// random generators that stays reachable is kept.
#include <cmath>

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

}  // namespace

// 0x0041deb0: the vehicle is over the line
void Vehicle::finish() {
    if (is_finished()) return;

    unsigned rank_no = 1;
    for (const Vehicle& other : sim->vehicles) {
        if (other.index == index) continue;
        if (other.is_finished()) {
            if (sim->race.type == 3 && other.view_time > score) {
                rank_no++;
            } else if (other.view_laps > lap ||
                       (other.view_laps == lap && static_cast<unsigned>(other.view_time) < sim->race_time)) {
                rank_no++;
            } else if (other.index < index && other.view_laps == lap &&
                       static_cast<std::uint32_t>(other.view_time) == sim->race_time) {
                rank_no++;
            }
        } else if (sim->race.type == 0 && other.lap >= lap) {
            rank_no++;
        }
    }

    if (rank != rank_no) rank = rank_no;

    view_flags |= 1;
    view_rank = static_cast<int>(rank);
    unk0x134 &= ~0x40;

    switch (sim->race.type) {
        case 3:
            view_time = score;
            break;
        case 1:
            view_time = static_cast<int>(sim->race_time);
            view_laps = static_cast<unsigned>(sim->race.laps);
            // only a human vehicle sets the end delay and plays the winner sounds (with random choices)
            if (!is_computer())
                sim->end_delay = 180;
            else if (sim->race.mode == 4)
                sim->end_delay = 180;
            break;
        case 0:
            view_time = static_cast<int>(sim->race_time);
            view_laps = lap;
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
        if (lap >= static_cast<unsigned>(sim->race.laps)) finish();
        // the other branches only play sounds and pictures
    } else if (sim->race.type == 0) {
        if (sim->open_end == 0) finish();
    }
}

// 0x0041e5e0
void Vehicle::enter_part(int part) {
    // a part with a task starts it: the scripts do not run here
    switch (sim->race.type) {
        case 3:
            if (part == sim->route.score_part) unk0x134 |= 4;
            break;
        case 0:
        case 1:
            if (part == sim->route.points[static_cast<std::size_t>(waypoint) % sim->route.points.size()]) {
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

// 0x0041e9f0 Vehicle::OnStep, for control 2 (a computer driver)
void Vehicle::on_step() {
    unk0x134 &= ~4;

    float throttle_in = 0.0f;
    float wheel_in = 0.0f;
    think(&throttle_in, &wheel_in);

    set_throttle(throttle_in);
    set_wheel(wheel_in);

    if (!(unk0x134 & 8) && sim->running) {
        unk0x004234b0();
    } else {
        drive_frame = static_cast<int>(sim->frames);
    }
    // the pickup is empty

    update_sway();
    update_effects();

    if ((unk0x134 & 0x80) == 0x80 && sim->frame_flag(3)) {
        // Billboard::Next: true when the animation starts over
        if (splash_frames <= 0 || ++splash_frame >= splash_frames) splash_frame = 0;
        if (splash_frame == 0) unk0x134 &= ~0x80;
    }

    if (!(unk0x134 & 0x40)) {
        if (!sim->running) progress_frame = static_cast<int>(sim->frames);
        // only a human vehicle shows the arrow when it has not got on for a while
    }

    const int part = sim->track_parts.find_at(sim->track_model, position);
    if (part) enter_part(part);
    // the pickups are not part of this port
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

// 0x0041fea0: the flags of the surface, the splash and the random numbers of the dust (the pictures are left out)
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
                // only a human vehicle plays the sound and rolls for the second one
                unk0x134 |= 0x80;
                splash_frame = 0;
            }
            sink(0x78);
        }
    }

    if (!(sim->frames & 1)) {
        if ((unk0x134 & 8) != 8 && is_moving() && wheel_parts[3] && wheel_parts[2]) {
            if (surface == 4 || surface == 3 || surface == 9) {
                // the dust: the speed of its puff is a random number
                if (sim->running) sim->random.step();
                return;
            }
        }
    }
}

// 0x00420570: where to steer to, how much to give gas
void Vehicle::think(float* throttle_out, float* wheel_out) {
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
    const float heading = x87::atan2_f(aim_flat.x, -D(aim_flat.y));

    // a vehicle in the way: only a human vehicle counts, there is none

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
        // the pickups that make a computer vehicle fire are not part of this port
    }

    *throttle_out = unk0x470;
    *wheel_out = unk0x474;
}

}  // namespace funk::sim
