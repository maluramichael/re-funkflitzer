#pragma once
#include <cmath>
// The x87 instructions of the original whose results SSE cannot reproduce bit for bit. fsin, fcos and fpatan give a
// 64-bit result that does not depend on the precision control; the original stores it to a float or goes on with it in
// a register. Everything else (+ - * / and fsqrt at 53 bits, control word 0x27f) is the same as double arithmetic.
// Without the x87 unit (x64 builds) the C library functions stand in, close but not bit for bit.

namespace funk::sim::x87 {

float sin_f(float angle);                          // (float) fsin
float cos_f(float angle);                          // (float) fcos
float cos_of(double angle);                        // (float) fcos of an angle held at 53 bits
double times_sin(double angle, float factor);      // fsin(angle) * factor, the sine at 64 bits, the product at 53
float atan2_f(double y, double x);                 // (float) fpatan, atan(y / x) in the quadrant of x and y
double minus_atan2(double a, double y, double x);  // a - fpatan(y, x), the difference rounded once to 53 bits
double plus_atan2(double a, double y, double x);   // a + fpatan(y, x), the sum rounded once to 53 bits
double times_cos(double angle, float factor);      // fcos(angle) * factor, the cosine at 64 bits, the product at 53
double cos_cos(float a, float b);                  // fcos(a) * fcos(b), both at 64 bits, the product at 53
// The angle atan(y / x) stays at 64 bits, the result is rounded to 53.
double times_atan2(double y, double x, double factor);      // angle * factor
double sin_atan2(double y, double x);                       // fsin(angle)
double sin_over_sin_atan2(double a, double y, double x);    // fsin(a) / fsin(angle)

// Matrix3::SetRotation (0x00418cb0) about more than one axis: the cosines stay in registers at 64 bits, the sines
// are stored. `m` gets the nine floats in the order of Matrix3.
void rotation_xyz(float x, float y, float z, float* m);

// Vehicle::Rotate (0x004243d0): turns the pairs (m0 m1), (m2 m3), (m6 m7) by angle; the cosine is stored, the sine
// stays in the register at 64 bits
void rotate_z(float angle, float* m);

// Quaternion::Slerp (0x0044e800) for angles that are not tiny: the two weights, with the CRT acos (fpatan) and fsin
// at 64 bits as the original computes them
void slerp_scales(double cosom, float t, float sign, double* scale0, double* scale1);

// __ftol (0x0044e3b0), the original's own float to int: a bare fistp, so it rounds to the nearest integer (ties to
// even) instead of cutting off like C. Every (int) cast of a float in the original goes through it.
inline int ftol(double v) {
    if (!(v >= -2147483648.0 && v < 2147483648.0)) return static_cast<int>(0x80000000u);  // the integer indefinite
    return static_cast<int>(std::nearbyint(v));
}

}  // namespace funk::sim::x87
