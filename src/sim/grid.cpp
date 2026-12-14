// the height grid of a track
#include "chaos/graph/surface.h"
#include "sim/grid.h"

#include <math.h>

// FUNCTION: RCRACERS 0x00414920
float Grid::GetHeight(int p_index)
{
    return *(const unsigned short*) (m_types + m_heightOffset + p_index * 2) * (1.0f / 256.0f) + m_baseHeight;
}

// FUNCTION: RCRACERS 0x00414950
int Grid::IsOutside(const Vector3& p_position)
{
    int x = (int) ((p_position.x - m_originX) * m_scale);
    int y = (int) ((p_position.y - m_originY) * m_scale);

    if (x >= 0 && x < m_width - 1 && y >= 0 && y < m_height - 1) {
        return 0;
    }

    return 1;
}

// how much of the other corner counts: 1 - the fraction of each axis
struct Weights {
    float y;
    float x;
};

inline float Mix(float p_a, float p_b, float p_t, float p_rest)
{
    return p_rest * p_a + p_b * p_t;
}

// FUNCTION: RCRACERS 0x004149b0
float Grid::GetHeight(const Vector3& p_position)
{
    float x = (p_position.x - m_originX) * m_scale;
    float y = (p_position.y - m_originY) * m_scale;
    int cellX = (int) x;
    int cellY = (int) y;

    x -= cellX;
    int index = (cellY << m_shift) + cellX;
    y -= cellY;

    // the original leaves room for a fourth, the last height goes straight into the sum
    float h[4];
    h[0] = GetHeight(index);
    h[1] = GetHeight(index + 1);
    h[2] = GetHeight(index + m_width);

    Weights rest;
    rest.y = 1.0f - y;
    rest.x = 1.0f - x;

    return Mix(Mix(h[0], h[2], y, rest.y), Mix(h[1], GetHeight(index + 1 + m_width), y, rest.y), x, rest.x);
}

// Vector3 has no constructor of its own, the corners only come close with one
struct Vec : public Vector3 {
    Vec() {}
    Vec(float p_x, float p_y, float p_z)
    {
        x = p_x;
        y = p_y;
        z = p_z;
    }
};

inline void Subtract(Vector3& p_result, const Vector3& p_a, const Vector3& p_b)
{
    p_result.x = p_a.x - p_b.x;
    p_result.y = p_a.y - p_b.y;
    p_result.z = p_a.z - p_b.z;
}

inline void StoreScaled(Vector3& p_result, float x, float y, float z, float scale)
{
    x *= scale;
    y *= scale;
    z *= scale;
    p_result.x = x;
    p_result.y = y;
    p_result.z = z;
}

// a * b - c * d, with c kept in a local until the end as in the original
inline float Minor(float p_a, float p_b, float p_c, float p_d)
{
    float value = p_a * p_b;
    float c = p_c;

    value -= c * p_d;
    return value;
}

// Unit normal of the plane spanned by the two edges. Loose floats give the frame of the original, a struct does not.
inline void PlaneNormal(Vector3& p_result, const Vector3& p_u, const Vector3& p_v)
{
    float x = p_u.z * p_v.y - p_u.y * p_v.z;
    float y = Minor(p_v.z, p_u.x, p_u.z, p_v.x);
    float z = p_u.y * p_v.x - p_v.y * p_u.x;
    StoreScaled(p_result, x, y, z, 1.0f / (float) sqrt(z * z + y * y + x * x));
}

// FUNCTION: RCRACERS 0x00414aa0
void Grid::GetNormal(const Vector3& p_position, Vector3* p_normal)
{
    Vec a(p_position.x, p_position.y - 1.0f, 0.0f);
    Vec b(p_position.x - 1.0f, p_position.y + 1.0f, 0.0f);
    Vec c(p_position.x + 1.0f, p_position.y + 1.0f, 0.0f);

    a.z = GetHeight(a);
    b.z = GetHeight(b);
    c.z = GetHeight(c);

    Vector3 v;
    Subtract(v, c, a);
    Vector3 u;
    Subtract(u, b, a);
    PlaneNormal(*p_normal, u, v);
}

// FUNCTION: RCRACERS 0x00414bf0
int Grid::GetType(const Vector3& p_position)
{
    return m_types[GetIndex(p_position)];
}

// FUNCTION: RCRACERS 0x00414c10
int Grid::GetIndex(const Vector3& p_position)
{
    Point cell;
    cell.x = (int) ((p_position.x - m_originX) * m_scale);
    cell.y = (int) ((p_position.y - m_originY) * m_scale);

    return (cell.y << m_shift) + cell.x;
}

// FUNCTION: RCRACERS 0x00414c50
void Grid::GetCell(const Vector3& p_position, Point* p_cell)
{
    p_cell->x = (int) floor((p_position.x - m_originX) * m_scale);
    p_cell->y = (int) floor((p_position.y - m_originY) * m_scale);
}

// FUNCTION: RCRACERS 0x00414ca0
bool Grid::IsInside(const Vector3& p_position)
{
    int x = (int) ((p_position.x - m_originX) * m_scale);
    int y = (int) ((p_position.y - m_originY) * m_scale);

    if (x >= 0 && x < m_width - 1 && y >= 0 && y < m_height - 1) {
        return 1;
    }

    return 0;
}
