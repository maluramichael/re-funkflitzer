#include "sim/car_type.h"

#include <cmath>
#include <cstring>

#include "sim/x87.h"

namespace funk::sim {

namespace {

int clamp_rating(int v) {
    return v >= 100 ? 100 : (v > 0 ? v : 0);
}

// Surface::FillCircle (0x0044c2a0) and FillCircleRows (0x0044c330) on a square surface of `size` pixels
void fill_row(std::array<std::uint8_t, 21 * 21>& pixels, int size, int left, int right, int y) {
    if (y < 0 || y >= size) return;
    for (int x = left; x <= right; ++x)
        if (x >= 0 && x < size) pixels[static_cast<std::size_t>(y * size + x)] = 1;
}

void fill_circle_rows(std::array<std::uint8_t, 21 * 21>& pixels, int size, int x, int y, int dx, int dy) {
    int right = x + dx;
    int left = x - dx;
    if (right < 0) right = 0;
    if (left >= size) left = size - 1;
    if (right >= left) {
        const int lower = y + dy;
        const int upper = y - dy;
        if (lower < size && lower >= 0) fill_row(pixels, size, left, right, lower);
        if (upper != lower && upper < size && upper >= 0) fill_row(pixels, size, left, right, upper);
    }
}

void fill_circle(std::array<std::uint8_t, 21 * 21>& pixels, int size, int px, int py, int radius) {
    int x = radius;
    int y = 0;
    int d = 1 - radius;
    int delta_east = 3;
    int delta_south_east = 5 - radius * 2;
    while (x >= y) {
        if (d < 0) {
            d += delta_east;
            delta_south_east += 2;
            fill_circle_rows(pixels, size, px, py, x, y);
        } else {
            d += delta_south_east;
            delta_south_east += 4;
            fill_circle_rows(pixels, size, px, py, x, y);
            fill_circle_rows(pixels, size, px, py, y, x);
            x--;
        }
        delta_east += 2;
        y++;
    }
}

// 0x0041c9a0 CarType::LoadSettings
void load_settings(CarType& t, const IniFile& ini, int race_mode) {
    const std::string& n = t.name;
    t.speed_rating = ini.get_int(n, "Speed", 50);
    t.accel_rating = ini.get_int(n, "Accel", 50);
    t.turning_rating = ini.get_int(n, "Turning", 50);
    t.shocks_rating = ini.get_int(n, "Shocks", 50);
    t.weight_rating = ini.get_int(n, "Weight", 50);
    t.traction_rating = ini.get_int(n, "Traction", 50);
    int* rating = &t.speed_rating;
    for (int i = 0; i < 6; i++) rating[i] = clamp_rating(rating[i]);

    t.speed = to_float(static_cast<double>(t.speed_rating) * 0.876f);
    t.accel = to_float(static_cast<double>(t.accel_rating) * 3.96f);
    t.turning = to_float(static_cast<double>(t.turning_rating) * 0.0021f);
    t.shocks = to_float(static_cast<double>(t.shocks_rating) * 0.01f);
    t.weight = to_float(static_cast<double>(t.weight_rating) * 0.0075f + 0.25f);
    t.traction = to_float(static_cast<double>(t.traction_rating) * 0.01f);
    if (race_mode == 2)
        t.speed = to_float(ini.get_float("Physics", "RaceFriendSlowDown", 0.8f) * static_cast<double>(t.speed));

    // rating 0: as slow as rating 1
    t.speed = to_float(divisor(t.speed, 0.876f));
    t.accel = to_float(divisor(t.accel, 3.96f));
    t.turning = to_float(divisor(t.turning, 0.0021f));

    t.front_wheel_traction = ini.get_float(n, "FrontWheelTraction", 1.0f);
    t.rear_wheel_traction = ini.get_float(n, "RearWheelTraction", 1.0f);
    t.moment_of_inertia = ini.get_float(n, "MomentOfInertia", 5.0f);
    t.max_weight_shift = ini.get_float(n, "MaxWeightShift", 0.1f);
    t.kinetic_friction_adjust = ini.get_float(n, "KineticFrictionAdjust", 0.69f);
    t.rotational_inertia_multiplier = ini.get_float(n, "RotationalInertiaMultiplier", 1.0f);
    t.rotational_inertia_decay = ini.get_float(n, "RotationalInertiaDecay", 1.0f);
    t.coasting_duration = ini.get_float(n, "CoastingDuration", 100.0f);
    t.straight_wheel_thresh = ini.get_float(n, "StraightWheelThresh", 0.1f);
    t.straight_wheel_force = ini.get_float(n, "StraightWheelForce", 0.1f);
    t.reverse_speed = ini.get_float(n, "ReverseSpeed", 0.25f);
    t.vehicle_collide_cor = ini.get_float(n, "VehicleCollideCOR", 0.5f);
    t.vehicle_collide_x_roll = ini.get_float(n, "VehicleCollideXRoll", 2.0f);
    t.vehicle_collide_y_roll = ini.get_float(n, "VehicleCollideYRoll", 2.0f);
    t.wall_collide_cor = ini.get_float(n, "WallCollideCOR", 0.5f);
    t.wall_collide_x_roll = ini.get_float(n, "WallCollideXRoll", 2.0f);
    t.wall_collide_y_roll = ini.get_float(n, "WallCollideYRoll", 2.0f);
    t.landing_cor = ini.get_float(n, "LandingCOR", 0.5f);
    t.landing_x_rot_mult = ini.get_float(n, "LandingXRotMult", 1.0f);
    t.landing_y_rot_mult = ini.get_float(n, "LandingYRotMult", 1.0f);
    t.sliding_friction = ini.get_float(n, "SlidingFriction", 0.7f);
    t.max_throttle_delta = ini.get_float(n, "MaxThrottleDelta", 0.1f);
    t.max_wheel_delta = ini.get_float(n, "MaxWheelDelta", 0.1f);

    static const float kDefault[5] = {0.8f, 0.85f, 0.9f, 0.95f, 1.0f};
    static const float kCor[5] = {1.0f, 0.9f, 0.8f, 0.7f, 0.6f};
    for (int i = 0; i < 5; ++i) {
        const std::string level = std::to_string(i);
        t.tires_front[i] = ini.get_float(n, "TiresUpgrade" + level + "FrontTractionMult", kDefault[i]);
        t.tires_rear[i] = ini.get_float(n, "TiresUpgrade" + level + "RearTractionMult", kDefault[i]);
        t.shocks_shock[i] = ini.get_float(n, "ShocksUpgrade" + level + "ShockMult", kDefault[i]);
        t.shocks_cor[i] = ini.get_float(n, "ShocksUpgrade" + level + "CORMult", kCor[i]);
        t.motor_top_speed[i] =
            to_float(divisor(ini.get_float(n, "MotorUpgrade" + level + "TopSpeedMult", kDefault[i]), kDefault[i]));
        t.motor_accel[i] =
            to_float(divisor(ini.get_float(n, "MotorUpgrade" + level + "AccelMult", kDefault[i]), kDefault[i]));
    }
}

// 0x0041d110 CarType::Init
void init(CarType& t, const IniFile& ini, float grid_scale, int race_mode) {
    t.length = 4.2836f;
    t.width = 3.9799f;
    set(t.corners[0], 2.2927f, 2.0194f, 0.0f);
    set(t.corners[1], 2.2927f, -1.9605f, 0.0f);
    set(t.corners[3], -1.9909f, 2.0194f, 0.0f);
    set(t.corners[2], -1.9909f, -1.9605f, 0.0f);
    for (Vec3& corner : t.corners) {
        corner.x *= 0.75f;
        corner.y *= 0.75f;
        corner.z *= 0.75f;
    }

    set(t.balance, -0.5f, 0.0f, 0.25f);
    t.center.x = to_float((static_cast<double>(t.corners[1].x) - t.corners[2].x) *
                              ((static_cast<double>(t.balance.x) + 1.0f) * 0.5f) +
                          t.corners[2].x);
    const float width = t.corners[3].y - t.corners[2].y;
    t.center.y = to_float(((static_cast<double>(t.balance.y) + 1.0f) * 0.5f) * width + t.corners[2].y);
    t.center.z = to_float(std::fabs(static_cast<double>(width)) * t.balance.z);

    for (int i = 0; i < 4; i++) {
        t.wheels[static_cast<std::size_t>(i)] = t.corners[static_cast<std::size_t>(i)];
        subtract(t.wheels[static_cast<std::size_t>(i)], t.center);
    }

    for (std::size_t i = 0; i < 4; i++) {
        Vec3 angles;
        angles.x = angles.y = 0.0f;
        angles.z = to_float(-std::atan2(static_cast<double>(t.wheels[i].y), static_cast<double>(t.wheels[i].x)));
        set_rotation(t.rotations[i], angles);
        t.inverses[i] = t.rotations[i];
        swap_axes(t.inverses[i]);
    }

    t.unk0x1ac = 2.3927f;
    int radius = x87::ftol(static_cast<double>(grid_scale) * 2.3927f);  // __ftol rounds
    if (radius < 0) radius = 0;                                         // the original trusts the grid
    t.mask_size = radius * 2 + 1;
    if (t.mask_size > 21) {
        radius = 10;
        t.mask_size = 21;
    }
    t.mask.fill(0);
    fill_circle(t.mask, t.mask_size, radius, radius, radius);

    load_settings(t, ini, race_mode);
}

}  // namespace

// 0x0041c900 InitCarTypes
std::array<CarType, 4> init_car_types(const IniFile& game_ini, float grid_scale, int race_mode) {
    std::array<CarType, 4> types{};
    static const char* const kNames[4] = {"buggy", "stadium", "monster", "baja"};
    for (int i = 0; i < 4; i++) {
        CarType& t = types[static_cast<std::size_t>(i)];
        t.name = kNames[i];
        t.steers[2] = t.steers[3] = true;
        t.drives[1] = t.drives[0] = true;
        if (i == 2) {
            t.steers[1] = t.steers[0] = true;
            t.drives[2] = t.drives[3] = true;
        }
        init(t, game_ini, grid_scale, race_mode);
    }
    return types;
}

}  // namespace funk::sim
