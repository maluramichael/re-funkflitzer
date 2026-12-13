#ifndef GRID_H
#define GRID_H

#include "math/vector3.h"

struct Point;

// The .grd file of a track: a surface type per cell and a height per corner, both on a regular grid.
// Name invented, the class has no RTTI.
struct Grid {
    float GetHeight(int p_index);
    int IsOutside(const Vector3& p_position);
    // interpolated between the four corners around p_position
    float GetHeight(const Vector3& p_position);
    void GetNormal(const Vector3& p_position, Vector3* p_normal);
    int GetType(const Vector3& p_position);
    int GetIndex(const Vector3& p_position);
    void GetCell(const Vector3& p_position, Point* p_cell);
    bool IsInside(const Vector3& p_position);

    char m_unk0x00[8];
    float m_originX;        // 0x08
    float m_originY;        // 0x0c
    float m_baseHeight;     // 0x10
    float m_scale;          // 0x14, cells per unit
    int m_shift;            // 0x18, log2 of the row length
    int m_width;            // 0x1c
    int m_height;           // 0x20
    int m_heightOffset;     // 0x24, of the 8.8 fixed point heights, from m_types
    unsigned char m_types[1]; // 0x28
};

#endif
