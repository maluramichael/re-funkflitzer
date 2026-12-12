#include "math/vector3.h"

// FUNCTION: RCRACERS 0x0044e3c0
void Multiply(const Matrix3& p_a, const Matrix3& p_b, Matrix3& p_out)
{
    p_out.m[0] = p_a.m[0] * p_b.m[0] + p_a.m[1] * p_b.m[2] + p_a.m[4] * p_b.m[6];
    p_out.m[1] = p_a.m[0] * p_b.m[1] + p_a.m[1] * p_b.m[3] + p_a.m[4] * p_b.m[7];
    p_out.m[4] = p_a.m[0] * p_b.m[4] + p_a.m[1] * p_b.m[5] + p_a.m[4] * p_b.m[8];
    p_out.m[2] = p_a.m[2] * p_b.m[0] + p_a.m[3] * p_b.m[2] + p_a.m[5] * p_b.m[6];
    p_out.m[3] = p_a.m[2] * p_b.m[1] + p_a.m[3] * p_b.m[3] + p_a.m[5] * p_b.m[7];
    p_out.m[5] = p_a.m[2] * p_b.m[4] + p_a.m[3] * p_b.m[5] + p_a.m[5] * p_b.m[8];
    p_out.m[6] = p_a.m[6] * p_b.m[0] + p_a.m[7] * p_b.m[2] + p_a.m[8] * p_b.m[6];
    p_out.m[7] = p_a.m[6] * p_b.m[1] + p_a.m[7] * p_b.m[3] + p_a.m[8] * p_b.m[7];
    p_out.m[8] = p_a.m[6] * p_b.m[4] + p_a.m[7] * p_b.m[5] + p_a.m[8] * p_b.m[8];
}

// FUNCTION: RCRACERS 0x0044e4b0
void Transform(const Vector2& p_in, const Matrix3& p_matrix, Vector2& p_out)
{
    p_out.x = p_in.x * p_matrix.m[0] + p_in.y * p_matrix.m[2];
    p_out.y = p_in.x * p_matrix.m[1] + p_in.y * p_matrix.m[3];
}

// FUNCTION: RCRACERS 0x0044e4e0
void Transform(const Vector3& p_in, const Matrix3& p_matrix, Vector3& p_out)
{
    p_out.x = p_in.x * p_matrix.m[0] + p_in.y * p_matrix.m[2] + p_in.z * p_matrix.m[6];
    p_out.y = p_in.x * p_matrix.m[1] + p_in.y * p_matrix.m[3] + p_in.z * p_matrix.m[7];
    p_out.z = p_in.x * p_matrix.m[4] + p_in.y * p_matrix.m[5] + p_in.z * p_matrix.m[8];
}
