// textured, depth tested polygons
#include "chaos/common.h"
#include "chaos/graph/bitmap.h"
#include "chaos/graph/polygon.h"
#include "chaos/graph/texture.h"

// GLOBAL: RCRACERS 0x010f4ee0
int g_texTopCorner;

// GLOBAL: RCRACERS 0x010f4ee8
const Bitmap* g_texture;

// GLOBAL: RCRACERS 0x010f4eec
const unsigned char* g_texturePixels;

// GLOBAL: RCRACERS 0x010f4ef0
unsigned int g_textureMask;

// GLOBAL: RCRACERS 0x010f4ef4
int g_textureShiftU;

// GLOBAL: RCRACERS 0x010f4ef8
int g_textureShiftV;

// GLOBAL: RCRACERS 0x010f4efc
unsigned int g_texCount;

// GLOBAL: RCRACERS 0x010f4f00
TexPoint** g_texUv;

// GLOBAL: RCRACERS 0x010f4f04
LinePoint** g_texPoints;

// GLOBAL: RCRACERS 0x010f4f08
TexEdge g_texLeft;

// GLOBAL: RCRACERS 0x010f4f48
TexEdge g_texRight;

// GLOBAL: RCRACERS 0x010f4f84
int g_texBottomCorner;

// FUNCTION: RCRACERS 0x004504c0
void Surface::DrawTexturedTriangle(LinePoint** p_points, TexPoint** p_uv)
{
    if (g_texture) {
        if (!IsClockwise(*p_points[0], *p_points[1], *p_points[2])) {
            LinePoint* first = p_points[0];
            p_points[0] = p_points[2];
            p_points[2] = first;
            TexPoint* firstUv = p_uv[0];
            p_uv[0] = p_uv[2];
            p_uv[2] = firstUv;
        }

        g_texCount = 3;
        g_texUv = p_uv;
        g_texPoints = p_points;
        DrawTexturedPolygon();
    }
}

