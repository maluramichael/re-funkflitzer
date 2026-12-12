// flat shaded polygons; m_second is the 16 bit depth table
#include <string.h>

#include "chaos/graph/polygon.h"
#include "chaos/graph/texture.h"

// GLOBAL: RCRACERS 0x010f4f88
int g_topCorner;

// GLOBAL: RCRACERS 0x010f4f90
Edge g_leftEdge;

// GLOBAL: RCRACERS 0x010f4fc0
Edge g_rightEdge;

// GLOBAL: RCRACERS 0x010f4fec
int g_bottomCorner;

// GLOBAL: RCRACERS 0x010f4ff0
Polygon* g_polygon;

// p_result = p_a - p_b
inline void Subtract(Point& p_result, const LinePoint& p_a, const LinePoint& p_b)
{
    p_result.x = p_a.x - p_b.x;
    p_result.y = p_a.y - p_b.y;
}

// FUNCTION: RCRACERS 0x00450e40
bool IsClockwise(const LinePoint& p_a, const LinePoint& p_b, const LinePoint& p_c)
{
    Point u;
    Point v;
    Subtract(u, p_b, p_a);
    Subtract(v, p_c, p_a);
    return v.y * u.x > u.y * v.x;
}

// FUNCTION: RCRACERS 0x00450e80
void FillPolygon(Polygon* p_polygon, int p_color)
{
    int minX = 0x7fff;
    int maxY = -0x8000;
    int minY = 0x7fff;
    int maxX = -0x8000;

    g_polygon = p_polygon;

    if (g_polygon->m_count < 3 || g_polygon->m_count > 6) {
        return;
    }

    if (g_polygon->m_count == 3) {
        if (!IsClockwise(*g_polygon->m_points[0], *g_polygon->m_points[1], *g_polygon->m_points[2])) {
            LinePoint* first = g_polygon->m_points[0];
            g_polygon->m_points[0] = g_polygon->m_points[2];
            g_polygon->m_points[2] = first;
        }
    }

    for (int i = 0; i < (int) g_polygon->m_count; i++) {
        int x = g_polygon->m_points[i]->x;

        if (minX > x) {
            minX = x;
        }

        if (maxX < x) {
            maxX = x;
        }

        if (minY > g_polygon->m_points[i]->y) {
            minY = g_polygon->m_points[i]->y;
            g_topCorner = i;
        }

        if (maxY < g_polygon->m_points[i]->y) {
            maxY = g_polygon->m_points[i]->y;
            g_bottomCorner = i;
        }
    }

    if (minY < maxY && minX < maxX && minX <= g_screen.m_first.m_width - 1 && maxX >= 0 &&
        minY <= g_screen.m_first.m_height - 1 && maxY >= 0) {
        g_leftEdge.m_step = -1;
        g_rightEdge.m_step = 1;
        NextEdge(&g_leftEdge, g_topCorner);
        NextEdge(&g_rightEdge, g_topCorner);

        for (int y = minY; y <= g_screen.m_first.m_height - 1; y++) {
            int left = g_leftEdge.m_x;
            int right = g_rightEdge.m_x;

            if (left > right) {
                break;
            }

            if (y >= 0) {
                int x = left;
                int width = right - x + 1;

                if (right > 0 && x <= g_screen.m_first.m_width - 1 && width > 0) {
                    int zStep = (g_rightEdge.m_z - g_leftEdge.m_z) / width;
                    int z = g_leftEdge.m_z + (zStep >> 1);

                    if (right > g_screen.m_first.m_width - 1) {
                        width -= right - (g_screen.m_first.m_width - 1);
                    }

                    if (x < 0) {
                        int skip = -x;
                        z += zStep * skip;
                        width -= skip;
                        x = 0;
                    }

                    if (width != 0) {
                        unsigned char* pixel = g_screen.m_first.m_pixels + g_screen.m_first.m_lines[y] + x;
                        unsigned short* depth =
                            (unsigned short*) (g_screen.m_second.m_pixels + g_screen.m_second.m_lines[y]) + x;

                        switch (g_polygon->m_mode) {
                            case 3: {
                                for (int i = 0; i < width; i++) {
                                    if ((unsigned short) (z >> 16) <= *depth && ((y + (int) pixel) & 1)) {
                                        *pixel = p_color;
                                    }

                                    z += zStep;
                                    pixel++;
                                    depth++;
                                }
                                break;
                            }
                            case 1: {
                                for (int i = 0; i < width; i++) {
                                    unsigned short value = z >> 16;

                                    if (value <= *depth) {
                                        *pixel = p_color;
                                        *depth = value;
                                    }

                                    z += zStep;
                                    pixel++;
                                    depth++;
                                }
                                break;
                            }
                            case 0:
                                memset(pixel, p_color, width);
                                break;
                        }
                    }
                }
            }

            if (!StepEdge(&g_leftEdge) || !StepEdge(&g_rightEdge)) {
                return;
            }
        }
    }
}

// FUNCTION: RCRACERS 0x00451150
int NextEdge(Edge* p_edge, int p_index)
{
    while (p_index != g_bottomCorner) {
        int next = p_edge->m_step + p_index;

        if (next >= (int) g_polygon->m_count) {
            next = 0;
        } else if (next < 0) {
            next = g_polygon->m_count - 1;
        }

        p_edge->m_lines = g_polygon->m_points[next]->y - g_polygon->m_points[p_index]->y;

        if (p_edge->m_lines) {
            int lines = p_edge->m_lines << 16;
            p_edge->m_z = g_polygon->m_points[p_index]->z << 16;
            p_edge->m_zStep = FixedDiv((g_polygon->m_points[next]->z << 16) - p_edge->m_z, lines);
            p_edge->m_index = next;
            p_edge->m_x = g_polygon->m_points[p_index]->x;
            int dx = g_polygon->m_points[next]->x - g_polygon->m_points[p_index]->x;

            int step;

            if (dx < 0) {
                dx = -dx;
                p_edge->m_error = 1 - p_edge->m_lines;
                p_edge->m_direction = -1;
                step = -(dx / p_edge->m_lines);
            } else {
                p_edge->m_direction = 1;
                step = dx / p_edge->m_lines;
                p_edge->m_error = 0;
            }

            p_edge->m_xStep = step;
            p_edge->m_errorStep = dx % p_edge->m_lines;
            p_edge->m_errorMax = p_edge->m_lines;
            return 1;
        }

        p_index = next;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x00451260
int StepEdge(Edge* p_edge)
{
    if (--p_edge->m_lines == 0) {
        return NextEdge(p_edge, p_edge->m_index);
    }

    p_edge->m_z += p_edge->m_zStep;
    p_edge->m_x += p_edge->m_xStep;
    p_edge->m_error += p_edge->m_errorStep;

    if (p_edge->m_error > 0) {
        p_edge->m_x += p_edge->m_direction;
        p_edge->m_error -= p_edge->m_errorMax;
    }

    return 1;
}

// FUNCTION: RCRACERS 0x004512c0
void Surface::FillTriangle(LinePoint** p_points, int p_color)
{
    Polygon polygon;
    polygon.m_count = 3;
    polygon.m_points = p_points;
    polygon.m_mode = m_stipple ? 3 : 1;
    FillPolygon(&polygon, p_color);
}
