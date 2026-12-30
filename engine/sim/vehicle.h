#pragma once
// One vehicle of a race (Vehicle and Target, src/sim/vehicle.h and selection.h) with its rules, its computer driver and
// its physics. Members keep the names of src/ without the m_ prefix; the offset of the original is in the comment.
// Sounds, particles and human input are left out; every call of the random generators of the original stays where it
// is.
#include <array>
#include <cstdint>
#include <string>

#include "sim/car_type.h"
#include "sim/pickups.h"
#include "sim/trail.h"
#include "sim/vecmath.h"

namespace funk::sim {

class RaceSim;

// The game controls of a human driver that the simulation reads (ControlMap ids 1 to 4 and 9, Fire). Keyboard keys
// are either down or up, so the value of a control is 1 or 0.
struct DriverKeys {
    bool accelerate = false;  // control 1
    bool brake = false;       // control 2
    bool left = false;        // control 3, TurnLeft
    bool right = false;       // control 4, TurnRight
    bool fire = false;        // control 9
    // ControlMessage::m_value of the held ones: 1 for a key, less for a trigger or a stick (the original reads them
    // analog unless its "GamePad" switch is on)
    float accelerate_value = 1.0f;
    float brake_value = 1.0f;
    float left_value = 1.0f;
    float right_value = 1.0f;
};

struct Vehicle {
    RaceSim* sim = nullptr;

    // Target
    int index = 0;              // 0x00
    int type = 0;               // 0x04, of the car types
    int unk0x08 = 1;            // 0x08, the paint
    int unk0x0c = 0;            // 0x0c, 0 = easy
    int levels[3] = {0, 0, 0};  // 0x10, tires, shocks, motor
    Vec3 position;              // 0x1c

    Matrix3 matrix{};                   // 0x28
    Vec3 velocity;                      // 0x4c
    Vec3 spin;                          // 0x58
    Vec3 unk0x64;                       // 0x64
    float radius = 0;                   // 0x74, of the model
    int wheel_parts[4] = {0, 0, 0, 0};  // 0x78, parts of the model
    int steering_part = 0;              // 0x88
    const CarType* car_type = nullptr;  // 0x8c
    int previous_waypoint = 0;          // 0x90
    int waypoint = 0;                   // 0x94
    float side_force = 0;               // 0x98
    float forward_force = 0;            // 0x9c
    float unk0xa0 = 0, unk0xa4 = 0, unk0xa8 = 0;
    Vec2 side_axis;         // 0xac
    Vec2 forward_axis;      // 0xb4
    float speed_share = 0;  // 0xbc, of the top speed, 0 to 1
    float unk0xc0 = 0;
    int unk0xc4 = 0;        // 0xc4, 1 = turbo, 2 = at a wall, 4 = in the air, 8 = turned over, 0x10 = recovering, 0x20
    int wheel_contact = 0;  // 0xc8, one bit per wheel that is on the ground
    Vec2 load;              // 0xcc, throttle and wheel as the car gets them
    float speed = 0;        // 0xd4
    float unk0xd8 = 0;
    float wheel_angle[4] = {0, 0, 0, 0};     // 0xdc
    int flip_frame = 0;                      // 0xec, when it turned over
    std::uint8_t unk0xf0[4] = {0, 0, 0, 0};  // 0xf0, one per wheel
    int spin_time = 0;                       // 0xf4
    int bubble_shock_time = 0;               // 0xf8
    int red_shock_time = 0;                  // 0xfc
    int shock_time = 0;                      // 0x100
    int unk0x104 = 0;                        // 0x104, traction of the part under it
    int unk0x108 = 0;                        // 0x108, speed up of the part under it
    Vec3 overlap_position;                   // 0x10c
    Vec2 wall_normal;                        // 0x118
    float wall_speed = 0;                    // 0x120
    int wall_frames = 0;                     // 0x124
    int control = 0;                         // 0x128, 0 = axes, 1 = direction, 2 = computer
    int throttle_key = 0;   // ControlMap::m_last of the throttle group: the control a release message goes to
    int wheel_key = 0;      // the same for the steering group
    float wheel = 0;        // 0x12c
    float throttle = 0;     // 0x130
    int unk0x134 = 0;       // 0x134, flags: 1 off screen, 2 held, 4, 8 stopped, 0x20 immune, 0x80 splash, 0x100 shadow,
                            // 0x200 took the lead
    Vec2 sway;              // 0x144
    Vec2 sway_velocity;     // 0x14c
    int splash_frame = 0;   // 0x414 Billboard::m_frame
    int splash_frames = 0;  // frames of splash.bmx, Billboard::m_bitmaps->m_count
    bool ghost = false;     // 0x42c, immune by the cheat GHOST
    Vec3 splash_position;   // 0x420, where the water splashed (drawing only)
    std::array<Trail, 2> trails;               // 0x154, the dust behind the rear wheels (drawing only)
    int progress_frame = 0;                    // 0x430, when the last waypoint was passed
    unsigned lap = 0;                          // 0x434
    int score = 0;                             // 0x438
    float progress = 0;                        // 0x43c
    unsigned rank = 0;                         // 0x440
    unsigned previous_rank = 0;                // 0x444
    unsigned rank_frame = 0;                   // 0x448
    int drive_frame = 0;                       // 0x44c
    int unk0x464 = 0;                          // 0x464, frames until the computer player thinks again
    int ai_delay = 0;                          // 0x468
    float ai_throttle = 1.0f;                  // 0x46c
    float unk0x470 = 0;                        // 0x470, throttle of the computer player
    float unk0x474 = 0;                        // 0x474, its wheel
    float throttle_bleed_wheel_thresh = 1.0f;  // 0x478
    float throttle_bleed_wheel_amount = 0.0f;  // 0x47c
    float max_throttle_accel = 1.0f;           // 0x480
    float dir_to_wheel_ratio = 1.0f;           // 0x484
    float corner_cut_amount = 0.0f;            // 0x488
    Vec3 aim;                                  // 0x48c, where the computer steers to
    PickupSlot pickup;                         // 0x450, what it has picked up (type 0x454, cooldown 0x458, count 0x45c)

