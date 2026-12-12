#include "math/quaternion.h"

#include <math.h>

// FUNCTION: RCRACERS 0x0044e530
Quaternion& Quaternion::FromMatrix(const Matrix3& p_matrix)
{
    static const int next[3] = {1, 2, 0};
    float trace = p_matrix.m[0] + p_matrix.m[3] + p_matrix.m[8];

    if (trace > 0.0f) {
        float s = (float) sqrt(trace + 1.0f);
        w = s * 0.5f;
        s = 0.5f / s;
        x = (p_matrix.m[7] - p_matrix.m[5]) * s;
        y = (p_matrix.m[4] - p_matrix.m[6]) * s;
        z = (p_matrix.m[2] - p_matrix.m[1]) * s;
    }
    else {
        float a[3][3];
        float q[4];

        a[0][0] = p_matrix.m[0];
        a[0][1] = p_matrix.m[1];
        a[0][2] = p_matrix.m[4];
        a[1][0] = p_matrix.m[2];
        a[1][1] = p_matrix.m[3];
        a[1][2] = p_matrix.m[5];
        a[2][0] = p_matrix.m[6];
        a[2][1] = p_matrix.m[7];
        a[2][2] = p_matrix.m[8];

        int i = 0;

        if (a[1][1] > a[0][0]) {
            i = 1;
        }

        if (a[2][2] > a[i][i]) {
            i = 2;
        }

        int j = next[i];
        int k = next[j];
        float s = (float) sqrt((a[i][i] - (a[j][j] + a[k][k])) + 1.0f);

        q[i] = s * 0.5f;

        if (s != 0.0f) {
            s = 0.5f / s;
        }

        q[3] = (a[k][j] - a[j][k]) * s;
        q[j] = (a[i][j] + a[j][i]) * s;
        q[k] = (a[i][k] + a[k][i]) * s;

        x = q[0];
        y = q[1];
        z = q[2];
        w = q[3];
    }

    return *this;
}

// FUNCTION: RCRACERS 0x0044e6c0
void Quaternion::ToMatrix(Matrix3& p_matrix)
{
    if (fabs(x) < 1e-6 && fabs(y) < 1e-6 && fabs(z) < 1e-6) {
        p_matrix.m[1] = p_matrix.m[4] = p_matrix.m[2] = p_matrix.m[6] = p_matrix.m[5] = p_matrix.m[7] = 0.0f;
        p_matrix.m[0] = p_matrix.m[3] = p_matrix.m[8] = 1.0f;
        return;
    }

    float x2 = x + x;
    float y2 = y + y;
    float z2 = z + z;
    float wx = x2 * w;
    float wy = y2 * w;
    float wz = z2 * w;
    float xx = x2 * x;
    float xy = y2 * x;
    float xz = z2 * x;
    float yy = y2 * y;
    float yz = z2 * y;
    float zz = z2 * z;

    p_matrix.m[0] = 1.0f - (zz + yy);
    p_matrix.m[1] = xy - wz;
    p_matrix.m[4] = xz + wy;
    p_matrix.m[2] = xy + wz;
    p_matrix.m[3] = 1.0f - (zz + xx);
    p_matrix.m[5] = yz - wx;
    p_matrix.m[6] = xz - wy;
    p_matrix.m[7] = yz + wx;
    p_matrix.m[8] = 1.0f - (yy + xx);
}

// FUNCTION: RCRACERS 0x0044e800
Quaternion& Quaternion::Slerp(const Quaternion& p_from, const Quaternion& p_to, float p_t)
{
    double cosom = p_from.x * p_to.x + p_from.y * p_to.y + p_from.z * p_to.z + p_from.w * p_to.w;
    float sign;

    if (cosom < 0.0) {
        cosom = -cosom;
        sign = -1.0f;
    }
    else {
        sign = 1.0f;
    }

    double scale0;
    double scale1;

    if (1.0 - cosom > 1e-5) {
        double omega = acos(cosom);
        double sinom = sin(omega);
        scale0 = sin((1.0 - p_t) * omega) / sinom;
        scale1 = sin(p_t * omega) * sign / sinom;
    }
    else {
        scale0 = 1.0 - p_t;
        scale1 = sign * p_t;
    }

    x = p_from.x * scale0 + p_to.x * scale1;
    y = p_from.y * scale0 + p_to.y * scale1;
    z = p_from.z * scale0 + p_to.z * scale1;
    w = p_from.w * scale0 + p_to.w * scale1;
    return *this;
}
