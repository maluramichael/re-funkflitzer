#include "sim/vehicle_draw.h"

#include <cmath>

#include "sim/track_parts.h"

namespace funk::sim {

namespace {

inline double D(float v) {
    return v;
}
inline float F(double v) {
    return static_cast<float>(v);
}

ModelKey make_key(const Vec3& offset, const Matrix3& rotation) {
    ModelKey key;
    key.offset = offset;
    key.rotation = rotation;
    return key;
}

}  // namespace

void append_vehicle_calls(const RaceSim& sim, const Vehicle& v, DrawList& list, std::vector<DrawCall> between) {
    if ((v.unk0x134 & 1) == 1 || (v.unk0x134 & 2) == 2) return;
    const CarAssets& assets = sim.car_assets[static_cast<std::size_t>(v.model_index)];
    const Model& model = sim.car_models[static_cast<std::size_t>(v.model_index)];

    // the shadow lies on the ground under the car
    {
        Matrix3 ground;
        v.get_matrix(&ground);
        swap_axes(ground);
        DrawCall base;
        base.kind = DrawCall::Kind::part;
        base.archive = assets.model_archive;
        base.entry = assets.shadow_entry;
        base.transform.frame = 0;
        base.transform.position = Vec3{v.position.x, v.position.y, sim.grid.get_height(v.position) + 0.1f};
        base.transform.rotation = ground;
        base.transform.shadow = 1;
        const Model& shadow = sim.shadow_models[static_cast<std::size_t>(v.model_index)];
        for (int i = 1; i < static_cast<int>(shadow.parts.size()); i++) {
            DrawCall c = base;
            c.part = i;
            list.calls.push_back(std::move(c));
        }
    }

    for (DrawCall& c : between) list.calls.push_back(std::move(c));

    ModelTransform transform;
    transform.frame = 0;
    transform.position = v.position;
    transform.rotation = v.matrix;
    swap_axes(transform.rotation);
    transform.shadow = 0;
    transform.color = 0;
    const float up = v.matrix[8];
    if (up < 0.0f) transform.position.z -= F(D(up) * v.car_type->unk0x1ac);

    DrawCall base;
    base.kind = DrawCall::Kind::part;
    base.archive = assets.model_archive;
    base.entry = assets.model_entry;
    base.texture_archive = assets.texture_archive;
    base.texture_entry = (v.unk0x134 & 0x100) == 0x100 ? assets.shadow_texture_entry : assets.texture_entry;
    base.stipple = (v.unk0x134 & 0x20) == 0x20;

    Vec3 steering;
    v.get_steering(&steering);

    const int count = static_cast<int>(model.parts.size()) - 1;
    for (int i = 1; i <= count; i++) {
        DrawCall c = base;
        c.part = i;
        c.transform = transform;
        c.has_key = true;
        if (v.steering_part == i) {
            const float angle = F(std::atan2(static_cast<double>(v.sway.y), static_cast<double>(v.sway.x)));
            Matrix3 rotation;
            set_rotation(rotation, Vec3{0.0f, 0.0f, angle});
            c.key = make_key(Vec3{}, rotation);
            const unsigned frames = frame_count_of(model, i);
            const float length =
                F(std::sqrt(static_cast<double>(v.sway.x) * v.sway.x + static_cast<double>(v.sway.y) * v.sway.y));
            int frame = static_cast<int>(std::lround(std::fabs(D(length)) * frames));
            frame = frame < static_cast<int>(frames) ? (frame > 0 ? frame : 0) : static_cast<int>(frames);
            c.transform.frame = frame;
        } else if (v.wheel_parts[0] == i || v.wheel_parts[1] == i) {
            Vec3 offset;
            v.get_wheel_offset(v.wheel_parts[0] != i ? 1 : 0, &offset);
            Matrix3 rotation;
            set_rotation(rotation, steering);
            c.key = make_key(offset, rotation);
        } else if (v.wheel_parts[3] == i || v.wheel_parts[2] == i) {
            Vec3 offset;
            v.get_wheel_offset((v.wheel_parts[3] == i ? 1 : 0) + 2, &offset);
            Matrix3 rotation;
            if (v.type == 2) {
                set_rotation(rotation, Vec3{steering.x, steering.y, -steering.z});
            } else {
                set_rotation(rotation, Vec3{0.0f, steering.y, 0.0f});
            }
            c.key = make_key(offset, rotation);
        } else {
            c.has_key = false;
        }
        list.calls.push_back(std::move(c));
    }
}

void follow_vehicle(const Camera& camera, const Vehicle& v, int view_width, int view_height, int backdrop_width,
                    int backdrop_height, int& scroll_x, int& scroll_y) {
    LinePoint screen;
    camera.project_point(v.position, scroll_x, scroll_y, screen);

    const int half_width = view_width / 2;
    const int half_height = view_height / 2;
    float x = static_cast<float>(screen.x - half_width);
    float y = static_cast<float>(screen.y - half_height);
    float length = F(std::sqrt(static_cast<double>(x) * x + static_cast<double>(y) * y));

    if (length > 20.0f) {
        length = F(20.0 / D(length));
        x *= length;
        y *= length;
    }

    const int sx = static_cast<int>(screen.x - x);
    const int sy = static_cast<int>(screen.y - y);
    int nx = scroll_x + (sx - half_width);
    int ny = scroll_y + (sy - half_height);
    if (nx < 0) nx = 0;
    if (backdrop_width - view_width < nx) nx = backdrop_width - view_width;
    if (ny < 0) ny = 0;
    if (backdrop_height - view_height < ny) ny = backdrop_height - view_height;
    scroll_x = nx;
    scroll_y = ny;
}

}  // namespace funk::sim
