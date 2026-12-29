// The picture above the view of a vehicle (Vehicle::m_picture): the lap, the place at the finish and the arrow to the
// next waypoint. The simulation only keeps the model, sim/race_picture draws it in the view of this vehicle.
#include <cmath>

#include "sim/race_sim.h"

namespace funk::sim {

void Vehicle::show_picture(const char* model, const char* texture) {
    SimModel& picture = sim->picture_of(*this);
    picture.pose_frame = 0;
    picture.rotation = picture.position = Vec3{};
    picture.flags |= 4;
    picture.load(sim->track_assets, model, texture, nullptr);
}

// 0x0041e9f0 Vehicle::OnStep, between the lost sound and the track part
void Vehicle::step_picture() {
    SimModel& picture = sim->picture_of(*this);
    const bool lost = (unk0x134 & 0x40) == 0x40;
    if (lost) {
        // 4 in front of the car and 3 above it, turned to the next waypoint
        const Vec3 next = sim->route.get_point(waypoint, 0.0f);
        const double angle =
            std::atan2(static_cast<double>(next.y - position.y), static_cast<double>(next.x - position.x));
        picture.rotation = Vec3{0.0f, 0.0f, static_cast<float>(-angle)};
        picture.position = Vec3{position.x + static_cast<float>(std::cos(angle)) * 4.0f,
                                position.y + static_cast<float>(std::sin(angle)) * 4.0f, position.z + 3.0f};
    }

    if (!picture.has_model() || !sim->frame_flag(4)) return;
    picture.pose_frame++;
    if (picture.pose_frame < sim->track_assets.picture_pose_count(picture.model)) return;
    if (is_finished()) {
        picture.pose_frame = 0x13;  // the place keeps turning until the race ends
    } else if (lost) {
        picture.pose_frame = 1;
    } else {
        picture.clear();
    }
}

}  // namespace funk::sim