// FUNCTION: RCRACERS 0x00450520
void DrawTexturedPolygon()
{
    int minY = 0x7fff;
    int y;
    int minX = 0x7fff;
    int maxY = -0x8000;
    int maxX = -0x8000;
    int width;

    if (g_texCount < 3 || g_texCount > 6) {
        return;
    }

    for (int i = 0; i < (int) g_texCount; i++) {
        int x = g_texPoints[i]->x;

        if (minX > x) {
            minX = x;
        }

        if (maxX < x) {
            maxX = x;
        }

        if (minY > g_texPoints[i]->y) {
            minY = g_texPoints[i]->y;
            g_texTopCorner = i;
        }

        if (maxY < g_texPoints[i]->y) {
            maxY = g_texPoints[i]->y;
            g_texBottomCorner = i;
        }
    }

    if (minY < maxY && minX < maxX && minX <= g_screen.m_first.m_width - 1 && maxX >= 0 &&
        minY <= g_screen.m_first.m_height - 1 && maxY >= 0) {
        g_texLeft.m_step = -1;
        g_texRight.m_step = 1;
        NextTexEdge(&g_texLeft, g_texTopCorner);
        NextTexEdge(&g_texRight, g_texTopCorner);

        if (!g_screen.m_transparent && !g_screen.m_stipple && !g_screen.m_keepDepth && g_textureShiftU == 7 &&
            minX >= 0 && maxX <= g_screen.m_first.m_width - 1 && minY >= 0 &&
            maxY <= g_screen.m_first.m_height - 1) {
            // 128 pixels wide and nothing to clip
            for (y = minY;; y++) {
                width = g_texRight.m_x - g_texLeft.m_x + 1;

                if (width > 0) {
                    int uStep = (g_texRight.m_u - g_texLeft.m_u) / width;
                    int vStep = (g_texRight.m_v - g_texLeft.m_v) / width;
                    int zStep = (g_texRight.m_z - g_texLeft.m_z) / width;
                    int u = g_texLeft.m_u + (uStep >> 1);
                    int v = g_texLeft.m_v + (vStep >> 1);
                    int z = g_texLeft.m_z + (zStep >> 1);
                    unsigned char* pixel = g_screen.m_first.m_pixels + g_screen.m_first.m_lines[y] + g_texLeft.m_x;
                    unsigned short* depth =
                        (unsigned short*) (g_screen.m_second.m_pixels + g_screen.m_second.m_lines[y]) + g_texLeft.m_x;
                    const unsigned char* texture = g_texturePixels;

                    for (int i = 0; i < width; i++) {
                        unsigned int value = (unsigned short) (z >> 16);

                        if (value <= *depth) {
                            *pixel = texture[((u >> 16) & 0x7f) + ((v >> 9) & ~0x7f)];
                            *depth = value;
                        }

                        u += uStep;
                        v += vStep;
                        z += zStep;
                        pixel++;
                        depth++;
                    }
                } else if (width < 0) {
                    break;
                }

                if (!StepTexEdge(&g_texLeft) || !StepTexEdge(&g_texRight)) {
                    return;
                }
            }

            return;
        } else {
            for (y = minY; y <= g_screen.m_first.m_height - 1; y++) {
                int x = g_texLeft.m_x;
                width = g_texRight.m_x - x + 1;
                int right = g_texRight.m_x;

                if (x > right) {
                    break;
                }

                if (y >= 0) {
                    if (right > 0 && x <= g_screen.m_first.m_width - 1 && width > 0) {
                        int uStep = (g_texRight.m_u - g_texLeft.m_u) / width;
                        int vStep = (g_texRight.m_v - g_texLeft.m_v) / width;
                        int zStep = (g_texRight.m_z - g_texLeft.m_z) / width;
                        int u = g_texLeft.m_u + (uStep >> 1);
                        int v = g_texLeft.m_v + (vStep >> 1);
                        int z = g_texLeft.m_z + (zStep >> 1);

                        if (right > g_screen.m_first.m_width - 1) {
                            width -= right - (g_screen.m_first.m_width - 1);
                        }

                        if (x < 0) {
                            int skip = -x;
                            z += zStep * skip;
                            width -= skip;
                            v += vStep * skip;
                            u += uStep * skip;
                            x = 0;
                        }

                        if (width) {
                            unsigned char* pixel = g_screen.m_first.m_pixels + g_screen.m_first.m_lines[y] + x;
                            unsigned short* depth =
                                (unsigned short*) (g_screen.m_second.m_pixels + g_screen.m_second.m_lines[y]) + x;
                            int shift = 16 - g_textureShiftU;
                            const unsigned char* texture = g_texturePixels;
                            unsigned int mask = g_textureMask;

                            if (g_screen.m_keepDepth) {
                                for (int i = 0; i < width; i++) {
                                    unsigned char color =
                                        texture[((u >> 16) & mask) + ((v >> shift) & ~mask)];

                                    if ((!g_screen.m_transparent || color) &&
                                        (!g_screen.m_stipple || ((y + (int) pixel) & 1))) {
                                        *pixel = color;
                                    }

                                    u += uStep;
                                    v += vStep;
                                    pixel++;
                                }
                            } else if (!g_screen.m_transparent && !g_screen.m_stipple) {
                                for (int i = 0; i < width; i++) {
                                    unsigned int value = (unsigned short) (z >> 16);

                                    if (value <= *depth) {
                                        *pixel = texture[((u >> 16) & mask) + ((v >> shift) & ~mask)];
                                        *depth = value;
                                    }

                                    u += uStep;
                                    v += vStep;
                                    z += zStep;
                                    pixel++;
                                    depth++;
                                }
                            } else {
                                for (int i = 0; i < width; i++) {
                                    unsigned int value = (unsigned short) (z >> 16);

                                    if (value <= *depth) {
                                        unsigned char color =
                                            texture[((u >> 16) & mask) + ((v >> shift) & ~mask)];

                                        if ((!g_screen.m_transparent || color) &&
                                            (!g_screen.m_stipple || ((y + (int) pixel) & 1))) {
                                            *pixel = color;
                                            *depth = value;
                                        }
                                    }

                                    u += uStep;
                                    v += vStep;
                                    z += zStep;
                                    pixel++;
                                    depth++;
                                }
                            }
                        }
                    }
                }

                if (!StepTexEdge(&g_texLeft) || !StepTexEdge(&g_texRight)) {
                    return;
                }
            }
        }
    }
}

