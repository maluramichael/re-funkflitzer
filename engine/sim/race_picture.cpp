#include "sim/race_picture.h"

#include <algorithm>
#include <cmath>

#include "sim/pickups.h"
#include "sim/race_hud.h"
#include "sim/route.h"
#include "sim/script_draw.h"
#include "sim/vehicle_draw.h"
#include "sim/weapons.h"

namespace funk::sim {

RacePicture::RacePicture(const RaceSim& sim, const Track& track, const std::string& data_dir, int width, int height)
    : view_width(width),
      view_height(height),
      sim_(sim),
      track_(track),
      assets_(data_dir),
      scene_{track.backdrop, track.depth, camera_, find_color(track.palette, 0, 0, 0)},
      track_archive_(sim.track_name + ".rbx") {
    camera_.set_model(track.model, track.backdrop.width, track.backdrop.height);
    followed_ = sim.players();
    if (followed_.size() > 2) followed_.resize(2);
    if (followed_.size() < 2) followed_ = {sim.player()};
    scroll.resize(followed_.size());
}

std::vector<ViewPart> RacePicture::parts() const {
    if (!is_split()) return {ViewPart{followed_[0], 0, view_width, flip_view && !sim_.is_demo()}};
    std::vector<ViewPart> parts;
    for (std::size_t i = 0; i < followed_.size(); i++) {
        const bool right = (i == 0) == flip_view;
        const int middle = view_width / 2;
        parts.push_back({followed_[i], right ? middle : 0, right ? view_width - middle : middle, right});
    }
    return parts;
}

namespace {

const char* const kSignNames[3] = {"ready", "set", "go"};  // g_startNames

// FinishView (0x00413090): four lines from top to bottom, white, light grey, dark grey and black
void draw_middle_line(Surface& surface, const Palette& palette) {
    constexpr int kColors[4] = {16, 7, 8, 0};
    int x = (surface.width >> 1) - 2;
    for (const int fixed : kColors) {
        surface.draw_line(x, 0, x, surface.height - 1, fixed_palette_index(palette, fixed));
        x++;
    }
}

}  // namespace

void RacePicture::follow() {
    // Vehicles::OnStep (0x00422df0): every fourth step the pose runs on to frame 0x15, "go" to its last frame; a new
    // sign starts at 0xb
    if (sign_ >= 1 && sign_ <= 3 && sim_.frame_flag(4)) {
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
    if (sim_.is_demo()) followed_[0] = sim_.demo_car();
    const std::vector<ViewPart> views = parts();
    for (std::size_t i = 0; i < views.size(); i++) {
        follow_vehicle(camera_, sim_.vehicles[static_cast<std::size_t>(views[i].vehicle)], views[i].width, view_height,
                       track_.backdrop.width, track_.backdrop.height, scroll[i].x, scroll[i].y);
    }
}

// GetLoudness (0x00412bc0)
int RacePicture::loudness(const Vec3& position) const {
    LinePoint point;
    if (!camera_.project_point(position, 0, 0, point)) return 0;  // the point on the backdrop
    const std::vector<ViewPart> views = parts();
    const int width = views[0].width;
    int distance = -1;
    for (const Point& at : scroll) {
        if (point.x < at.x || point.x >= at.x + width || point.y < at.y || point.y >= at.y + view_height) continue;
        const int dx = point.x - (at.x + width / 2);
        const int dy = point.y - (at.y + view_height / 2);
        const int here = static_cast<int>(std::sqrt(static_cast<double>(dx * dx + dy * dy)));
        if (distance < 0 || here < distance) distance = here;
    }
    if (distance < 0) return 0;
    const int reach = static_cast<int>(std::sqrt(static_cast<double>(view_height * view_height + width * width))) >> 2;
    if (distance < reach) return 100;
    const int percent = (reach - distance) * 100 / reach + 100;
    return percent <= 0 ? 0 : (percent >= 100 ? 100 : percent);
}

// Vehicles::DrawNames (0x00421c90)
std::vector<NameTag> RacePicture::name_tags(std::size_t view) const {
    std::vector<NameTag> tags;
    const bool blink = (sim_.frames >> 4) & 1;
    for (const Vehicle& v : sim_.vehicles) {
        if (v.unk0x134 & 3) continue;  // off screen or held
        if (!sim_.running && v.index == followed_[view] && !blink) continue;
        Projection p;
        if (!camera_.project(v.position, 5.0f, scroll[view].x, scroll[view].y, p)) continue;
        tags.push_back({static_cast<int>(p.x + p.size), p.y, v.index, v.view_name});
    }
    return tags;
}

Image RacePicture::pickup_icon(const Vehicle& vehicle) {
    const int type = vehicle.pickup.type;
    if (type <= 0 || type >= 8) return {};
    const std::string archive = sim_.track_name + ".rbx";  // the original has no other place for the icons
    const std::string entry = std::string(kPickupNames[type]) + "I.bmx";
    const int count = assets_.frame_count(archive, entry);
    if (count <= 0) return {};
    const int index = static_cast<int>(static_cast<unsigned>(sim_.pickups.frame) % static_cast<unsigned>(count));
    const IndexedImage* frame = assets_.frame(archive, entry, index);
    if (!frame) return {};

    constexpr int kSize = 32;
    Surface scaled(kSize, kSize);
    scaled.draw_scaled(*frame, 0, 0, kSize, kSize);
    Image icon(kSize, kSize, 0);
    for (std::size_t i = 0; i < icon.pixels.size(); i++) {
        if (scaled.pixels[i]) icon.pixels[i] = track_.palette[scaled.pixels[i]] | 0xFF000000u;
    }
    return icon;
}

void RacePicture::settle() {
    for (int i = 0; i < 400; i++) {
        const std::vector<Point> before = scroll;
        follow();
        if (std::equal(before.begin(), before.end(), scroll.begin(),
                       [](const Point& a, const Point& b) { return a.x == b.x && a.y == b.y; }))
            break;
    }
}

Point RacePicture::zoom_target() const {
    if (!is_split() || sim_.vehicles.empty()) return scroll[0];
    Point target;
    follow_vehicle(camera_, sim_.vehicles[static_cast<std::size_t>(followed_[0])], view_width, view_height,
                   track_.backdrop.width, track_.backdrop.height, target.x, target.y);
    return target;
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

std::string RacePicture::archive_of(const char* entry) {
    return assets_.frame_count(track_archive_, entry) > 0 ? track_archive_ : std::string("main.rbx");
}

// Billboard::Draw (0x0040fd60), always stippled in the race; false without the pictures
bool RacePicture::billboard_call(const char* entry, const Vec3& position, float size, int frame, DrawCall& out) {
    out = DrawCall{};
    out.kind = DrawCall::Kind::billboard;
    out.archive = archive_of(entry);
    out.entry = entry;
    const int count = assets_.frame_count(out.archive, out.entry);
    if (count <= 0) return false;
    out.frame = frame % count;
    out.size = size;
    out.position = position;
    out.flags = 1;
    return true;
}

// Trail::Prepare (0x0040ffb0): where puff i, which shows picture i - 1, is on screen
bool RacePicture::trail_call(const Trail& trail, const char* entry, float size, Point at, DrawCall& out) {
    if (!(trail.visible & 0xfeu)) return false;
    out = DrawCall{};
    out.kind = DrawCall::Kind::trail;
    out.archive = archive_of(entry);
    out.entry = entry;
    out.flags = trail.visible;
    out.stippled = trail.stippled;
    const int count = assets_.frame_count(out.archive, out.entry);
    int set_width = 0;
    int set_height = 0;
    assets_.set_size(out.archive, out.entry, set_width, set_height);
    if (count <= 0 || set_width <= 0) return false;
    for (int i = 1; i < 8 && i <= count; i++) {
        if (!(trail.visible & (1u << i))) continue;
        const IndexedImage* bitmap = assets_.frame(out.archive, out.entry, i - 1);
        Projection p;
        camera_.project(trail.positions[static_cast<std::size_t>(i)], size, at.x, at.y, p);
        if (!bitmap) continue;
        const float scale = p.size / static_cast<float>(set_width);
        const int left = p.x + static_cast<int>(static_cast<float>(bitmap->origin_x - (set_width >> 1)) * scale);
        const int top = p.y + static_cast<int>(static_cast<float>(bitmap->origin_y - (set_height >> 1)) * scale);
        out.puffs[static_cast<std::size_t>(i)] = {left, top, left + static_cast<int>(bitmap->width * scale) - 1,
                                                  top + static_cast<int>(bitmap->height * scale) - 1, p.depth};
    }
    return true;
}

std::vector<DrawCall> RacePicture::ground_effects(const Vehicle& v, Point at) {
    std::vector<DrawCall> calls;
    DrawCall c;
    for (const Trail& trail : v.trails) {
        if (trail_call(trail, "dirtpoof.bmx", 5.0f, at, c)) calls.push_back(c);
    }
    if ((v.unk0x134 & 0x80) == 0x80 && billboard_call("splash.bmx", v.splash_position, 8.0f, v.splash_frame, c))
        calls.push_back(c);
    return calls;
}

// WeaponList::Draw (0x0041ac50). The marker and the sparks run through their pictures with the logic steps.
void RacePicture::append_weapon_calls(DrawList& list, Point at) {
    DrawCall c;
    for (const Weapon& w : sim_.weapons.items) {
        if (w.type != 2) continue;
        if (trail_call(w.trail, "rocket2x.bmx", 1.0f, at, c)) list.calls.push_back(c);
        if (w.target < 0) continue;
        Vec3 above = sim_.vehicles[static_cast<std::size_t>(w.target)].position;
        above.z += 0.5f;
        if (billboard_call("target.bmx", above, 5.0f, static_cast<int>(sim_.frames), c)) list.calls.push_back(c);
    }
    // g_weaponColors 4 to 6
    static const int colors[3] = {rgb_color(200, 200, 200), rgb_color(0, 150, 255), rgb_color(0, 255, 255)};
    for (const Arc& arc : sim_.weapons.arcs) {
        DrawCall line;
        line.kind = DrawCall::Kind::line;
        line.color = palette_color(colors[arc.shade - 1]);
        for (std::size_t i = arc.ring ? 0 : 1; i < arc.points.size(); i++) {
            line.position = arc.points[i ? i - 1 : arc.points.size() - 1];
            line.end = arc.points[i];
            list.calls.push_back(line);
        }
    }
    for (const Vehicle& v : sim_.vehicles) {
        const bool blue = v.bubble_shock_time > 0 || v.shock_time > 0;
        if (!blue && v.red_shock_time <= 0) continue;
        const char* entry = blue ? "spark.bmx" : "sparkr.bmx";
        if (billboard_call(entry, v.position, 8.0f, static_cast<int>(sim_.frames / 3), c)) list.calls.push_back(c);
    }
}

// VModel::Draw (0x00413fe0): the parts of the model, then its shadow
void RacePicture::append_model_calls(DrawList& list, bool overlay, int followed) {
    for (std::size_t slot = 0; slot < sim_.models.size(); slot++) {
        const SimModel& m = sim_.models[slot];
        std::uint32_t flags = m.flags;
        if (slot == RaceSim::picture_slot(followed)) flags &= ~2u;
        if (!m.used || !m.has_model() || (flags & 0xb) != (overlay ? 9u : 1u)) continue;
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

Surface RacePicture::render_view(std::size_t view, const ViewPart& part) {
    const Point at = scroll[view];
    DrawList list;
    list.width = part.width;
    list.height = view_height;
    list.scroll_x = at.x;
    list.scroll_y = at.y;
    append_sprite_calls(sim_, assets_, SpriteLayers::below, list);
    append_model_calls(list, false, part.vehicle);
    append_prop_calls(sim_, assets_, list);
    for (const Vehicle& v : sim_.vehicles) append_vehicle_calls(sim_, v, list, ground_effects(v, at));
    append_weapon_calls(list, at);
    append_sprite_calls(sim_, assets_, SpriteLayers::above, list);
    append_model_calls(list, true, part.vehicle);
    if (!is_split()) append_sign_calls(list);
    if (!ambient_) remove_ambient_sprites(list);
    // stippled pixels go by their address in the whole picture
    return render_race_view(scene_, assets_, list, part.width, view_height, at.x, at.y, part.left & 1);
}

// Vehicles::DrawOverlay (0x00422530): the map lies over the race; a track without map.bmx has none
void RacePicture::draw_map(Surface& surface) {
    if (!show_map) return;
    if (const IndexedImage* map = assets_.frame(archive_of("map.bmx"), "map.bmx", 0)) {
        draw_race_map(surface, *map, sim_, camera_, track_.palette, track_.backdrop.width, track_.backdrop.height);
    }
}

Surface RacePicture::render() {
    const std::vector<ViewPart> views = parts();
    if (!is_split()) {
        Surface view = render_view(0, views[0]);
        draw_map(view);
        return view;
    }
    Surface screen(view_width, view_height);
    const std::size_t pitch = static_cast<std::size_t>(view_width);
    for (std::size_t i = 0; i < views.size(); i++) {
        const Surface half = render_view(i, views[i]);
        const std::size_t width = static_cast<std::size_t>(views[i].width);
        for (std::size_t y = 0; y < static_cast<std::size_t>(view_height); y++) {
            std::copy_n(half.pixels.begin() + static_cast<std::ptrdiff_t>(y * width), width,
                        screen.pixels.begin() + static_cast<std::ptrdiff_t>(y * pitch) + views[i].left);
        }
    }
    // against a friend the sign and the map are there once, over both halves
    const std::vector<std::uint8_t> below = screen.pixels;
    draw_middle_line(screen, track_.palette);
    DrawList sign;
    append_sign_calls(sign);
    draw_race_calls(scene_, assets_, sign, screen, 0, 0);
    draw_map(screen);
    covered_.resize(below.size());
    for (std::size_t i = 0; i < below.size(); i++) covered_[i] = screen.pixels[i] != below[i];
    const std::size_t line = pitch / 2 - 2;
    for (std::size_t y = 0; y < static_cast<std::size_t>(view_height); y++) {
        for (std::size_t x = line; x < line + 4; x++) covered_[y * pitch + x] = true;
    }
    return screen;
}

}  // namespace funk::sim
