#ifndef VECTOR3_H
#define VECTOR3_H

struct Vector3 {
    float x;
    float y;
    float z;

    Vector3& Scale(float p_factor);
    float Length();
};

// 3x3, the element [column * 3 + row] layout is what Transform reads
struct Matrix3 {
    // math/rotation.h
    Matrix3& SetIdentity();                      // 0x418e30
    Matrix3& SetRotation(const Vector3& p_angles); // 0x418cb0

    float m[9];
};

struct Vector2 {
    float x;
    float y;
};

void Transform(const Vector3& p_in, const Matrix3& p_matrix, Vector3& p_out);

#endif
