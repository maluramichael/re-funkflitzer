#ifndef VECTOR3_H
#define VECTOR3_H

struct Vector3 {
    float x;
    float y;
    float z;

    Vector3& Scale(float p_factor);
    Vector3& Add(const Vector3& p_vector); // 0x423070
    float Length();
    Vector3& Set(const Vector3& p_vector);  // 0x4123c0
};

// 3x3, the element [column * 3 + row] layout is what Transform reads
struct Matrix3 {
    // math/rotation.h
    Matrix3& SetIdentity();                      // 0x418e30
    Matrix3& SetRotation(const Vector3& p_angles); // 0x418cb0
    Matrix3& Rotate(float p_sin, float p_cos);       // 0x421d70, about the third axis
    void SetColumn(int p_column, const Vector3& p_vector); // 0x427a20, math/matrix.h

    float m[9];
};

struct Vector2 {
    float x;
    float y;
};

void Transform(const Vector2& p_in, const Matrix3& p_matrix, Vector2& p_out); // 0x44e4b0
void Transform(const Vector3& p_in, const Matrix3& p_matrix, Vector3& p_out);

#endif
