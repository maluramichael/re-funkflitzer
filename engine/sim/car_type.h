#pragma once
// The four kinds of car (CarType, src/sim/cartype.h and cartype.cpp): measures, wheels, the ground mask and the
// settings from the game ini.
#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "data/inifile.h"
#include "sim/vecmath.h"

namespace funk::sim {

struct CarType {
    std::string name;                               // m_name
    float length = 0;                               // m_length
    float width = 0;                                // m_width
    Vec3 balance;                                   // m_balance, of the mass inside the box, -1 to 1
    Vec3 center;                                    // m_center, the point the car turns around
    std::array<Vec3, 4> corners{};                  // m_corners
    std::array<Vec3, 4> wheels{};                   // m_wheels, the corners seen from the center
    std::array<Matrix3, 4> rotations{};             // m_rotations, turn a wheel onto the x axis
    std::array<Matrix3, 4> inverses{};              // m_inverses
    bool steers[4] = {false, false, false, false};  // m_steers
    bool drives[4] = {false, false, false, false};  // m_drives
    float unk0x1ac = 0;                             // m_unk0x1ac, the radius of the car
    int mask_size = 0;                              // m_maskSize, at most 21
    std::array<std::uint8_t, 21 * 21> mask{};       // m_mask, a filled circle

    int speed_rating = 0, accel_rating = 0, turning_rating = 0, shocks_rating = 0, weight_rating = 0,
        traction_rating = 0;
    float speed = 0, accel = 0, turning = 0, shocks = 0, weight = 0, traction = 0;
    float front_wheel_traction = 0, rear_wheel_traction = 0, moment_of_inertia = 0, max_weight_shift = 0,
          kinetic_friction_adjust = 0, rotational_inertia_multiplier = 0, rotational_inertia_decay = 0,
          coasting_duration = 0, straight_wheel_thresh = 0, straight_wheel_force = 0, reverse_speed = 0,
          vehicle_collide_cor = 0, vehicle_collide_x_roll = 0, vehicle_collide_y_roll = 0, wall_collide_cor = 0,
          wall_collide_x_roll = 0, wall_collide_y_roll = 0, landing_cor = 0, landing_x_rot_mult = 0,
          landing_y_rot_mult = 0, sliding_friction = 0, max_throttle_delta = 0, max_wheel_delta = 0;
    float tires_front[5]{}, tires_rear[5]{}, shocks_shock[5]{}, shocks_cor[5]{}, motor_top_speed[5]{}, motor_accel[5]{};
};

// InitCarTypes (0x0041c900) and CarType::Init (0x0041d110) for all four. `grid_scale` is Grid::m_scale, `race_mode`
// Race::m_mode.
std::array<CarType, 4> init_car_types(const IniFile& game_ini, float grid_scale, int race_mode);

}  // namespace funk::sim
