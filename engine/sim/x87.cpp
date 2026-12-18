#include "sim/x87.h"

#include <cmath>

namespace funk::sim::x87 {

#if defined(_M_IX86) && defined(_MSC_VER) && !defined(__clang__)

float sin_f(float angle) {
    float r;
    __asm {
        fld angle
        fsin
        fstp r
    }
    return r;
}

float cos_f(float angle) {
    float r;
    __asm {
        fld angle
        fcos
        fstp r
    }
    return r;
}

float cos_of(double angle) {
    float r;
    __asm {
        fld angle
        fcos
        fstp r
    }
    return r;
}

double times_sin(double angle, float factor) {
    double r;
    __asm {
        fld angle
        fsin
        fmul factor
        fstp r
    }
    return r;
}

float atan2_f(double y, double x) {
    float r;
    __asm {
        fld y
        fld x
        fpatan
        fstp r
    }
    return r;
}

double minus_atan2(double a, double y, double x) {
    double r;
    __asm {
        fld a
        fld y
        fld x
        fpatan
        fsubp st(1), st
        fstp r
    }
    return r;
}

double plus_atan2(double a, double y, double x) {
    double r;
    __asm {
        fld a
        fld y
        fld x
        fpatan
        faddp st(1), st
        fstp r
    }
    return r;
}

double times_cos(double angle, float factor) {
    double r;
    __asm {
        fld angle
        fcos
        fmul factor
        fstp r
    }
    return r;
}

double cos_cos(float a, float b) {
    double r;
    __asm {
        fld a
        fcos
        fld b
        fcos
        fmulp st(1), st
        fstp r
    }
    return r;
}

double times_atan2(double y, double x, double factor) {
    double r;
    __asm {
        fld y
        fld x
        fpatan
        fmul factor
        fstp r
    }
    return r;
}

double sin_atan2(double y, double x) {
    double r;
    __asm {
        fld y
        fld x
        fpatan
        fsin
        fstp r
    }
    return r;
}

double sin_over_sin_atan2(double a, double y, double x) {
    double r;
    __asm {
        fld a
        fsin
        fld y
        fld x
        fpatan
        fsin
        fdivp st(1), st
        fstp r
    }
    return r;
}

#else

float sin_f(float angle) {
    return static_cast<float>(std::sin(static_cast<double>(angle)));
}

float cos_f(float angle) {
    return static_cast<float>(std::cos(static_cast<double>(angle)));
}

float cos_of(double angle) {
    return static_cast<float>(std::cos(angle));
}

double times_sin(double angle, float factor) {
    return std::sin(angle) * factor;
}

float atan2_f(double y, double x) {
    return static_cast<float>(std::atan2(y, x));
}

double minus_atan2(double a, double y, double x) {
    return a - std::atan2(y, x);
}

double plus_atan2(double a, double y, double x) {
    return a + std::atan2(y, x);
}

double times_cos(double angle, float factor) {
    return std::cos(angle) * factor;
}

double cos_cos(float a, float b) {
    return std::cos(static_cast<double>(a)) * std::cos(static_cast<double>(b));
}

double times_atan2(double y, double x, double factor) {
    return std::atan2(y, x) * factor;
}

double sin_atan2(double y, double x) {
    return std::sin(std::atan2(y, x));
}

double sin_over_sin_atan2(double a, double y, double x) {
    return std::sin(a) / std::sin(std::atan2(y, x));
}

#endif

namespace {
float f(double v) {
    return static_cast<float>(v);
}
double d(float v) {
    return v;
}
}  // namespace

void rotation_xyz(float x, float y, float z, float* m) {
    const float sx = sin_f(x), sy = sin_f(y), sz = sin_f(z);
    const float czcy = f(cos_cos(z, y)), szcy = f(times_cos(y, sz)), czsy = f(times_cos(z, sy));
    const double szsy = d(sz) * sy;
    m[0] = f(czcy - szsy * sx);
    m[1] = f(d(czsy) * sx + szcy);
    m[2] = f(-times_cos(x, sz));
    m[3] = f(cos_cos(z, x));
    m[4] = f(-times_cos(x, sy));
    m[5] = sx;
    m[6] = f(d(szcy) * sx + czsy);
    m[7] = f(d(f(szsy)) - d(czcy) * sx);
    m[8] = f(cos_cos(y, x));
}

void rotate_z(float angle, float* m) {
    const float c = cos_f(angle);
    static constexpr int kRows[] = {0, 2, 6};
    for (const int row : kRows) {
        const float x = m[row], y = m[row + 1];
        m[row] = f(d(x) * c - times_sin(angle, y));
        m[row + 1] = f(d(c) * y + times_sin(angle, x));
    }
}

void slerp_scales(double cosom, float t, float sign, double* scale0, double* scale1) {
    // omega = acos(cosom) the way the CRT computes it, kept at 64 bits inside the helpers
    const double side = std::sqrt((1.0 + cosom) * (1.0 - cosom));
    const double omega = plus_atan2(0.0, side, cosom);  // rounded to double
    *scale0 = sin_over_sin_atan2(times_atan2(side, cosom, 1.0 - t), side, cosom);
    *scale1 = times_sin(t * omega, sign) / sin_atan2(side, cosom);
}

}  // namespace funk::sim::x87