// FUNCTION: RCRACERS 0x00450b50
int NextTexEdge(TexEdge* p_edge, int p_index)
{
    while (p_index != g_texBottomCorner) {
        int next = p_edge->m_step + p_index;

        if (next >= (int) g_texCount) {
            next = 0;
        } else if (next < 0) {
            next = g_texCount - 1;
        }

        p_edge->m_lines = g_texPoints[next]->y - g_texPoints[p_index]->y;

        if (p_edge->m_lines) {
            int lines = p_edge->m_lines << 16;
            p_edge->m_u = (g_texUv[p_index]->u >> (8 - g_textureShiftU)) << 16;
            p_edge->m_v = (g_texUv[p_index]->v >> (8 - g_textureShiftV)) << 16;
            p_edge->m_z = g_texPoints[p_index]->z << 16;
            p_edge->m_uStep = FixedDiv(((g_texUv[next]->u >> (8 - g_textureShiftU)) << 16) - p_edge->m_u, lines);
            p_edge->m_vStep = FixedDiv(((g_texUv[next]->v >> (8 - g_textureShiftV)) << 16) - p_edge->m_v, lines);
            p_edge->m_zStep = FixedDiv((g_texPoints[next]->z << 16) - p_edge->m_z, lines);
            p_edge->m_index = next;
            p_edge->m_x = g_texPoints[p_index]->x;
            int dx = g_texPoints[next]->x - g_texPoints[p_index]->x;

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

// FUNCTION: RCRACERS 0x00450cf0
int StepTexEdge(TexEdge* p_edge)
{
    if (--p_edge->m_lines == 0) {
        return NextTexEdge(p_edge, p_edge->m_index);
    }

    p_edge->m_u += p_edge->m_uStep;
    p_edge->m_v += p_edge->m_vStep;
    p_edge->m_z += p_edge->m_zStep;
    p_edge->m_x += p_edge->m_xStep;
    p_edge->m_error += p_edge->m_errorStep;

    if (p_edge->m_error > 0) {
        p_edge->m_x += p_edge->m_direction;
        p_edge->m_error -= p_edge->m_errorMax;
    }

    return 1;
}

// FUNCTION: RCRACERS 0x00450d60
bool Surface::HasTexture()
{
    return g_texture != 0;
}

// FUNCTION: RCRACERS 0x00450d70
void Surface::SetTexture(const Bitmap* p_bitmap)
{
    if (p_bitmap) {
        g_texture = p_bitmap;
        g_texturePixels = (const unsigned char*) p_bitmap->GetData();

        if (p_bitmap->m_packed) {
            Unpack(p_bitmap->m_packed, (const PackedData*) g_texturePixels, &g_unpackBuffer);
            g_texturePixels = g_unpackBuffer.m_data;
        }

        int shiftU;

        for (shiftU = 8; shiftU > 0; shiftU--) {
            if (p_bitmap->m_width == 1 << shiftU) {
                break;
            }
        }

        int shiftV;

        for (shiftV = 8; shiftV > 0; shiftV--) {
            if (p_bitmap->m_height == 1 << shiftV) {
                break;
            }
        }

        // the check that used this message is compiled out
        Format("Invalid texture size (%d,%d)", p_bitmap->m_width, p_bitmap->m_height);
        g_textureShiftU = shiftU;
        g_textureShiftV = shiftV;
        g_textureMask = (1 << shiftU) - 1;
    } else {
        g_texture = 0;
        g_texturePixels = 0;
    }
}
