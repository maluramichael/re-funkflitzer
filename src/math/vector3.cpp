#include "math/vector3.h"

#include <math.h>

// FUNCTION: RCRACERS 0x004106a0
Vector3& Vector3::Scale(float p_factor)
{
    x *= p_factor;
    y *= p_factor;
    z *= p_factor;
    return *this;
}

inline float Magnitude(float p_x, float p_y, float p_z)
{
    return (float) sqrt(p_x * p_x + p_y * p_y + p_z * p_z);
}

// FUNCTION: RCRACERS 0x00412390
float Vector3::Length()
{
    return Magnitude(x, y, z);
}
