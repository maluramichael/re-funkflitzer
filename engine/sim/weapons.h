#pragma once
// The weapons in use (Weapon and WeaponList, src/sim/weapons.h): turbo, rocket, bomb, oil, bubble and octopus, from
// the moment a vehicle uses its pickup to the end. What its drawing needs (the trail of the rocket, the arcs of the
// octopus) is kept here for the race picture.
#include <array>
#include <vector>

#include "sim/trail.h"
#include "sim/vecmath.h"

namespace funk::sim {

class RaceSim;

// Weapon, SIZE 0x19c: one thing a vehicle has used. The type is the index of the pickup names: 1 turbo, 2 rocket,
// 3 bomb, 4 oil, 5 bubble, 7 octopus.
struct Weapon {
    int vehicle = 0;        // 0x00
    int type = 0;           // 0x04, 0 = free
    int state = 0;          // 0x08
    int unk0x0c = 0;        // 0x0c
    int timer = 0;          // 0x10, frames to go, -1 = no limit
    int sound = 0;          // 0x14
    Vec3 position;          // 0x18
    Vec3 velocity;          // 0x24
    int model = -1;         // 0x30, slot in RaceSim::models
    int target = -1;        // 0x194, index of a vehicle, -1 = none
    unsigned waypoint = 0;  // 0x198
    Trail trail;            // 0x34, behind a rocket

    void drop(RaceSim& sim);            // 0x00418ec0
    void update_drop(RaceSim& sim);     // 0x00419080
    void start_turbo(RaceSim& sim);     // 0x00419650
    void update_turbo(RaceSim& sim);    // 0x00419790
    void fire_rocket(RaceSim& sim);     // 0x00419820
    void update_rocket(RaceSim& sim);   // 0x00419970
    void start_bubble(RaceSim& sim);    // 0x00419df0
    void update_bubble(RaceSim& sim);   // 0x00419ee0
    void start_oil(RaceSim& sim);       // 0x00419f40
    void update_oil(RaceSim& sim);      // 0x0041a030
    void draw_oil(RaceSim& sim);        // 0x0041a360, what the drawing does to the simulation
    void start_octopus();               // 0x0041a450
    void update_octopus(RaceSim& sim);  // 0x0041a470
    void draw_octopus(RaceSim& sim);    // 0x0041a4a0, the same
    bool start(RaceSim& sim, int vehicle_index, int weapon_type);  // 0x0041a8d0
    void stop(RaceSim& sim);                                       // 0x0041a9a0
    void update(RaceSim& sim);                                     // 0x0041a9e0
};

// one lightning of the octopus as the last drawing made it, in the world
struct Arc {
    std::array<Vec3, 5> points{};
    int shade = 1;      // 1 to 3: white, blue, cyan
    bool ring = false;  // nobody near: closed around the octopus
};

// WeaponList (0x10d2ea8)
class WeaponList {
public:
    std::array<Weapon, 16> items{};
    std::vector<Arc> arcs;  // of the last draw
    int trap_sound = 0;     // g_trapSound: what a shocked human driver says, 0 = nothing
    bool skidding = false;  // the skid sound of a human driver runs

    void clear(RaceSim& sim);                       // 0x0041ab50
    bool use(RaceSim& sim, int vehicle, int type);  // 0x0041ab80
    bool is_using(int vehicle) const;               // 0x0041abb0
    void update(RaceSim& sim);                      // 0x0041abe0
    // WeaponList::Draw (0x0041ac50): the drawing of a frame is part of the simulation, it draws random numbers and
    // pushes vehicles about (the oil, the arcs of the octopus). Once per view and rendered frame.
    void draw(RaceSim& sim);
};

// 0x004193a0: the blast of a bomb or a rocket at `position`, caused by the vehicle `vehicle`
void explode(RaceSim& sim, int sound, int vehicle, const Vec3& position);

}  // namespace funk::sim
