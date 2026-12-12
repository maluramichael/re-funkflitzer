// depth tested lines; m_second is the 16 bit depth table
#include "chaos/graph/surface.h"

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

    if (!ClipLine(from, to)) {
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
