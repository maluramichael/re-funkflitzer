#ifndef QUATERNION_H
#define QUATERNION_H

#include "math/vector3.h"

struct Quaternion {
    float x;
    float y;
    float z;
    float w;

    Quaternion& FromMatrix(const Matrix3& p_matrix);
    void ToMatrix(Matrix3& p_matrix);
    Quaternion& Slerp(const Quaternion& p_from, const Quaternion& p_to, float p_t);
};

#endif
