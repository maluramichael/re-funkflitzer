#ifndef TEXTURE_H
#define TEXTURE_H

#include "chaos/graph/surface.h"

// position in the texture, in 1/256 of its size
struct TexPoint {
    int u;
    int v;
};

// one side of a textured polygon, walked line by line, SIZE 0x3c
struct TexEdge {
    int m_step;      // 0x00, direction through the corner list
    int m_lines;     // 0x04
    int m_index;     // 0x08
    int m_u;         // 0x0c, 16.16
    int m_v;         // 0x10
    int m_z;         // 0x14
    int m_uStep;     // 0x18
    int m_vStep;     // 0x1c
    int m_zStep;     // 0x20
    int m_x;         // 0x24
    int m_xStep;     // 0x28
    int m_direction; // 0x2c
    int m_error;     // 0x30
    int m_errorStep; // 0x34
    int m_errorMax;  // 0x38
};

void DrawTexturedPolygon();
int NextTexEdge(TexEdge* p_edge, int p_index);
int StepTexEdge(TexEdge* p_edge);

// p_a / p_b in 16.16
int __cdecl FixedDiv(int p_a, int p_b);

#endif
