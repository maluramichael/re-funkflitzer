// blitters for run length encoded images: a code byte holds the length, bit 7 says
// whether one colour follows or that many pixels; length 0 ends a line, colour 0 is transparent
#include "chaos/graph/bitmap.h"

#include <string.h>

// one decoded line of a run length image
// GLOBAL: RCRACERS 0x010f0288
unsigned char g_scaleLine[0x4000];

// FUNCTION: RCRACERS 0x00451900
void Surface::DrawPlain(const Bitmap* p_bitmap, int p_x, int p_y)
{
    const unsigned char* data = (const unsigned char*) p_bitmap->GetData();
    unsigned char* row = m_first.m_pixels + m_first.m_lines[p_y] + p_x;

    for (int y = 0; y < p_bitmap->m_height; y++) {
        unsigned char* pixel = row;

        for (int x = 0; x < p_bitmap->m_width; x++) {
            unsigned char color = *data++;

            if (color) {
                *pixel = color;
            }

            pixel++;
        }

        row += g_screen.m_first.m_pitch;
    }
}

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

// FUNCTION: RCRACERS 0x00451cd0
void Surface::DrawMasked(const Bitmap* p_bitmap, const Bitmap* p_mask, int p_x, int p_y)
{
    const unsigned char* data = (const unsigned char*) p_bitmap->GetData();
    const unsigned short* mask = (const unsigned short*) p_mask->GetData();
    unsigned char* row = m_first.m_pixels + m_first.m_lines[p_y] + p_x;
    unsigned short* depthRow = (unsigned short*) (m_second.m_pixels + m_second.m_lines[p_y]) + p_x;

    for (int y = 0; y < p_bitmap->m_height; y++) {
        unsigned char* pixel = row;
        unsigned short* depth = depthRow;

        for (int x = 0; x < p_bitmap->m_width; x++) {
            unsigned char color = *data++;

            if (color) {
                if (*depth >= *mask) {
                    *pixel = color;
                }

                mask++;
            }

            pixel++;
            depth++;
        }

        row += g_screen.m_first.m_pitch;
        depthRow += g_screen.m_second.m_pitch >> 1;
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

// FUNCTION: RCRACERS 0x00452110
void Surface::DrawPlainPart(const Bitmap* p_bitmap, int p_x, int p_y, int p_width, int p_height)
{
    if (p_x >= g_screen.m_first.m_width || p_y >= g_screen.m_first.m_height || p_x + p_width <= 0 ||
        p_y + p_height <= 0) {
        return;
    }

    int stepX = (int) (p_bitmap->m_width * 65536.0f / p_width);
    int stepY = (int) (p_bitmap->m_height * 65536.0f / p_height);
    int right = p_x + p_width;
    int sourceY = 0;

    if (p_y < 0) {
        int skip = -p_y;
        p_height -= skip;
        p_y += skip;
        sourceY = skip * stepY;
    }

    unsigned char* row = m_first.m_pixels + m_first.m_lines[p_y] + p_x;
    int bottom = p_height + p_y;

    for (int y = p_y; y < bottom; y++) {
        if (y >= g_screen.m_first.m_height) {
            break;
        }

        if (y >= 0) {
            const unsigned char* data =
                (const unsigned char*) p_bitmap->GetData() + p_bitmap->m_width * (sourceY >> 16);
            unsigned char* pixel = row;
            int sourceX = 0;

            for (int x = p_x; x < right && x < g_screen.m_first.m_width; x++) {
                if (x >= 0) {
                    unsigned char color = data[sourceX >> 16];

                    if (color) {
                        *pixel = color;
                    }
                }

                pixel++;
                sourceX += stepX;
            }
        }

        sourceY += stepY;
        row += g_screen.m_first.m_pitch;
    }
}

// FUNCTION: RCRACERS 0x00452280
void Surface::DrawTinted(const Bitmap* p_bitmap, int p_x, int p_y, int p_depth, int p_width, int p_height)
{
    if (p_x >= g_screen.m_first.m_width || p_y >= g_screen.m_first.m_height || p_x + p_width <= 0 ||
        p_y + p_height <= 0) {
        return;
    }

    int stepX = (int) (p_bitmap->m_width * 65536.0f / p_width);
    int stepY = (int) (p_bitmap->m_height * 65536.0f / p_height);
    int right = p_x + p_width;
    int sourceY = 0;

    if (p_y < 0) {
        int skip = -p_y;
        p_height -= skip;
        p_y += skip;
        sourceY = skip * stepY;
    }

    unsigned char* row = m_first.m_pixels + m_first.m_lines[p_y] + p_x;
    unsigned short* depthRow = (unsigned short*) (m_second.m_pixels + m_second.m_lines[p_y]) + p_x;
    int bottom = p_height + p_y;

    for (int y = p_y; y < bottom; y++) {
        if (y >= g_screen.m_first.m_height) {
            break;
        }

        if (y >= 0) {
            const unsigned char* data =
                (const unsigned char*) p_bitmap->GetData() + p_bitmap->m_width * (sourceY >> 16);
            unsigned short* depth = depthRow;
            unsigned char* pixel = row;
            int sourceX = 0;

            for (int x = p_x; x < right && x < g_screen.m_first.m_width; x++) {
                if (x >= 0 && p_depth <= *depth) {
                    unsigned char color = data[sourceX >> 16];

                    if (color) {
                        *pixel = m_colorMap[color];
                    }
                }

                pixel++;
                sourceX += stepX;
                depth++;
            }
        }

        sourceY += stepY;
        depthRow += g_screen.m_second.m_pitch >> 1;
        row += g_screen.m_first.m_pitch;
    }
}

// FUNCTION: RCRACERS 0x00452470
void Surface::DrawRunsPart(const Bitmap* p_bitmap, int p_x, int p_y, int p_width, int p_height)
{
    // declared here and in this order, else VC6 gives them other stack slots
    int right;
    int y;
    int length;
    unsigned char count;
    unsigned char code;
    unsigned char color;

    if (p_x >= g_screen.m_first.m_width || p_y >= g_screen.m_first.m_height || p_x + p_width <= 0 ||
        p_y + p_height <= 0) {
        return;
    }

    const unsigned char* data = (const unsigned char*) p_bitmap->GetData();
    int stepX = (int) (p_bitmap->m_width * 65536.0f / p_width);
    int stepY = (int) (p_bitmap->m_height * 65536.0f / p_height);
    int sourceY = 0;
    right = p_x + p_width;

    if ((unsigned int) g_screen.m_first.m_width > 0x3ff8) {
        return;
    }

    int line = -1;

    if (p_y < 0) {
        int skip = -p_y;
        p_height -= skip;
        p_y += skip;

        do {
            if (line < (sourceY >> 16)) {
                int lines = (sourceY >> 16) - line;
                line += lines;

                do {
                    while (1) {
                        code = *data++;
                        count = code & 0x7f;

                        if (!count) {
                            break;
                        }

                        if (code & 0x80) {
                            data++;
                        }
                        else {
                            data += count;
                        }
                    }
                } while (--lines);
            }

            sourceY += stepY;
        } while (--skip);
    }

    y = p_y;
    unsigned char* row = m_first.m_pixels + m_first.m_lines[p_y] + p_x;
    int bottom = p_y + p_height;

    for (; y < bottom; sourceY += stepY, row += g_screen.m_first.m_pitch, y++) {
        if (y >= g_screen.m_first.m_height) {
            break;
        }

        int wanted = (sourceY >> 16) - 1;

        if (line < wanted) {
            int lines = wanted - line;
            line += lines;

            do {
                while (1) {
                    code = *data++;
                    count = code & 0x7f;

                    if (!count) {
                        break;
                    }

                    if (code & 0x80) {
                        data++;
                    }
                    else {
                        data += count;
                    }
                }
            } while (--lines);
        }

        if (line < (sourceY >> 16)) {
            unsigned char* out = g_scaleLine;

            while (1) {
                code = *data++;
                count = code & 0x7f;

                if (!count) {
                    break;
                }

                if (code & 0x80) {
                    color = *data++;

                    for (; count > 0; count--) {
                        *out++ = color;
                    }
                }
                else {
                    for (; count > 0; count--) {
                        *out++ = *data++;
                    }
                }
            }

            length = out - g_scaleLine;
            line++;
        }

        if (m_stipple) {
            unsigned char* pixel = row;
            int sourceX = 0;

            for (int x = p_x; x < right; sourceX += stepX, pixel++, x++) {
                if ((sourceX >> 16) >= length) {
                    break;
                }

                color = g_scaleLine[sourceX >> 16];

                if (color && x >= 0 && x < g_screen.m_first.m_width && ((y + x) & 1)) {
                    *pixel = color;
                }
            }
        }
        else {
            unsigned char* pixel = row;
            int sourceX = 0;

            for (int x = p_x; x < right; sourceX += stepX, pixel++, x++) {
                if ((sourceX >> 16) >= length) {
                    break;
                }

                color = g_scaleLine[sourceX >> 16];

                if (color && x >= 0 && x < g_screen.m_first.m_width) {
                    *pixel = color;
                }
            }
        }
    }
}

// FUNCTION: RCRACERS 0x00452780
void Surface::DrawRunsTinted(const Bitmap* p_bitmap, int p_x, int p_y, int p_depth, int p_width, int p_height)
{
    // declared here and in this order, else VC6 gives them other stack slots
    int right;
    int y;
    int length;
    unsigned char count;
    unsigned char code;

    if (p_x >= g_screen.m_first.m_width || p_y >= g_screen.m_first.m_height || p_x + p_width <= 0 ||
        p_y + p_height <= 0) {
        return;
    }

    const unsigned char* data = (const unsigned char*) p_bitmap->GetData();
    int stepX = (int) (p_bitmap->m_width * 65536.0f / p_width);
    int stepY = (int) (p_bitmap->m_height * 65536.0f / p_height);
    right = p_x + p_width;
    int sourceY = 0;

    if ((unsigned int) g_screen.m_first.m_width > 0x3ff8) {
        return;
    }

    int line = -1;

    if (p_y < 0) {
        int skip = -p_y;
        p_height -= skip;
        p_y += skip;

        do {
            if (line < (sourceY >> 16)) {
                int lines = (sourceY >> 16) - line;
                line += lines;

                do {
                    while (1) {
                        code = *data++;
                        count = code & 0x7f;

                        if (!count) {
                            break;
                        }

                        if (code & 0x80) {
                            data++;
                        }
                        else {
                            data += count;
                        }
                    }
                } while (--lines);
            }

            sourceY += stepY;
        } while (--skip);
    }

    unsigned char* row = m_first.m_pixels + m_first.m_lines[p_y] + p_x;
    unsigned short* depthRow = (unsigned short*) (m_second.m_pixels + m_second.m_lines[p_y]) + p_x;
    y = p_y;
    int bottom = p_height + p_y;

    for (; y < bottom; y++) {
        if (y >= g_screen.m_first.m_height) {
            break;
        }

        int wanted = (sourceY >> 16) - 1;

        if (line < wanted) {
            int lines = wanted - line;
            line += lines;

            do {
                while (1) {
                    code = *data++;
                    count = code & 0x7f;

                    if (!count) {
                        break;
                    }

                    if (code & 0x80) {
                        data++;
                    }
                    else {
                        data += count;
                    }
                }
            } while (--lines);
        }

        if (line < (sourceY >> 16)) {
            unsigned char* out = g_scaleLine;

            while (1) {
                code = *data++;
                count = code & 0x7f;

                if (!count) {
                    break;
                }

                if (code & 0x80) {
                    unsigned char color = *data++;

                    for (; count > 0; count--) {
                        *out++ = color;
                    }
                }
                else {
                    for (; count > 0; count--) {
                        *out++ = *data++;
                    }
                }
            }

            length = out - g_scaleLine;
            line++;
        }

        unsigned char* pixel = row;

        if (m_stipple) {
            int sourceX = 0;
            unsigned short* depth = depthRow;

            for (int x = p_x; x < right; x++) {
                if ((sourceX >> 16) >= length) {
                    break;
                }

                const unsigned char color = g_scaleLine[sourceX >> 16];

                if (color && x >= 0 && x < g_screen.m_first.m_width && p_depth <= *depth && ((y + x) & 1)) {
                    *pixel = color;
                }

                pixel++;
                sourceX += stepX;
                depth++;
            }
        }
        else {
            int sourceX = 0;
            unsigned short* depth = depthRow;

            for (int x = p_x; x < right; x++) {
                if ((sourceX >> 16) >= length) {
                    break;
                }

                const unsigned char color = g_scaleLine[sourceX >> 16];

                if (color && x >= 0 && x < g_screen.m_first.m_width && p_depth <= *depth) {
                    *pixel = color;
                }

                pixel++;
                sourceX += stepX;
                depth++;
            }
        }

        sourceY += stepY;
        row += g_screen.m_first.m_pitch;
        depthRow += g_screen.m_second.m_pitch >> 1;
    }
}
