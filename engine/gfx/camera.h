#pragma once
// The fixed camera of a track (Camera, src/sim/camera.cpp). The track model track.mod carries where the backdrop was
// rendered from (CameraSetup: position, target, field of view); the camera projects world points onto backdrop
// pixels with the same numbers, so models line up with the prerendered picture and its depth image track.zbx.
#include "data/model.h"
#include "gfx/surface.h"  // LinePoint

namespace funk {

// A matrix in the storage order of the original (Matrix3, src/math/matrix.h): column 0 is m[0], m[2], m[6], column 1
// is m[1], m[3], m[7], column 2 is m[4], m[5], m[8].
using Matrix3 = std::array<float, 9>;

// p_out = (in . column 0, in . column 1, in . column 2): Transform, 0x0044e4e0.
inline Vec3 transform(const Vec3& in, const Matrix3& m) {
    return {in.x * m[0] + in.y * m[2] + in.z * m[6], in.x * m[1] + in.y * m[3] + in.z * m[7],
            in.x * m[4] + in.y * m[5] + in.z * m[8]};
}

struct Projection {
    int x = 0;
    int y = 0;
    int depth = 0;
    float size = 0;  // how big a radius appears there, in pixels
};

class Camera {
public:
    // Camera::SetModel, 0x00410450. The backdrop size sets the zoom (half its width over tan of half the field of
    // view) and the centre of the projection.
    void set_model(const Model& track_model, int backdrop_width, int backdrop_height);
    // The same from the numbers directly: the fixed camera of the menu pages sets them in VehicleDisplay::Begin
    // (0x00431d30) and hands the camera to SetModel.
    void set(const Vec3& position, const Vec3& target, float fov, int backdrop_width, int backdrop_height);

    // Camera::ProjectPoint, 0x00410230: false behind the camera. scroll_x/y is the backdrop pixel at the top left
    // of the view (g_scrollX, g_scrollY).
    bool project_point(const Vec3& world, int scroll_x, int scroll_y, LinePoint& out) const;
    // Camera::Project, 0x00410330: also how big something of `radius` appears.
    bool project(const Vec3& world, float radius, int scroll_x, int scroll_y, Projection& out) const;

    Vec3 position;
    Vec3 target;
    float fov = 0;
    Matrix3 rotation{};  // columns right, forward, up
    float zoom = 0;
    int center_x = 0;
    int center_y = 0;
};

// The depth as the depth table stores it: 16 per world unit, clamped to 16 bits.
std::uint16_t to_depth(float distance);

}  // namespace funk
