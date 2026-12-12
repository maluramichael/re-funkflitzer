// blitters for run length encoded images: a code byte holds the length, bit 7 says
// whether one colour follows or that many pixels; length 0 ends a line, colour 0 is transparent
#include "chaos/graph/bitmap.h"

// FUNCTION: RCRACERS 0x00451970
void Surface::DrawRuns(const Bitmap* p_bitmap, int p_x, int p_y)
{
    int width = p_bitmap->m_width;
    int height = p_bitmap->m_height;

    if (p_x >= g_screen.m_first.m_width || p_y >= g_screen.m_first.m_height || p_x + width <= 0 || p_y + height <= 0) {
        return;
    }

    const unsigned char* data = (const unsigned char*) p_bitmap->GetData();
    int y = p_y;

    if (y < 0) {
        int skip = -y;
        y += skip;
        height -= skip;

        do {
            unsigned char code = *data++;
            unsigned char count = code & 0x7f;

            if (count) {
                if (code & 0x80) {
                    data++;
                }
                else {
                    data += count;
                }
            }
            else if (!--skip) {
                break;
            }
        } while (1);
    }

    unsigned char code;
    unsigned char count;
    unsigned char color;

    unsigned char* row = m_first.m_pixels + m_first.m_lines[y] + p_x;

    if (p_x >= 0 && p_x + width <= g_screen.m_first.m_width && !m_stipple) {
        height += y;
        for (int line = y; line < height; line++) {
            if (line >= g_screen.m_first.m_height) {
                break;
            }

            unsigned char* pixel = row;
            while (1) {
                code = *data++;
                count = code & 0x7f;

                if (count) {
                    if (code & 0x80) {
                        color = *data++;

                        if (color) {
                            for (; count > 0; count--) {
                                *pixel++ = color;
                            }
                        }
                        else {
                            pixel += count;
                        }
                    }
                    else {
                        for (; count > 0; count--) {
                            color = *data++;

                            if (color) {
                                *pixel = color;
                            }

                            pixel++;
                        }
                    }
                    continue;
                }
                break;
            }

            row += g_screen.m_first.m_pitch;
        }
    }
    else if (m_stipple) {
        height += y;
        for (int line = y; line < height; line++) {
            if (line >= g_screen.m_first.m_height) {
                break;
            }

            unsigned char* pixel = row;
            int x = p_x;
            while (1) {
                code = *data++;
                count = code & 0x7f;

                if (count) {
                    if (code & 0x80) {
                        color = *data++;

                        if (color) {
                            for (; count > 0; count--) {
                                if (x >= 0 && x < g_screen.m_first.m_width && ((x + line) & 1)) {
                                    *pixel = color;
                                }

                                pixel++;
                                x++;
                            }
                        }
                        else {
                            pixel += count;
                            x += count;
                        }
                    }
                    else {
                        for (; count > 0; count--) {
                            color = *data++;

                            if (color && x >= 0 && x < g_screen.m_first.m_width && ((x + line) & 1)) {
                                *pixel = color;
                            }

                            pixel++;
                            x++;
                        }
                    }
                    continue;
                }
                break;
            }

            row += g_screen.m_first.m_pitch;
        }
    }
    else {
        height += y;
        for (int line = y; line < height; line++) {
            if (line >= g_screen.m_first.m_height) {
                break;
            }

            unsigned char* pixel = row;
            int x = p_x;
            while (1) {
                code = *data++;
                count = code & 0x7f;

                if (count) {
                    if (code & 0x80) {
                        color = *data++;

                        if (color) {
                            for (; count > 0; count--) {
                                if (x >= 0 && x < g_screen.m_first.m_width) {
                                    *pixel = color;
                                }

                                pixel++;
                                x++;
                            }
                        }
                        else {
                            pixel += count;
                            x += count;
                        }
                    }
                    else {
                        for (; count > 0; count--) {
                            color = *data++;

                            if (color && x >= 0 && x < g_screen.m_first.m_width) {
                                *pixel = color;
                            }

                            pixel++;
                            x++;
                        }
                    }
                    continue;
                }
                break;
            }

            row += g_screen.m_first.m_pitch;
        }
    }
}