    // the View of the vehicle (src/sim/view.h)
    unsigned view_flags = 0;  // View::m_flags: 1 = finished, 2 = computer
    int view_number = 0;      // View::m_number, the start place
    int view_rank = 0;        // View::m_unk0x1c
    int view_time = 0;        // View::m_unk0x20, the race time at the finish
    unsigned view_laps = 0;   // View::m_unk0x24
    std::string view_name;    // View::m_name, the driver

    // the car model
    int model_index = 0;  // which of the models of RaceSim::models

    bool is_computer() const { return (view_flags & 2) == 2; }
    bool is_human() const { return !is_computer(); }
    bool is_finished() const { return (view_flags & 1) == 1; }
    bool is_immune() const { return (unk0x134 & 0x20) == 0x20; }

    // Vehicle (vehicle.cpp)
    void finish();                                               // 0x0041deb0
    void winner_sound();                                         // inline in Finish
    void count_lap();                                            // 0x0041e2b0
    void enter_part(int part);                                   // 0x0041e5e0
    void load_ai(const IniFile& ini);                            // 0x0041e6d0
    void load_driving(const IniFile& ini, const char* section);  // 0x0041e750
    void on_input(const DriverKeys& keys);                       // 0x0041e7f0, a human driver
    void on_step();                                              // 0x0041e9f0
    void update_progress();                                      // 0x0041fb90
    void update_sway();                                          // 0x0041fd80
    void update_effects();                                       // 0x0041fea0, the state of it
    void show_picture(const char* model, const char* texture);   // inline in Finish and CountLap
    void step_picture();                                         // part of OnStep: the arrow and the next pose
    void think(float* throttle, float* wheel, bool* fire);       // 0x00420570
    bool steer_by_human(float heading, Vec2& aim_flat) const;    // part of Think: a human vehicle in the way

    // physics (physics.cpp)
    void unk0x004231a0(const Vec3& offset);                // 0x004231a0, the matrix from a direction
    void unk0x00423120(const Vec3& where);                 // 0x00423120, puts the vehicle on the ground
    void touch_part(int part);                             // 0x00423320
    void spin_around(int frames);                          // 0x00423370, Vehicle::Spin
    void sink(int frames);                                 // 0x004233f0
    void add_dust(const Vec3& puff_speed);                 // of update_effects
    void red_shock(int frames);                            // 0x00423430
    void shock(int frames);                                // 0x00423470
    bool unk0x004234b0();                                  // 0x004234b0, one step
    void setup();                                          // 0x004235e0
    void get_wheel_offset(int wheel, Vec3* offset) const;  // 0x00423b90
    void get_steering(Vec3* offset) const;                 // 0x00423c20
    void get_corners(Vec3* corners) const;                 // 0x00423c60
    bool is_moving() const;                                // 0x00423d00
    void set_throttle(float throttle);                     // 0x00423d60
    void set_wheel(float wheel);                           // 0x00423e90
    void get_matrix(Matrix3* matrix) const;                // 0x00424010, of the shadow on the ground
    void tilt(const Vec2& direction, float amount);        // 0x00424230
    void rotate(float angle);                              // 0x004243d0
    void ground();                                         // 0x00424450
    void move();                                           // 0x00424df0
    void fly();                                            // 0x00424ee0
    void tumble();                                         // 0x004253a0
    float rubber_band(float value) const;  // the slow down and speed up of fly and 0x004260f0 against human players
    void unk0x004260f0();                  // 0x004260f0, the way of driving of physicsMode 1
    void unk0x00427a70();                  // 0x00427a70

    // the values the track scripts read and write (vehicle_script.cpp)
    int get_value(int id) const;        // 0x0041dd70 Vehicle::GetValue, 0x004238d0 Target::GetValue
    void set_value(int id, int value);  // 0x0041de40 Vehicle::SetValue, 0x00423a60 Target::SetValue

    // collision (collision.cpp)
    void collide(const Vec3& before);                                // 0x00410830
    Vehicle* find_overlap(const Vec3& position);                     // 0x00410b00, the vehicle it overlaps
    void bounce_off_vehicle(const Vec3& before, Vehicle& other);     // 0x00411b40
    bool check_walls(const Vec3& position, Vec2* normal) const;      // 0x00410cc0
    bool check_steps(const Vec3& position, Vec2* normal) const;      // 0x00410dd0
    void get_wall_normal(const Vec3& position, Vec2* normal) const;  // 0x00410f50
    void get_step_normal(const Vec3& position, Vec2* normal) const;  // 0x00411270
    bool sweep_walls(const Vec3& before);                            // 0x004108a0
    void bounce_off_wall(const Vec2& normal);                        // 0x004115a0
    bool is_way_blocked(const Vec3& from, const Vec3& to) const;     // 0x004106d0
    void push_out_of_wall();                                         // 0x00411990
};

}  // namespace funk::sim
