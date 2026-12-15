#include "sim/race_picture.h"

#include "sim/vehicle_draw.h"

namespace funk::sim {

RacePicture::RacePicture(const RaceSim& sim, const Track& track, const std::string& data_dir, int width, int height)
    : view_width(width),
      view_height(height),
      sim_(sim),
      track_(track),
      assets_(data_dir),
      scene_{track.backdrop, track.depth, camera_, find_color(track.palette, 0, 0, 0)} {
    camera_.set_model(track.model, track.backdrop.width, track.backdrop.height);
}

void RacePicture::follow() {
    if (sim_.vehicles.empty()) return;
    follow_vehicle(camera_, sim_.vehicles[static_cast<std::size_t>(sim_.player())], view_width, view_height,
                   track_.backdrop.width, track_.backdrop.height, scroll_x, scroll_y);
}

void RacePicture::settle() {
    for (int i = 0; i < 400; i++) {
        const int x = scroll_x;
        const int y = scroll_y;
        follow();
        if (x == scroll_x && y == scroll_y) break;
    }
}

Surface RacePicture::render() {
    DrawList list;
    list.width = view_width;
    list.height = view_height;
    list.scroll_x = scroll_x;
    list.scroll_y = scroll_y;
    for (const Vehicle& v : sim_.vehicles) append_vehicle_calls(sim_, v, list);
    return render_race_view(scene_, assets_, list, view_width, view_height, scroll_x, scroll_y, 0);
}

}  // namespace funk::sim
