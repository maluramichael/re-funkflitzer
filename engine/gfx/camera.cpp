#include "gfx/camera.h"

#include <cmath>

namespace funk {

namespace {

// Normalize as the original does it: the length in double, stored as float, then the factor 1 / length in double.
void normalize(Vec3& v) {
    const float length = static_cast<float>(
        std::sqrt(static_cast<double>(v.x) * v.x + static_cast<double>(v.y) * v.y + static_cast<double>(v.z) * v.z));
    if (length != 0.0f) {
        const float factor = static_cast<float>(1.0 / length);
        v.x *= factor;
        v.y *= factor;
        v.z *= factor;
    }
}

void set_column(Matrix3& m, int column, const Vec3& v) {
    static constexpr int kIndex[3][3] = {{0, 2, 6}, {1, 3, 7}, {4, 5, 8}};
    m[kIndex[column][0]] = v.x;
    m[kIndex[column][1]] = v.y;
    m[kIndex[column][2]] = v.z;
}

// The offset of `world` from the camera, turned into camera axes: x right, y forward (the distance), z up.
Vec3 to_view(const Camera& camera, const Vec3& world) {
    const Vec3 offset{world.x - camera.position.x, world.y - camera.position.y, world.z - camera.position.z};
    return transform(offset, camera.rotation);
}

}  // namespace

std::uint16_t to_depth(float distance) {
    float depth = distance * 16.0f;
    if (depth >= 65535.0f) {
        depth = 65535.0f;
    } else if (depth <= 0.0f) {
        depth = 0.0f;
    }
    return static_cast<std::uint16_t>(depth);
}

void Camera::set_model(const Model& track_model, int backdrop_width, int backdrop_height) {
    set(track_model.camera_position, track_model.camera_target, track_model.camera_fov, backdrop_width,
        backdrop_height);
}

void Camera::set(const Vec3& new_position, const Vec3& new_target, float new_fov, int backdrop_width,
                 int backdrop_height) {
    position = new_position;
    target = new_target;
    fov = new_fov;

    Vec3 forward{target.x - position.x, target.y - position.y, target.z - position.z};
    // forward x (0, 0, 1)
    Vec3 right{forward.y, -forward.x, 0.0f};
    Vec3 up{right.y * forward.z - right.z * forward.y, right.z * forward.x - right.x * forward.z,
            right.x * forward.y - right.y * forward.x};
    normalize(right);
    normalize(forward);
    normalize(up);
    set_column(rotation, 0, right);
    set_column(rotation, 1, forward);
    set_column(rotation, 2, up);

    const float tangent = static_cast<float>(std::tan(fov * 0.5f * (3.14159265358979323846 / 180.0)));
    center_x = backdrop_width / 2;  // whole pixels, the zoom too
    zoom = tangent == 0.0f ? 1e20f : static_cast<float>(center_x) / tangent;
    center_y = backdrop_height / 2;
}

bool Camera::project_point(const Vec3& world, int scroll_x, int scroll_y, LinePoint& out) const {
    const Vec3 view = to_view(*this, world);
    if (view.y > 0.0f) {
        const float sx = view.x * zoom / view.y;
        const float sy = view.z * zoom / view.y;
        out.x = center_x - scroll_x + static_cast<int>(sx);
        out.y = center_y - static_cast<int>(sy) - scroll_y;
        out.z = to_depth(view.y);
        return true;
    }
    return false;
}

bool Camera::project(const Vec3& world, float radius, int scroll_x, int scroll_y, Projection& out) const {
    const Vec3 view = to_view(*this, world);
    if (view.y > 0.0f) {
        const float sx = view.x * zoom / view.y;
        const float sy = view.z * zoom / view.y;
        out.x = center_x - scroll_x + static_cast<int>(sx);
        out.y = center_y - static_cast<int>(sy) - scroll_y;
        out.depth = to_depth(view.y);
        out.size = radius * zoom / view.y;
        return true;
    }
    return false;
}

}  // namespace funk
