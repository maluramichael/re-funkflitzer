#pragma once
// The pickups of a race (src/sim/pickups.h, vmodel.h): the boxes on the track, what a vehicle has picked up and the
// 32 model slots all of them share. A pickup box and a weapon each take one slot (VModelList::Add); the start sign
// and the pictures above the vehicles hold the first ones, so a weapon fails to start only when all 32 are used.
// Sounds and the drawing code of VModel are left out; the frames of the animated textures are what the simulation
// counts.
#include <array>
#include <cstdint>
#include <map>
#include <set>
#include <string>

#include "sim/vecmath.h"

namespace funk {
class ResBlock;
}

namespace funk::sim {

class RaceSim;
struct Vehicle;

// The names of the files of the track archive that VModel::Load asks for (g_track.LoadFile(-1, name, 0): the
// archive of the track only), with what the simulation reads of them.
struct TrackAssets {
    std::set<std::string> models;       // "NAME.MOD", upper case
    std::map<std::string, int> frames;  // "NAME.BMX" to the frames of the bitmap set
    float rocket_min_x = 0;             // ROCKETX.mod, part 0: m_min of the body, the trail starts behind it
    float rocket_min_y = 0;
    std::map<std::string, int> fuse_parts;  // the part "fuse" of BOMBX and ROCKETX (0 = none), only for the drawing
    std::map<std::string, int>
        ring_parts;  // the part "ring" of the models of the boxes (0 = none), the part that turns
    std::map<std::string, int> picture_poses;  // FINISH, LAP and ARROW: the poses of part 1

    void load(const ResBlock& block);
    bool has_model(const std::string& name) const;
    // frames of the bitmap set "name.bmx", -1 if the archive has none
    int frame_count(const std::string& name) const;
    int fuse_part(const std::string& name) const;
    int ring_part(const std::string& name) const;
    int picture_pose_count(const std::string& name) const;
};

// A colour as the original keeps it after FindTrackColor: an index into the palette of the track. The simulation has
// no palette, so a colour it sets is kept as red, green and blue behind this bit and the picture looks it up.
constexpr int kRgbColor = 0x1000000;
constexpr int rgb_color(int red, int green, int blue) {
    return kRgbColor | red | (green << 8) | (blue << 16);
}

// VModel (src/sim/vmodel.h) with the names of its files instead of pointers into them
struct SimModel {
    bool used = false;                    // m_flags & 1, the slot is taken
    std::uint32_t flags = 0;              // m_flags, 2 = hidden
    std::uint32_t stipple_parts = 0;      // 0x04
    std::uint32_t transparent_parts = 0;  // 0x08
    std::uint32_t frame = 0;              // 0x0c, of the animated textures
    int color = 0;                        // 0x10
    Vec3 position;                        // 0x14
    Vec3 rotation;                        // 0x20
    int own_part = 0;                     // 0x2c
    Vec3 part_rotation;                   // 0x30
    int pose_frame = 0;                   // 0x3c
    int part_color = 0;                   // 0x40
    std::string model;                    // m_model: "<name>", empty = none
    std::string shadow;                   // m_shadow
    std::string texture;                  // m_texture
    std::string shadow_texture;           // m_shadowTexture
    int texture_frames = 0;               // m_texture->m_count

    bool has_model() const { return !model.empty(); }
    bool has_texture() const { return !texture.empty(); }
    void clear();  // VModel::Clear
    // VModel::Load: the model "name" with its shadow "name_", the texture "texture" (else "name") and "other"
    void load(const TrackAssets& assets, const char* name, const char* texture_name, const char* other_name);
};

struct PickupType {
    int duration = 300;  // frames until the box is back
};

// g_pickupNames (0x00469818): the names of the files of a type, 0 = none
inline constexpr const char* kPickupNames[8] = {nullptr, "TURBO",  "ROCKET", "BOMB",
                                                "OIL",   "BUBBLE", "MONEY",  "OCTOPUS"};

// Pickup, SIZE 0x18: one box lying on the track
struct Pickup {
    int type = 0;    // 0x00, 0 = free
    int time = 0;    // 0x04, frames until it can be picked up again
    Vec3 position;   // 0x08
    int model = -1;  // 0x14, slot in RaceSim::models
};

// what a vehicle has picked up (PickupSlot, at 0x450 of the vehicle; the vehicle is the first word)
struct PickupSlot {
    int type = 0;      // 0x04, 0 = empty
    int cooldown = 0;  // 0x08, frames until it can be used again
    int count = 0;     // 0x0c

    void fill(int new_type) {
        count = 1;
        type = new_type;
        cooldown = 0;
    }
    // 0x00416910 PickupSlot::Use: p_fire is the key (a computer: the flag its think sets)
    void use(RaceSim& sim, const Vehicle& owner, bool fire);
    // 0x004169a0 PickupSlot::Collect: takes the box at p_position
    void collect(RaceSim& sim, const Vehicle& owner);
};

// Pickups (0x10d2bd0)
class Pickups {
public:
    std::array<Pickup, 20> items{};  // 0x00
    int frame = 0;                   // 0x1e0, of the animation
    unsigned next_frame = 0;         // 0x1e4, time of the next one

    void clear();                                            // 0x004166f0
    bool add(RaceSim& sim, const Vec3& position, int type);  // 0x00416710
    void update(RaceSim& sim);                               // 0x004167c0, with WeaponList::Update
};

}  // namespace funk::sim
