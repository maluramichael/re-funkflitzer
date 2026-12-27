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
#include "sim/x87.h"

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

// 0x0044e4e0 Transform: the vector times the columns of the matrix, each sum in the order of the original
inline Vec3 apply_matrix(const Vec3& in, const Matrix3& m) {
    const auto d = [](float x, float y) { return static_cast<double>(x) * y; };
    return Vec3{to_float(d(m[2], in.y) + d(m[6], in.z) + d(in.x, m[0])),
                to_float(d(m[1], in.x) + d(m[3], in.y) + d(m[7], in.z)),
                to_float(d(m[4], in.x) + d(m[5], in.y) + d(m[8], in.z))};
}

// 0x0044e4b0 Transform
inline Vec2 apply_matrix(const Vec2& in, const Matrix3& m) {
    return Vec2{to_float(static_cast<double>(in.x) * m[0] + static_cast<double>(in.y) * m[2]),
                to_float(static_cast<double>(in.x) * m[1] + static_cast<double>(in.y) * m[3])};
}

// 0x0044e3c0 Multiply: out = a * b, each sum in the order of the original
inline void multiply(const Matrix3& a, const Matrix3& b, Matrix3& out) {
    Matrix3 r{};
    const auto d = [](float x, float y) { return static_cast<double>(x) * y; };
    r[0] = to_float(d(a[0], b[0]) + d(a[1], b[2]) + d(a[4], b[6]));
    r[1] = to_float(d(a[1], b[3]) + d(a[4], b[7]) + d(a[0], b[1]));
    r[4] = to_float(d(a[1], b[5]) + d(a[4], b[8]) + d(a[0], b[4]));
    r[2] = to_float(d(a[3], b[2]) + d(a[2], b[0]) + d(a[5], b[6]));
    r[3] = to_float(d(a[5], b[7]) + d(a[3], b[3]) + d(a[2], b[1]));
    r[5] = to_float(d(a[5], b[8]) + d(a[3], b[5]) + d(a[2], b[4]));
    r[6] = to_float(d(a[6], b[0]) + d(a[8], b[6]) + d(a[7], b[2]));
    r[7] = to_float(d(a[8], b[7]) + d(a[7], b[3]) + d(a[6], b[1]));
    r[8] = to_float(d(a[8], b[8]) + d(a[7], b[5]) + d(a[6], b[4]));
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
        m[1] = x87::sin_f(angle);
        m[0] = x87::cos_f(angle);
        m[2] = -m[1];
        m[3] = m[0];
    } else {
        x87::rotation_xyz(angles.x, angles.y, angles.z, &m[0]);
    }
}

// A setting the simulation divides by. The original trusts RCRacers.ini; with 0 there it calculates on with infinite
// values, here the fallback takes its place. Every other value stays as it is.
inline double divisor(double value, double fallback) {
    const double size = value < 0 ? -value : value;
    return size >= 1e-6 && size <= 1e9 ? value : fallback;
}

}  // namespace funk::sim