// FUNCTION: RCRACERS 0x00451db0
void Surface::DrawRunsMasked(const Bitmap* p_bitmap, const Bitmap* p_mask, int p_x, int p_y)
{
    unsigned char color;
    unsigned char count;
    unsigned char code;
    int height = p_bitmap->m_height;
    int width = p_bitmap->m_width;

    if (p_x >= g_screen.m_first.m_width || p_y >= g_screen.m_first.m_height || p_x + width <= 0 || p_y + height <= 0) {
        return;
    }

    int y = p_y;
    const unsigned char* data = (const unsigned char*) p_bitmap->GetData();
    const unsigned short* mask = (const unsigned short*) p_mask->GetData();

    if (y < 0) {
        int skip = -y;
        height -= skip;
        y += skip;

        do {
            code = *data++;
            count = code & 0x7f;

            if (count) {
                if (code & 0x80) {
                    color = *data++;

                    if (color != 0) {
                        mask += count;
                    }
                }
                else {
                    for (; count > 0; count--) {
                        if (*data++) {
                            mask++;
                        }
                    }
                }
            }
            else if (!--skip) {
                break;
            }
        } while (1);
    }

    unsigned char* row = m_first.m_pixels + m_first.m_lines[y] + p_x;
    unsigned short* depthRow = (unsigned short*) (m_second.m_pixels + m_second.m_lines[y]) + p_x;

    if (p_x >= 0 && p_x + width <= g_screen.m_first.m_width) {
        int bottom = y + height;

        for (int line = y; line < bottom; line++) {
            if (line >= g_screen.m_first.m_height) {
                break;
            }

            unsigned char* pixel = row;
            unsigned short* depth = depthRow;

            while (1) {
                code = *data++;
                count = code & 0x7f;

                if (count) {
                    if (code & 0x80) {
                        color = *data++;

                        if (color != 0) {
                            for (; count > 0; count--) {
                                if (*depth >= *mask++) {
                                    *pixel = color;
                                }

                                pixel++;
                                depth++;
                            }
                        }
                        else {
                            pixel += count;
                            depth += count;
                        }
                    }
                    else {
                        for (; count > 0; count--) {
                            color = *data++;

                            if (color && *depth >= *mask++) {
                                *pixel = color;
                            }

                            pixel++;
                            depth++;
                        }
                    }
                    continue;
                }
                break;
            }

            row += g_screen.m_first.m_pitch;
            depthRow += g_screen.m_second.m_pitch >> 1;
        }
    }
    else {
        int bottom = y + height;

        for (int line = y; line < bottom; line++) {
            if (line >= g_screen.m_first.m_height) {
                break;
            }

            unsigned char* pixel = row;
            unsigned short* depth = depthRow;
            int column = p_x;

            while (1) {
                code = *data++;
                count = code & 0x7f;

                if (count) {
                    if (code & 0x80) {
                        color = *data++;

                        if (color != 0) {
                            for (; count > 0; count--) {
                                unsigned short value = *mask++;

                                if (*depth >= value && column >= 0 && column < g_screen.m_first.m_width) {
                                    *pixel = color;
                                }

                                pixel++;
                                depth++;
                                column++;
                            }
                        }
                        else {
                            pixel += count;
                            depth += count;
                            column += count;
                        }
                    }
                    else {
                        for (; count > 0; count--) {
                            color = *data++;

                            if (color && *depth >= *mask++ && column >= 0 && column < g_screen.m_first.m_width) {
                                *pixel = color;
                            }

                            pixel++;
                            depth++;
                            column++;
                        }
                    }
                    continue;
                }
                break;
            }

            row += g_screen.m_first.m_pitch;
            depthRow += g_screen.m_second.m_pitch >> 1;
        }
    }
}
