// flat shaded polygons; m_second is the 16 bit depth table
#include <string.h>

#include "chaos/graph/polygon.h"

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
