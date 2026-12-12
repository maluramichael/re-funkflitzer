// lines; m_second is the 16 bit depth table
#include "chaos/graph/surface.h"

#include <stdlib.h>
#include <string.h>

// FUNCTION: RCRACERS 0x0044f190
void Surface::DrawLine(const Point& p_from, const Point& p_to, unsigned char p_color)
{
    Point from;
    Point to;

    if (p_from.x <= p_to.x) {
        from.x = p_from.x;
        from.y = p_from.y;
        to.x = p_to.x;
        to.y = p_to.y;
    }
    else {
        from.x = p_to.x;
        from.y = p_to.y;
        to.x = p_from.x;
        to.y = p_from.y;
    }

    if (!ClipLine(&from, &to)) {
        return;
    }

    int dx = (to.x - from.x) << 1;
    int dy = abs(to.y - from.y) << 1;
    int pitch = g_screen.m_first.m_pitch;

    if (from.y >= to.y) {
        pitch = -pitch;
    }

    unsigned char* pixel = g_screen.m_first.m_pixels + g_screen.m_first.m_lines[from.y] + from.x;

    if (dx <= dy) {
        int length = dy >> 1;
        int error = -length;

        while (length-- >= 0) {
            *pixel = p_color;
            pixel += pitch;
            error += dx;

            if (error >= 0) {
                pixel++;
                error -= dy;
            }
        }
    }
    else {
        int length = dx >> 1;
        int error = -length;

        while (length-- >= 0) {
            *pixel = p_color;
            pixel++;
            error += dy;

            if (error >= 0) {
                pixel += pitch;
                error -= dx;
            }
        }
    }
}

// FUNCTION: RCRACERS 0x0044f290
void Surface::DrawLine(int p_x, int p_y, int p_toX, int p_toY, unsigned char p_color)
{
    Point from;
    Point to;

    from.x = p_x;
    from.y = p_y;
    to.x = p_toX;
    to.y = p_toY;
    DrawLine(from, to, p_color);
}

// FUNCTION: RCRACERS 0x0044f2d0
void Surface::DrawFrame(const Rect* p_rect, int p_color)
{
    Rect rect;
    rect.CopyFrom(*p_rect);

    if (ClipRect(&rect)) {
        int width = rect.right - rect.x + 1;
        DrawHorizontalLine(rect.x, rect.y, width, p_color);
        DrawHorizontalLine(rect.x, rect.bottom, width, p_color);
        int height = rect.bottom - rect.y + 1;
        DrawVerticalLine(rect.x, rect.y, height, p_color);
        DrawVerticalLine(rect.right, rect.y, height, p_color);
    }
}

// FUNCTION: RCRACERS 0x0044f360
void DrawHorizontalLine(int p_x, int p_y, int p_length, int p_color)
{
    memset(g_screen.m_first.m_pixels + g_screen.m_first.m_lines[p_y] + p_x, p_color, p_length);
}

// FUNCTION: RCRACERS 0x0044f3a0
void DrawVerticalLine(int p_x, int p_y, int p_length, unsigned char p_color)
{
    unsigned char* pixel = g_screen.m_first.m_pixels + g_screen.m_first.m_lines[p_y] + p_x;

    while (p_length-- > 0) {
        *pixel = p_color;
        pixel += g_screen.m_first.m_pitch;
    }
}

// FUNCTION: RCRACERS 0x0044f3e0
void Surface::DrawLine(const LinePoint& p_from, const LinePoint& p_to, unsigned char p_color)
{
    LinePoint from;
    LinePoint to;

    if (p_from.x <= p_to.x) {
        from.x = p_from.x;
        from.y = p_from.y;
        from.z = p_from.z;
        to.x = p_to.x;
        to.y = p_to.y;
        to.z = p_to.z;
    }
    else {
        from.x = p_to.x;
        from.y = p_to.y;
        from.z = p_to.z;
        to.x = p_from.x;
        to.y = p_from.y;
        to.z = p_from.z;
    }

    if (!ClipLine(&from, &to)) {
        return;
    }

    int dx = (to.x - from.x) << 1;
    int dy = (to.y - from.y) << 1;
    int pitch = g_screen.m_first.m_pitch;
    int depthPitch = g_screen.m_second.m_pitch >> 1;

    if (dy < 0) {
        dy = -dy;
        pitch = -pitch;
        depthPitch = -depthPitch;
    }

    unsigned char* pixel = g_screen.m_first.m_pixels + g_screen.m_first.m_lines[from.y] + from.x;
    unsigned short* depth =
        (unsigned short*) (g_screen.m_second.m_pixels + g_screen.m_second.m_lines[from.y]) + from.x;

    if (m_keepDepth) {
        if (dx == dy) {
            return;
        }

        if (dx < dy) {
            int length = dy >> 1;
            int z = from.z << 16;
            int zStep = ((to.z - from.z) << 16) / length;
            int error = -length;

            while (length-- >= 0) {
                if ((unsigned short) (z >> 16) <= *depth) {
                    *pixel = p_color;
                }

                z += zStep;
                pixel += pitch;
                depth += depthPitch;
                error += dx;

                if (error >= 0) {
                    pixel++;
                    depth++;
                    error -= dy;
                }
            }
        }
        else {
            int length = dx >> 1;
            int z = from.z << 16;
            int zStep = ((to.z - from.z) << 16) / length;
            int error = -length;

            while (length-- >= 0) {
                if ((unsigned short) (z >> 16) <= *depth) {
                    *pixel = p_color;
                }

                z += zStep;
                pixel++;
                depth++;
                error += dy;

                if (error >= 0) {
                    pixel += pitch;
                    error -= dx;
                    depth += depthPitch;
                }
            }
        }
    }
    else {
        if (dx == dy) {
            return;
        }

        if (dx < dy) {
            int length = dy >> 1;
            int z = from.z << 16;
            int zStep = ((to.z - from.z) << 16) / length;
            int error = -length;

            while (length-- >= 0) {
                unsigned short value = z >> 16;

                if (value <= *depth) {
                    *pixel = p_color;
                    *depth = value;
                }

                z += zStep;
                pixel += pitch;
                depth += depthPitch;
                error += dx;

                if (error >= 0) {
                    pixel++;
                    depth++;
                    error -= dy;
                }
            }
        }
        else {
            int length = dx >> 1;
            int z = from.z << 16;
            int zStep = ((to.z - from.z) << 16) / length;
            int error = -length;

            while (length-- >= 0) {
                unsigned short value = z >> 16;

                if (value <= *depth) {
                    *pixel = p_color;
                    *depth = value;
                }

                z += zStep;
                pixel++;
                depth++;
                error += dy;

                if (error >= 0) {
                    pixel += pitch;
                    error -= dx;
                    depth += depthPitch;
                }
            }
        }
    }
}
