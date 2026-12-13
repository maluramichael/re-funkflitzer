#ifndef ROTATION_H
#define ROTATION_H

// the rotation matrix of three angles, inline in the original: the copies it did not expand sit behind the props
#include "math/vector3.h"

#include <math.h>

__forceinline void SinCos(float p_angle, float& p_sin, float& p_cos)
{
    p_sin = (float) sin(p_angle);
    p_cos = (float) cos(p_angle);
}

__forceinline void RotationZ(Matrix3& p_matrix, float p_angle)
{
    p_matrix.m[4] = p_matrix.m[5] = p_matrix.m[6] = p_matrix.m[7] = 0.0f;
    p_matrix.m[8] = 1.0f;
    p_matrix.m[1] = (float) sin(p_angle);
    p_matrix.m[0] = (float) cos(p_angle);
    p_matrix.m[2] = -p_matrix.m[1];
    p_matrix.m[3] = p_matrix.m[0];
}

__forceinline void RotationXYZ(Matrix3& p_matrix, const Vector3& p_angles)
{
    float sx;
    float cx;
    float sy;
    float cy;
    float sz;
    float cz;

    SinCos(p_angles.x, sx, cx);
    p_matrix.m[5] = sx;
    SinCos(p_angles.y, sy, cy);
    SinCos(p_angles.z, sz, cz);

    float czcy = cz * cy;
    float szcy = sz * cy;
    float czsy = cz * sy;
    float szsy = sz * sy;

    p_matrix.m[0] = czcy - szsy * sx;
    p_matrix.m[1] = czsy * sx + szcy;
    p_matrix.m[4] = -(sy * cx);
    p_matrix.m[2] = -(sz * cx);
    p_matrix.m[3] = cz * cx;
    p_matrix.m[6] = szcy * sx + czsy;
    p_matrix.m[7] = szsy - czcy * sx;
    p_matrix.m[8] = cy * cx;
}

#ifndef MATRIX_IDENTITY_OUT_OF_LINE
inline Matrix3& Matrix3::SetIdentity()
{
    m[1] = m[4] = m[2] = m[6] = m[5] = m[7] = 0.0f;
    m[0] = m[3] = m[8] = 1.0f;
    return *this;
}
#endif

// the cheap cases first
inline Matrix3& Matrix3::SetRotation(const Vector3& p_angles)
{
    int axes = p_angles.x != 0.0f ? 3 : p_angles.y != 0.0f ? 2 : p_angles.z != 0.0f ? 1 : 0;

    switch (axes) {
    case 0:
        SetIdentity();
        break;
    case 1:
    {
        float angle = p_angles.z;
        m[4] = m[5] = m[6] = m[7] = 0.0f;
        m[8] = 1.0f;
        m[1] = (float) sin(angle);
        m[0] = (float) cos(angle);
        m[2] = -m[1];
        m[3] = m[0];
        break;
    }
    case 2:
    case 3: {
        float sx;
        float cx;
        float sy;
        float cy;
        float sz;
        float cz;

        SinCos(p_angles.x, sx, cx);
        SinCos(p_angles.y, sy, cy);
        SinCos(p_angles.z, sz, cz);

        float czcy = cz * cy;
        float szcy = sz * cy;
        float czsy = cz * sy;
        float szsy = sz * sy;

        m[0] = czcy - szsy * sx;
        m[1] = czsy * sx + szcy;
        m[4] = -(sy * cx);
        m[2] = -(sz * cx);
        m[3] = cz * cx;
        m[5] = sx;
        m[6] = szcy * sx + czsy;
        m[7] = szsy - czcy * sx;
        m[8] = cy * cx;
        break;
    }
    }

    return *this;
}

#endif
