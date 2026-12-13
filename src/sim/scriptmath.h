#ifndef SCRIPTMATH_H
#define SCRIPTMATH_H

// small helpers of the objects the scripts control
#include "math/vector3.h"

#include <math.h>

inline float Distance(const Vector3& p_from, const Vector3& p_to)
{
    float z = p_to.z - p_from.z;
    float y = p_to.y - p_from.y;
    float x = p_to.x - p_from.x;

    return (float) sqrt(x * x + y * y + z * z);
}

// 0 to p_max
inline int Clamp(int p_value, int p_max)
{
    return p_value < p_max ? (p_value > 0 ? p_value : 0) : p_max;
}

inline void Set(Vector3& p_result, float p_x, float p_y, float p_z)
{
    p_result.x = p_x;
    p_result.y = p_y;
    p_result.z = p_z;
}

inline void Multiply(Vector3& p_result, float p_factor)
{
    p_result.x *= p_factor;
    p_result.y *= p_factor;
    p_result.z *= p_factor;
}

inline void Add(Vector3& p_result, const Vector3& p_vector)
{
    p_result.x += p_vector.x;
    p_result.y += p_vector.y;
    p_result.z += p_vector.z;
}

#endif
