#ifndef MATRIX_H
#define MATRIX_H

#include "math/vector3.h"

// the columns of a Matrix3 are the axes of what it turns
inline void Matrix3::SetColumn(int p_column, const Vector3& p_vector)
{
    if (p_column == 0) {
        m[0] = p_vector.x;
        m[2] = p_vector.y;
        m[6] = p_vector.z;
    } else if (p_column == 1) {
        m[1] = p_vector.x;
        m[3] = p_vector.y;
        m[7] = p_vector.z;
    } else {
        m[4] = p_vector.x;
        m[5] = p_vector.y;
        m[8] = p_vector.z;
    }
}

#endif
