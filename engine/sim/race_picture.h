#pragma once
// The race picture of a simulation: the camera that follows the player like Vehicles::SetView does, and the
// draw calls of the vehicles over the backdrop of the track.
#include <string>
#include <vector>

#include "gfx/camera.h"
#include "gfx/race_scene.h"
#include "sim/race_sim.h"
#include "world/track.h"

namespace funk::sim {

// Where the name of a driver stands in the view, right of the car (Vehicles::DrawNames).
struct NameTag {
    int x = 0;
    int y = 0;
    int vehicle = 0;  // index, gives the colour
    std::string name;
};

class RacePicture {
public:
    // `track` and `sim` must outlive the picture. `data_dir` is the Data folder of the game.
    RacePicture(const RaceSim& sim, const Track& track, const std::string& data_dir, int view_width = 800,
                int view_height = 600);

    // One call of Vehicles::SetView: the view moves at most 20 pixels towards the vehicle. Once per logic step, after
    // it: the start sign moves on to its next pose like in Vehicles::OnStep.
    void follow();
    // SetView until the view stays (the start of a race has the view on the first vehicle).
    void settle();
    // GetLoudness (0x00412bc0) for the one view of the picture: 0 outside of it, 100 near its middle, then less.
    int loudness(const Vec3& position) const;
    // The names next to the cars at the current scroll position. The own name blinks until the start.
    std::vector<NameTag> name_tags() const;
    // The view at the current scroll position, 8 bit palette indices and depth.
    Surface render();

    int view_width;
    int view_height;
    int scroll_x = 0;
    int scroll_y = 0;
    bool show_map = true;  // Prefs::m_showMap: the track map at the bottom right
    const Track& track() const { return track_; }
    const std::string& error() { return assets_.error(); }

private:
    void append_sign_calls(DrawList& list);
    // Vehicle::OnDraw and WeaponList::Draw: dust, splash, the trail and marker of a rocket, lightning and sparks
    std::vector<DrawCall> ground_effects(const Vehicle& v);
    void append_weapon_calls(DrawList& list);
    bool trail_call(const Trail& trail, const char* entry, float size, DrawCall& out);
    bool billboard_call(const char* entry, const Vec3& position, float size, int frame, DrawCall& out);
    std::string archive_of(const char* entry);  // the track's archive if it has the entry, else main.rbx
    // VModelList::DrawSolid and DrawOverlay (0x004148c8, 0x004148f0): the boxes and weapons of the simulation
    void append_model_calls(DrawList& list, bool overlay);
    int palette_color(int color) const;

    const RaceSim& sim_;
    const Track& track_;
    Camera camera_;
    Assets assets_;
    RaceScene scene_;
    // g_startSign: the sign shown (1 ready, 2 set, 3 go, else none), its pose frame and the archive of start.mod
    int sign_ = -1;
    int sign_pose_ = 0;
    std::string sign_archive_;
    std::string track_archive_;  // the archive of the track: the files VModel::Load asks for
};

}  // namespace funk::sim
