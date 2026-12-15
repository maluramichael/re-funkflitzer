#include "sim/race_picture.h"

#include <algorithm>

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

namespace {

const char* const kSignNames[3] = {"ready", "set", "go"};  // g_startNames

}  // namespace

void RacePicture::follow() {
    // Vehicles::OnStep (0x00422df0): the pose runs on to frame 0x15, "go" to its last frame; a new sign starts at 0xb
    if (sign_ >= 1 && sign_ <= 3) {
        const Model* model = assets_.model(sign_archive_, "start.mod");
        int last = 0x15;
        if (sign_ == 3 && model && model->parts.size() > 1) {
            const ModelPart& part = model->parts[1];
            last = static_cast<int>(std::max(part.keys.size(), part.frames.size())) - 1;
        }
        if (sign_pose_ < last) sign_pose_++;
    }
    if (sim_.sign_no != sign_) {
        sign_ = sim_.sign_active ? sim_.sign_no : 4;
        sign_pose_ = 0xb;
    }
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

// Vehicles::DrawStatus (0x00421df0) draws g_startSign last: start.mod with the texture of the sign, no angles, the view
// in the middle of the backdrop (flag 4), without the depth test (flag 8), every part transparent.
void RacePicture::append_sign_calls(DrawList& list) {
    if (sign_ < 1 || sign_ > 3) return;
    if (sign_archive_.empty()) {
        for (const std::string& archive : {sim_.track_name + ".rbx", std::string("main.rbx")}) {
            if (assets_.model(archive, "start.mod")) {
                sign_archive_ = archive;
                break;
            }
        }
        if (sign_archive_.empty()) return;
    }
    const Model* model = assets_.model(sign_archive_, "start.mod");
    if (!model) return;
    DrawCall base;
    base.kind = DrawCall::Kind::part;
    base.archive = sign_archive_;
    base.entry = "start.mod";
    base.transform.frame = sign_pose_;
    base.transform.rotation = Matrix3{1, 0, 0, 1, 0, 0, 0, 0, 1};  // no angles: identity in the order of the original
    base.texture_archive = sign_archive_;
    base.texture_entry = std::string(kSignNames[sign_ - 1]) + ".bmx";
    base.transparent = true;
    base.keep_depth = true;
    base.centered = true;
    for (int i = 1; i < static_cast<int>(model->parts.size()); i++) {
        DrawCall c = base;
        c.part = i;
        list.calls.push_back(std::move(c));
    }
}

Surface RacePicture::render() {
    DrawList list;
    list.width = view_width;
    list.height = view_height;
    list.scroll_x = scroll_x;
    list.scroll_y = scroll_y;
    for (const Vehicle& v : sim_.vehicles) append_vehicle_calls(sim_, v, list);
    append_sign_calls(list);
    return render_race_view(scene_, assets_, list, view_width, view_height, scroll_x, scroll_y, 0);
}

}  // namespace funk::sim
