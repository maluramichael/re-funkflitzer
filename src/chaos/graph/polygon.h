#ifndef POLYGON_H
#define POLYGON_H

#include "chaos/graph/surface.h"

// 3 to 6 corners; mode 0 flat, 1 depth tested, 3 depth tested and stippled
struct Polygon {
    unsigned int m_count; // 0x00
    LinePoint** m_points; // 0x04
    int m_mode;           // 0x08
};

// one side of the polygon, walked line by line
struct Edge {
    int m_step;      // 0x00, direction through the corner list
    int m_lines;     // 0x04
    int m_index;     // 0x08
    int m_z;         // 0x0c, 16.16
    int m_zStep;     // 0x10
    int m_x;         // 0x14
    int m_xStep;     // 0x18
    int m_direction; // 0x1c
    int m_error;     // 0x20
    int m_errorStep; // 0x24
    int m_errorMax;  // 0x28
};

bool IsClockwise(const LinePoint& p_a, const LinePoint& p_b, const LinePoint& p_c);
void FillPolygon(Polygon* p_polygon, int p_color);
int NextEdge(Edge* p_edge, int p_index);
int StepEdge(Edge* p_edge);

#endif
