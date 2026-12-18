#pragma once
// The trail of puffs behind a rocket or a rear wheel (Trail, src/sim/billboard.cpp). Drawing only: the simulation
// writes it, nothing in the race reads it. Puff i shows picture i - 1 of its bitmap set.
#include <array>

#include "sim/vecmath.h"

namespace funk::sim {

struct Trail {
    std::array<Vec3, 8> positions{};
    std::array<Vec3, 8> velocities{};
    unsigned visible = 0;  // a bit per point
    unsigned stippled = 0;

    void clear() { visible = stippled = 0; }

    // Trail::Add (0x0040fee0): moves every puff one step on, without `position` it adds none
    void add(const Vec3* position, const Vec3& velocity, bool stipple) {
        visible <<= 1;
        stippled <<= 1;
        for (int i = 7; i > 0; i--) {
            positions[i] = positions[i - 1];
            velocities[i] = velocities[i - 1];
            positions[i].x += velocities[i].x;
            positions[i].y += velocities[i].y;
            positions[i].z += velocities[i].z;
        }
        if (position) {
            positions[0] = *position;
            velocities[0] = velocity;
            visible |= 1;
            if (stipple) stippled |= 1;
        }
    }
};

}  // namespace funk::sim
