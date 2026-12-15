#pragma once
// Small vector and matrix helpers of the simulation (src/math, src/sim/scriptmath.h and the inline helpers in the
// files of src/sim). The original computes on the x87 unit at 53 bits and rounds when a value is stored in a float;
// here a sum of products is formed in double and rounded once, which comes closest on SSE.
// Matrix3 is stored like the original: column 0 is m[0], m[2], m[6], column 1 is m[1], m[3], m[7], column 2 is m[4],
// m[5], m[8].
#include <cmath>
#include <utility>

#include "data/model.h"
#include "gfx/camera.h"

namespace funk::sim {

using funk::Matrix3;
using funk::Vec3;

struct Vec2 {
    float x = 0;
    float y = 0;
};

struct Cell {
    int x = 0;
    int y = 0;
};

inline float to_float(double v) {
    return static_cast<float>(v);
}

inline void set(Vec3& v, float x, float y, float z) {
    v.x = x;
    v.y = y;
    v.z = z;
}

inline Vec3 make_vec3(float x, float y, float z) {
    return Vec3{x, y, z};
}

inline void add(Vec3& r, const Vec3& v) {
    r.x += v.x;
    r.y += v.y;
    r.z += v.z;
}

inline void subtract(Vec3& r, const Vec3& v) {
    r.x -= v.x;
    r.y -= v.y;
    r.z -= v.z;
}

inline void scale_axes(Vec3& v, float f) {
    v.x *= f;
    v.y *= f;
    v.z *= f;
}

inline void negate(Vec3& v) {
    v.x = -v.x;
    v.y = -v.y;
    v.z = -v.z;
}

inline float dot(const Vec3& a, const Vec3& b) {
    return to_float(static_cast<double>(a.x) * b.x + static_cast<double>(a.y) * b.y + static_cast<double>(a.z) * b.z);
}

inline Vec3 cross(const Vec3& a, const Vec3& b) {
    return Vec3{to_float(static_cast<double>(a.y) * b.z - static_cast<double>(a.z) * b.y),
                to_float(static_cast<double>(a.z) * b.x - static_cast<double>(a.x) * b.z),
                to_float(static_cast<double>(a.x) * b.y - static_cast<double>(a.y) * b.x)};
}

// (float) sqrt(x * x + y * y + z * z), the terms summed in double
inline float length(const Vec3& v) {
    return to_float(
        std::sqrt(static_cast<double>(v.x) * v.x + static_cast<double>(v.y) * v.y + static_cast<double>(v.z) * v.z));
}

inline float length2(float x, float y) {
    return to_float(std::sqrt(static_cast<double>(x) * x + static_cast<double>(y) * y));
}

// 0x00410... Distance (scriptmath.h)
inline float distance(const Vec3& from, const Vec3& to) {
    const float z = to.z - from.z;
    const float y = to.y - from.y;
    const float x = to.x - from.x;
    return to_float(std::sqrt(static_cast<double>(x) * x + static_cast<double>(y) * y + static_cast<double>(z) * z));
}

// to the length 1: the sum of the squares in double, the factor in float
inline void normalize(Vec3& v) {
    const float factor = 1.0f / length(v);
    v.x *= factor;
    v.y *= factor;
    v.z *= factor;
}

inline float limit(float value, float min, float max) {
    return value >= max ? max : (value <= min ? min : value);
}

// 0x0044e4e0 Transform: the vector times the columns of the matrix
inline Vec3 apply_matrix(const Vec3& in, const Matrix3& m) {
    return Vec3{to_float(static_cast<double>(in.x) * m[0] + static_cast<double>(in.y) * m[2] +
                         static_cast<double>(in.z) * m[6]),
                to_float(static_cast<double>(in.x) * m[1] + static_cast<double>(in.y) * m[3] +
                         static_cast<double>(in.z) * m[7]),
                to_float(static_cast<double>(in.x) * m[4] + static_cast<double>(in.y) * m[5] +
                         static_cast<double>(in.z) * m[8])};
}

// 0x0044e4b0 Transform
inline Vec2 apply_matrix(const Vec2& in, const Matrix3& m) {
    return Vec2{to_float(static_cast<double>(in.x) * m[0] + static_cast<double>(in.y) * m[2]),
                to_float(static_cast<double>(in.x) * m[1] + static_cast<double>(in.y) * m[3])};
}

// 0x0044e3c0 Multiply
inline void multiply(const Matrix3& a, const Matrix3& b, Matrix3& out) {
    Matrix3 r{};
    const auto d = [](float x, float y) { return static_cast<double>(x) * y; };
    r[0] = to_float(d(a[0], b[0]) + d(a[1], b[2]) + d(a[4], b[6]));
    r[1] = to_float(d(a[0], b[1]) + d(a[1], b[3]) + d(a[4], b[7]));
    r[4] = to_float(d(a[0], b[4]) + d(a[1], b[5]) + d(a[4], b[8]));
    r[2] = to_float(d(a[2], b[0]) + d(a[3], b[2]) + d(a[5], b[6]));
    r[3] = to_float(d(a[2], b[1]) + d(a[3], b[3]) + d(a[5], b[7]));
    r[5] = to_float(d(a[2], b[4]) + d(a[3], b[5]) + d(a[5], b[8]));
    r[6] = to_float(d(a[6], b[0]) + d(a[7], b[2]) + d(a[8], b[6]));
    r[7] = to_float(d(a[6], b[1]) + d(a[7], b[3]) + d(a[8], b[7]));
    r[8] = to_float(d(a[6], b[4]) + d(a[7], b[5]) + d(a[8], b[8]));
    out = r;
}

// 0x00418e30 Matrix3::SetIdentity
inline void set_identity(Matrix3& m) {
    m[1] = m[4] = m[2] = m[6] = m[5] = m[7] = 0.0f;
    m[0] = m[3] = m[8] = 1.0f;
}

// 0x00427a20 Matrix3::SetColumn
inline void set_column(Matrix3& m, int column, const Vec3& v) {
    if (column == 0) {
        m[0] = v.x;
        m[2] = v.y;
        m[6] = v.z;
    } else if (column == 1) {
        m[1] = v.x;
        m[3] = v.y;
        m[7] = v.z;
    } else {
        m[4] = v.x;
        m[5] = v.y;
        m[8] = v.z;
    }
}

inline Vec3 get_column(const Matrix3& m, int column) {
    if (column == 0) return Vec3{m[0], m[2], m[6]};
    if (column == 1) return Vec3{m[1], m[3], m[7]};
    return Vec3{m[4], m[5], m[8]};
}

// not a transpose: the pairs the original swaps
inline void swap_axes(Matrix3& m) {
    std::swap(m[1], m[2]);
    std::swap(m[4], m[6]);
    std::swap(m[5], m[7]);
}

// 0x00418cb0 Matrix3::SetRotation: the cheap cases first
inline void set_rotation(Matrix3& m, const Vec3& angles) {
    const int axes = angles.x != 0.0f ? 3 : angles.y != 0.0f ? 2 : angles.z != 0.0f ? 1 : 0;
    if (axes == 0) {
        set_identity(m);
    } else if (axes == 1) {
        const float angle = angles.z;
        m[4] = m[5] = m[6] = m[7] = 0.0f;
        m[8] = 1.0f;
        m[1] = to_float(std::sin(static_cast<double>(angle)));
        m[0] = to_float(std::cos(static_cast<double>(angle)));
        m[2] = -m[1];
        m[3] = m[0];
    } else {
        const float sx = to_float(std::sin(static_cast<double>(angles.x)));
        const float cx = to_float(std::cos(static_cast<double>(angles.x)));
        const float sy = to_float(std::sin(static_cast<double>(angles.y)));
        const float cy = to_float(std::cos(static_cast<double>(angles.y)));
        const float sz = to_float(std::sin(static_cast<double>(angles.z)));
        const float cz = to_float(std::cos(static_cast<double>(angles.z)));
        const float czcy = to_float(static_cast<double>(cz) * cy);
        const float szcy = to_float(static_cast<double>(sz) * cy);
        const float czsy = to_float(static_cast<double>(cz) * sy);
        const float szsy = to_float(static_cast<double>(sz) * sy);
        m[0] = to_float(static_cast<double>(czcy) - static_cast<double>(szsy) * sx);
        m[1] = to_float(static_cast<double>(czsy) * sx + szcy);
        m[4] = -to_float(static_cast<double>(sy) * cx);
        m[2] = -to_float(static_cast<double>(sz) * cx);
        m[3] = to_float(static_cast<double>(cz) * cx);
        m[5] = sx;
        m[6] = to_float(static_cast<double>(szcy) * sx + czsy);
        m[7] = to_float(static_cast<double>(szsy) - static_cast<double>(czcy) * sx);
        m[8] = to_float(static_cast<double>(cy) * cx);
    }
}

}  // namespace funk::sim
