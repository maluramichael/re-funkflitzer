#pragma once
// The race picture of a simulation: the camera that follows the first vehicle like Vehicles::SetView does, and the
// draw calls of the vehicles over the backdrop of the track.
#include <string>

#include "gfx/camera.h"
#include "gfx/race_scene.h"
#include "sim/race_sim.h"
#include "world/track.h"

namespace funk::sim {

class RacePicture {
public:
    // `track` and `sim` must outlive the picture. `data_dir` is the Data folder of the game.
    RacePicture(const RaceSim& sim, const Track& track, const std::string& data_dir, int view_width = 800,
                int view_height = 600);

    // One call of Vehicles::SetView: the view moves at most 20 pixels towards the vehicle.
    void follow();
    // SetView until the view stays (the start of a race has the view on the first vehicle).
    void settle();
    // The view at the current scroll position, 8 bit palette indices and depth.
    Surface render();

    int view_width;
    int view_height;
    int scroll_x = 0;
    int scroll_y = 0;
    const Track& track() const { return track_; }
    const std::string& error() { return assets_.error(); }

private:
    const RaceSim& sim_;
    const Track& track_;
    Camera camera_;
    Assets assets_;
    RaceScene scene_;
};

}  // namespace funk::sim
