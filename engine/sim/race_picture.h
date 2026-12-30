#pragma once
// The race picture of a simulation: the views that follow the players like Vehicles::SetView does, and the draw calls
// of the vehicles over the backdrop of the track. One player has the whole picture, two have one half each
// (AssignViews 0x00412e30, SelectView 0x00412f20).
#include <string>
#include <vector>

#include "gfx/camera.h"
#include "gfx/image.h"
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

// The part of the picture that belongs to one view, over its whole height.
struct ViewPart {
    int vehicle = 0;  // the one it follows
    int left = 0;
    int width = 0;
    bool text_right = false;  // name, lap and place at the right edge, else at the left one (DrawStatus 0x00421df0)
};

class RacePicture {
public:
    // `track` and `sim` must outlive the picture. `data_dir` is the Data folder of the game.
    RacePicture(const RaceSim& sim, const Track& track, const std::string& data_dir, int view_width = 800,
                int view_height = 600);

    // The views, player 1 first. Two for a race of two humans, else one. A demo has its status text always at the left.
    std::vector<ViewPart> parts() const;
    bool is_split() const { return followed_.size() > 1; }

    // One call of Vehicles::SetView: a view stays at most 20 pixels behind its vehicle. Once per logic step, after
    // it: the start sign moves on to its next pose like in Vehicles::OnStep.
    void follow();
    // SetView until the views stay (the start of a race has the views on their vehicles).
    void settle();
    // Where the zoom of the loading screen ends: the first car in the undivided picture, also before a split race.
    Point zoom_target() const;
    // GetLoudness (0x00412bc0): 0 outside of the views, 100 near the middle of the closest one, then less.
    int loudness(const Vec3& position) const;
    // The names next to the cars in a view, in pixels of its part. The own name blinks until the start.
    std::vector<NameTag> name_tags(std::size_t view = 0) const;
    // PickupSlot::GetIcon (0x004168c0): what the vehicle carries as the status text shows it, 32 x 32 in the colours of
    // the track, 0 where nothing is drawn. Without a pickup an empty picture.
    Image pickup_icon(const Vehicle& vehicle);
    // The picture at the current scroll positions, 8 bit palette indices and depth (none in a split picture).
    Surface render();
    // Whether the last split picture has something at this pixel that lies over the texts of the views: the line
    // between the halves, the start sign, the map (FinishView 0x00413090, Vehicles::DrawOverlay 0x00422530).
    bool covered(int x, int y) const {
        return !covered_.empty() && covered_[static_cast<std::size_t>(y) * static_cast<std::size_t>(view_width) +
                                             static_cast<std::size_t>(x)];
    }

    int view_width;
    int view_height;
    std::vector<Point> scroll;  // per view: its top left on the backdrop
    bool show_map = true;       // Prefs::m_showMap: the track map at the bottom right
    bool flip_view = true;      // Prefs::m_flipView: player 1 has the right half, alone only the text at the right
    // Prefs::m_ambient: without it the ambient sprites of the track are left out.
    void show_ambient(bool show) { ambient_ = show; }
    const Track& track() const { return track_; }
    const std::string& error() { return assets_.error(); }

private:
    Surface render_view(std::size_t view, const ViewPart& part);
    void draw_map(Surface& surface);
    void append_sign_calls(DrawList& list);
    // Vehicle::OnDraw and WeaponList::Draw: dust, splash, the trail and marker of a rocket, lightning and sparks
    std::vector<DrawCall> ground_effects(const Vehicle& v, Point at);
    void append_weapon_calls(DrawList& list, Point at);
    bool trail_call(const Trail& trail, const char* entry, float size, Point at, DrawCall& out);
    bool billboard_call(const char* entry, const Vec3& position, float size, int frame, DrawCall& out);
    std::string archive_of(const char* entry);  // the track's archive if it has the entry, else main.rbx
    // VModelList::DrawSolid and DrawOverlay (0x004148c8, 0x004148f0): the boxes and weapons of the simulation
    // and of these the picture of `followed`, the vehicle of the view
    void append_model_calls(DrawList& list, bool overlay, int followed);
    int palette_color(int color) const;

    const RaceSim& sim_;
    const Track& track_;
    Camera camera_;
    Assets assets_;
    RaceScene scene_;
    std::vector<int> followed_;  // the vehicle of each view, in a demo RaceSim::demo_car
    std::vector<bool> covered_;
    // g_startSign: the sign shown (1 ready, 2 set, 3 go, else none), its pose frame and the archive of start.mod
    int sign_ = -1;
    bool ambient_ = true;
    int sign_pose_ = 0;
    std::string sign_archive_;
    std::string track_archive_;  // the archive of the track: the files VModel::Load asks for
};

}  // namespace funk::sim
