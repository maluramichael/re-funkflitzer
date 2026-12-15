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

void rotation_xyz(float x, float y, float z, float* m) {
    float sx, sy, sz, czcy, szcy, czsy, szsy;
    __asm {
        mov ecx, m
        fld x
        fld st(0)
        fsin
        fstp sx
        fcos               ; cx
        fld y
        fld st(0)
        fsin
        fstp sy
        fcos               ; cy cx
        fld z
        fld st(0)
        fsin
        fstp sz
        fcos               ; cz cy cx
        mov eax, sx
        mov [ecx + 0x14], eax
        fld st(0)
        fmul st, st(2)
        fstp czcy
        fld sz
        fmul st, st(2)
        fstp szcy
        fld st(0)
        fmul sy
        fstp czsy
        fld sz
        fmul sy
        fst szsy
        fmul sx
        fsubr czcy
        fstp dword ptr [ecx]
        fld czsy
        fmul sx
        fadd szcy
        fstp dword ptr [ecx + 4]
        fld sy
        fmul st, st(3)
        fchs
        fstp dword ptr [ecx + 0x10]
        fld sz
        fmul st, st(3)
        fchs
        fstp dword ptr [ecx + 8]
        fmul st, st(2)
        fstp dword ptr [ecx + 0xc]
        fld szcy
        fmul sx
        fadd czsy
        fstp dword ptr [ecx + 0x18]
        fld czcy
        fmul sx
        fsubr szsy
        fstp dword ptr [ecx + 0x1c]
        fmul st, st(1)
        fstp dword ptr [ecx + 0x20]
        fstp st(0)
    }
}

void slerp_scales(double cosom, float t, float sign, double* scale0, double* scale1) {
    static const double one = 1.0;
    double omega, sinom, s0, s1;
    __asm {
        fld cosom
        fld1                 ; acos (CRT): fpatan(sqrt((1 + x)(1 - x)), x)
        fadd st, st(1)
        fld1
        fsub st, st(2)
        fmulp st(1), st
        fsqrt
        fxch st(1)
        fpatan
        fst omega            ; omega rounded to double, the register keeps 64 bits
        fld st(0)
        fsin
        fst sinom
        fld t
        fsubr one
        fmulp st(2), st      ; (1 - t) omega
        fxch st(1)
        fsin
        fdiv st, st(1)
        fxch st(1)
        fstp st(0)
        fstp s0
        fld t
        fmul omega
        fsin
        fmul sign
        fdiv sinom
        fstp s1
    }
    *scale0 = s0;
    *scale1 = s1;
}

void rotate_z(float angle, float* m) {
    float c;
    __asm {
        mov ecx, m
        fld angle
        fld st(0)
        fcos
        fstp c
        fsin                 ; s stays in the register at 64 bits
        fld dword ptr [ecx]
        fld st(0)
        fmul c
        fld st(2)
        fmul dword ptr [ecx + 4]
        fsubp st(1), st
        fstp dword ptr [ecx]
        fld c
        fmul dword ptr [ecx + 4]
        fxch st(1)
        fmul st, st(2)
        faddp st(1), st
        fstp dword ptr [ecx + 4]
        fld dword ptr [ecx + 8]
        fld st(0)
        fmul c
        fld st(2)
        fmul dword ptr [ecx + 12]
        fsubp st(1), st
        fstp dword ptr [ecx + 8]
        fmul st, st(1)
        fld c
        fmul dword ptr [ecx + 12]
        faddp st(1), st
        fstp dword ptr [ecx + 12]
        fld dword ptr [ecx + 24]
        fld st(0)
        fmul c
        fld st(2)
        fmul dword ptr [ecx + 28]
        fsubp st(1), st
        fstp dword ptr [ecx + 24]
        fld c
        fmul dword ptr [ecx + 28]
        fxch st(1)
        fmul st, st(2)
        faddp st(1), st
        fstp dword ptr [ecx + 28]
        fstp st(0)
    }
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

void rotation_xyz(float x, float y, float z, float* m) {
    const double cx = std::cos(static_cast<double>(x)), cy = std::cos(static_cast<double>(y)),
                 cz = std::cos(static_cast<double>(z));
    const float sx = sin_f(x), sy = sin_f(y), sz = sin_f(z);
    const float czcy = static_cast<float>(cz * cy), szcy = static_cast<float>(sz * cy);
    const float czsy = static_cast<float>(cz * sy);
    const double szsy = static_cast<double>(sz) * sy;
    m[5] = sx;
    m[0] = static_cast<float>(czcy - szsy * sx);
    m[1] = static_cast<float>(static_cast<double>(czsy) * sx + szcy);
    m[4] = static_cast<float>(-(sy * cx));
    m[2] = static_cast<float>(-(sz * cx));
    m[3] = static_cast<float>(cz * cx);
    m[6] = static_cast<float>(static_cast<double>(szcy) * sx + czsy);
    m[7] = static_cast<float>(static_cast<double>(static_cast<float>(szsy)) - static_cast<double>(czcy) * sx);
    m[8] = static_cast<float>(cy * cx);
}

void slerp_scales(double cosom, float t, float sign, double* scale0, double* scale1) {
    const double omega = std::acos(cosom);
    const double sinom = std::sin(omega);
    *scale0 = std::sin((1.0 - t) * omega) / sinom;
    *scale1 = std::sin(t * omega) * sign / sinom;
}

void rotate_z(float angle, float* m) {
    static constexpr int kRows[] = {0, 2, 6};
    const float c = static_cast<float>(std::cos(static_cast<double>(angle)));
    const double s = std::sin(static_cast<double>(angle));
    for (const int row : kRows) {
        const float x = m[row];
        m[row] = static_cast<float>(static_cast<double>(x) * c - s * m[row + 1]);
        m[row + 1] = static_cast<float>(static_cast<double>(c) * m[row + 1] + x * s);
    }
}

#endif

}  // namespace funk::sim::x87
