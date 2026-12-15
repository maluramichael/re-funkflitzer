#include "sim/race_picture.h"

#include <algorithm>
#include <cmath>

#include "sim/pickups.h"
#include "sim/route.h"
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

// GetLoudness (0x00412bc0), with one view
int RacePicture::loudness(const Vec3& position) const {
    LinePoint point;
    if (!camera_.project_point(position, 0, 0, point)) return 0;  // the point on the backdrop
    const int dx = point.x - (scroll_x + view_width / 2);
    const int dy = point.y - (scroll_y + view_height / 2);
    if (point.x < scroll_x || point.x >= scroll_x + view_width || point.y < scroll_y ||
        point.y >= scroll_y + view_height)
        return 0;
    const int distance = static_cast<int>(std::sqrt(static_cast<double>(dx * dx + dy * dy)));
    const int reach =
        static_cast<int>(std::sqrt(static_cast<double>(view_height * view_height + view_width * view_width))) >> 2;
    if (distance < reach) return 100;
    const int percent = (reach - distance) * 100 / reach + 100;
    return percent <= 0 ? 0 : (percent >= 100 ? 100 : percent);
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

int RacePicture::palette_color(int color) const {
    if (!(color & kRgbColor)) return color;
    return find_color(track_.palette, color & 0xff, (color >> 8) & 0xff, (color >> 16) & 0xff);
}

// VModel::Draw (0x00413fe0): the parts of the model, then its shadow
void RacePicture::append_model_calls(DrawList& list, bool overlay) {
    if (track_archive_.empty()) track_archive_ = sim_.track_name + ".rbx";
    for (const SimModel& m : sim_.models) {
        if (!m.used || !m.has_model() || (m.flags & 0xb) != (overlay ? 9u : 1u)) continue;
        const std::string entry = m.model + ".mod";
        const Model* model = assets_.model(track_archive_, entry);
        if (!model) continue;

        ModelTransform transform;
        transform.frame = m.pose_frame;
        transform.position = m.position;
        set_rotation(transform.rotation, m.rotation);
        swap_axes(transform.rotation);
        transform.shadow = 0;
        transform.color = palette_color(m.color);

        DrawCall base;
        base.kind = DrawCall::Kind::part;
        base.archive = track_archive_;
        base.entry = entry;
        base.centered = (m.flags & 4) == 4;
        base.keep_depth = (m.flags & 8) == 8;
        if (m.has_texture() && m.texture_frames > 0) {
            base.texture_archive = track_archive_;
            base.texture_entry = m.texture + ".bmx";
            base.texture_frame = static_cast<int>(m.frame % static_cast<unsigned>(m.texture_frames));
        }

        const int count = static_cast<int>(model->parts.size()) - 1;
        for (int i = 1; i <= count; i++) {
            DrawCall c = base;
            c.part = i;
            c.transform = transform;
            c.stipple = (m.stipple_parts & (1u << i)) != 0;
            c.transparent = (m.transparent_parts & (1u << i)) != 0;
            if (i == m.own_part) {
                Matrix3 rotation;
                set_rotation(rotation, m.part_rotation);
                swap_axes(rotation);
                c.has_key = true;
                c.key.offset = Vec3{};
                c.key.rotation = rotation;
                c.transform.color = palette_color(m.part_color);
            }
            list.calls.push_back(std::move(c));
        }

        // the shadow lies on the ground, stippled; with a texture of its own it is drawn through that
        const bool shadow_texture = !m.shadow_texture.empty() && sim_.track_assets.frame_count(m.shadow_texture) > 0;
        std::string shadow_entry = m.model;
        const Model* shadow_model = nullptr;
        if (!m.shadow.empty()) {
            shadow_entry = m.shadow + ".mod";
            shadow_model = assets_.model(track_archive_, shadow_entry);
        }
        if (shadow_model || shadow_texture) {
            const Model* parts_of = shadow_model ? shadow_model : model;
            DrawCall shade = base;
            shade.entry = shadow_model ? shadow_entry : entry;
            shade.texture_archive.clear();
            shade.texture_entry.clear();
            shade.transform = transform;
            shade.keep_depth = false;
            if (shadow_texture) {
                const int frames = sim_.track_assets.frame_count(m.shadow_texture);
                shade.texture_archive = track_archive_;
                shade.texture_entry = m.shadow_texture + ".bmx";
                shade.texture_frame = static_cast<int>(m.frame % static_cast<unsigned>(frames));
                shade.transparent = true;
            }
            if (shadow_model) {
                shade.transform.position.z = sim_.grid.get_height(m.position) + 0.1f;
                shade.transform.shadow = shadow_texture ? 0 : 1;
                shade.stipple = true;
            }
            for (int i = 1; i < static_cast<int>(parts_of->parts.size()); i++) {
                DrawCall c = shade;
                c.part = i;
                list.calls.push_back(std::move(c));
            }
        }
    }
}

Surface RacePicture::render() {
    DrawList list;
    list.width = view_width;
    list.height = view_height;
    list.scroll_x = scroll_x;
    list.scroll_y = scroll_y;
    append_model_calls(list, false);
    for (const Vehicle& v : sim_.vehicles) append_vehicle_calls(sim_, v, list);
    append_model_calls(list, true);
    append_sign_calls(list);
    return render_race_view(scene_, assets_, list, view_width, view_height, scroll_x, scroll_y, 0);
}

}  // namespace funk::sim
