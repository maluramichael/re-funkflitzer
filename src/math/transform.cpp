#include "math/vector3.h"

// FUNCTION: RCRACERS 0x0044e4e0
void Transform(const Vector3& p_in, const Matrix3& p_matrix, Vector3& p_out)
{
    p_out.x = p_in.x * p_matrix.m[0] + p_in.y * p_matrix.m[2] + p_in.z * p_matrix.m[6];
    p_out.y = p_in.x * p_matrix.m[1] + p_in.y * p_matrix.m[3] + p_in.z * p_matrix.m[7];
    p_out.z = p_in.x * p_matrix.m[4] + p_in.y * p_matrix.m[5] + p_in.z * p_matrix.m[8];
}
