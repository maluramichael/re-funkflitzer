#pragma once
// What a vehicle draws (Vehicle::OnDraw, DrawShadow, src/sim/vehicle.cpp), as calls of a draw list for the race
// picture: the shadow, then the body and the wheels. The debug boxes are left out; `between` (the dust
// and the splash, which need the camera) is drawn after the shadow.
#include "gfx/race_scene.h"
#include "sim/race_sim.h"

namespace funk::sim {

// 0x0041efa0 for a vehicle that is on screen and not held. The caller keeps the order of the original: the draw
// calls of all vehicles come after the props and before the weapons.
void append_vehicle_calls(const RaceSim& sim, const Vehicle& vehicle, DrawList& list,
                          std::vector<DrawCall> between = {});

// 0x00421e10-ish Vehicles::SetView: the scroll position that follows the vehicle. `scroll_x/y` is where the view is
// now, `view_width/height` its size and `backdrop_*` the size of the picture it scrolls over.
void follow_vehicle(const Camera& camera, const Vehicle& vehicle, int view_width, int view_height, int backdrop_width,
                    int backdrop_height, int& scroll_x, int& scroll_y);

}  // namespace funk::sim
