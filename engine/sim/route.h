#pragma once
// The way around the track, the start places and the physics settings that come with a track (Route,
// src/sim/track.h, src/sim/route.cpp).
#include <array>
#include <string>

#include "data/inifile.h"
#include "data/model.h"
#include "sim/vecmath.h"

namespace funk::sim {

struct Route {
    int score_part = 0;                      // m_scorePart
    std::array<int, 100> points{};           // m_points, parts of the track model
    std::array<int, 100> points2{};          // m_points2, the other edge of the way
    int count = 0;                           // m_count
    int loop = 0;                            // m_loop, where the next round starts
    std::array<Vec3, 100> positions{};       // m_positions
    std::array<Vec3, 100> directions{};      // m_directions, to the other edge
    std::array<int, 0x100> surfaces{};       // m_surfaces, by part of the track model, 0 = wall
    std::array<Vec3, 4> starts{};            // m_starts
    std::array<Vec3, 4> start_directions{};  // m_startDirections
    int gravity_percent = 0;                 // m_gravityPercent
    float unk0x10f0 = 0;                     // m_unk0x10f0
    float frame_time = 0;                    // m_frameTime
    float gravity = 0;                       // m_gravity
    int turnover_time = 0;                   // m_turnoverTime
    int recover_time = 0;                    // m_recoverTime
    float human_mass_mult = 0, easy_human_mass_mult = 0, computer_explosion_mult = 0, easy_computer_explosion_mult = 0,
          computer_slow_down = 0, easy_computer_slow_down = 0, human_speed_up = 0, easy_human_speed_up = 0;

    // 0x0041d550 Route::LoadPhysics. `track_name` is the section of the game ini that holds Gravity and LogicTimeStep.
    void load_physics(const IniFile& game_ini, const std::string& track_name, const Model& model);
    // 0x0041d7d0 Route::Load. `race_type` is Race::m_unk0x04.
    void load(const IniFile& game_ini, const std::string& track_name, const Model& model, int race_type);
    // 0x0041dbc0 Route::GetPoint: from the point `index` towards the next one, `part` 0 to 1 across the way
    Vec3 get_point(int index, float part) const;
};

// 0x00414f80 ModelData::GetCenter: the middle of the box of a part, an empty part at 0 for an index that is not there
Vec3 part_center(const Model& model, int part);
// 0x00414ee0 ModelData::FindPart: 1 to count, 0 if there is none
int find_part(const Model& model, const std::string& name);

}  // namespace funk::sim
