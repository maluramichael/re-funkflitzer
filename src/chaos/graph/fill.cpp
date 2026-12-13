// XOR rectangles and span lists. All of this is hand written assembly in the original.
#include <stdlib.h>
#include <string.h>

#include "chaos/graph/fill.h"

#define SIXTEEN(n)                                                                                                     \
    (n), (n) + 1, (n) + 2, (n) + 3, (n) + 4, (n) + 5, (n) + 6, (n) + 7, (n) + 8, (n) + 9, (n) + 10, (n) + 11,          \
        (n) + 12, (n) + 13, (n) + 14, (n) + 15

// colour translation of the Translated routines, the identity at start
// GLOBAL: RCRACERS 0x0046d364
unsigned char g_colorTranslation[256] = {
    SIXTEEN(0),   SIXTEEN(16),  SIXTEEN(32),  SIXTEEN(48),  SIXTEEN(64),  SIXTEEN(80),  SIXTEEN(96),  SIXTEEN(112),
    SIXTEEN(128), SIXTEEN(144), SIXTEEN(160), SIXTEEN(176), SIXTEEN(192), SIXTEEN(208), SIXTEEN(224), SIXTEEN(240),
};

// increment and length of a line of BuildLineSpans: [0] with carry of the fraction, [1] without
// GLOBAL: RCRACERS 0x0046d7a8
int g_lineStep[2];

// GLOBAL: RCRACERS 0x0046d7b0
int g_lineLength[2];

// FUNCTION: RCRACERS 0x004476ff
void __cdecl XorRect(unsigned char* p_pixels, int p_skip, int p_width, int p_height, unsigned char p_color)
{
    do {
        int count = p_width;

        do {
            *p_pixels++ ^= p_color;
        } while (--count);

        p_pixels += p_skip;
    } while (--p_height);
}

// FUNCTION: RCRACERS 0x0044772d
void __cdecl XorRectTranslated(unsigned char* p_pixels, int p_skip, int p_width, int p_height, unsigned char p_color)
{
    unsigned char color = g_colorTranslation[p_color];

    do {
        int count = p_width;

        do {
            *p_pixels++ ^= color;
        } while (--count);

        p_pixels += p_skip;
    } while (--p_height);
}

// FUNCTION: RCRACERS 0x00447761
void __cdecl XorRectEmpty(unsigned char* p_pixels, int p_skip, int p_width, int p_height, unsigned char p_color)
{
    do {
        int count = p_width;

        do {
            if (!*p_pixels) {
                *p_pixels ^= p_color;
            }

            p_pixels++;
        } while (--count);

        p_pixels += p_skip;
    } while (--p_height);
}

// FUNCTION: RCRACERS 0x00447794
void __cdecl XorRectEmptyTranslated(unsigned char* p_pixels, int p_skip, int p_width, int p_height,
                                    unsigned char p_color)
{
    unsigned char color = g_colorTranslation[p_color];

    do {
        int count = p_width;

        do {
            if (!*p_pixels) {
                *p_pixels ^= color;
            }

            p_pixels++;
        } while (--count);

        p_pixels += p_skip;
    } while (--p_height);
}

// FUNCTION: RCRACERS 0x004477cd
void __cdecl XorStipple(unsigned char* p_pixels, int p_skip, int p_width, int p_height, unsigned char p_color,
                        unsigned char p_phase)
{
    unsigned char rowPhase = (p_phase & 1) ^ 1;

    do {
        rowPhase ^= 1;
        unsigned char phase = rowPhase;
        int count = p_width;

        do {
            phase ^= 1;

            if (!phase) {
                *p_pixels ^= p_color;
            }

            p_pixels++;
        } while (--count);

        p_pixels += p_skip;
    } while (--p_height);
}

// FUNCTION: RCRACERS 0x0044780d
void __cdecl XorStippleTranslated(unsigned char* p_pixels, int p_skip, int p_width, int p_height,
                                  unsigned char p_color, unsigned char p_phase)
{
    unsigned char rowPhase = (p_phase & 1) ^ 1;
    unsigned char color = g_colorTranslation[p_color];

    do {
        rowPhase ^= 1;
        unsigned char phase = rowPhase;
        int count = p_width;

        do {
            phase ^= 1;

            if (!phase) {
                *p_pixels ^= color;
            }

            p_pixels++;
        } while (--count);

        p_pixels += p_skip;
    } while (--p_height);
}

// FUNCTION: RCRACERS 0x00447853
void __cdecl XorStippleEmpty(unsigned char* p_pixels, int p_skip, int p_width, int p_height, unsigned char p_color,
                             unsigned char p_phase)
{
    unsigned char rowPhase = (p_phase & 1) ^ 1;

    do {
        rowPhase ^= 1;
        unsigned char phase = rowPhase;
        int count = p_width;

        do {
            phase ^= 1;

            if (!phase && !*p_pixels) {
                *p_pixels ^= p_color;
            }

            p_pixels++;
        } while (--count);

        p_pixels += p_skip;
    } while (--p_height);
}

// FUNCTION: RCRACERS 0x00447898
void __cdecl XorStippleEmptyTranslated(unsigned char* p_pixels, int p_skip, int p_width, int p_height,
                                       unsigned char p_color, unsigned char p_phase)
{
    unsigned char rowPhase = (p_phase & 1) ^ 1;
    unsigned char color = g_colorTranslation[p_color];

    do {
        rowPhase ^= 1;
        unsigned char phase = rowPhase;
        int count = p_width;

        do {
            phase ^= 1;

            if (!phase && !*p_pixels) {
                *p_pixels ^= color;
            }

            p_pixels++;
        } while (--count);

        p_pixels += p_skip;
    } while (--p_height);
}

// FUNCTION: RCRACERS 0x004478e4
void __cdecl FillSpans8(unsigned char* p_pixels, int p_pitch, const Span* p_span, int p_y, int p_color)
{
    unsigned char* row = p_pixels + p_pitch * p_y;

    do {
        if (p_span->m_flags & 0x20) {
            row += p_pitch;
        }

        if (!(p_span->m_flags & 4)) {
            memset(row + p_span->m_x, p_color, p_span->m_length + 1);
        }

        p_span = p_span->m_next;
    } while (p_span);
}

// p_pitch is in bytes
// FUNCTION: RCRACERS 0x0044794b
void __cdecl FillSpans16(unsigned short* p_pixels, int p_pitch, const Span* p_span, int p_y, int p_color)
{
    unsigned int pitch = (unsigned int) p_pitch >> 1;
    unsigned short* row = p_pixels + pitch * p_y;

    do {
        if (p_span->m_flags & 0x20) {
            row += pitch;
        }

        if (!(p_span->m_flags & 4)) {
            unsigned short* pixel = row + p_span->m_x;
            int count = p_span->m_length + 1;

            do {
                *pixel++ = (unsigned short) p_color;
            } while (--count);
        }

        p_span = p_span->m_next;
    } while (p_span);
}

// Bresenham with a 32 bit fraction: each line takes a run of pixels of the line from one point to the other
// FUNCTION: RCRACERS 0x004479a8
void __cdecl BuildLineSpans(Span* p_spans, const Point* p_from, const Point* p_to)
{
    int fromX = p_from->x;
    int fromY = p_from->y;
    int toX = p_to->x;
    int toY = p_to->y;

    if (fromY > toY) {
        int swapX = fromX;
        fromX = toX;
        toX = swapX;
        int swapY = fromY;
        fromY = toY;
        toY = swapY;
    }

    int rows = toY - fromY + 1;
    int direction = 1;
    int width = toX - fromX;

    if (width < 0) {
        direction = -1;
    }

    width += direction;
    int step = width / rows;
    int rest = width % rows;

    if (step) {
        g_lineStep[0] = step;
        g_lineStep[1] = step;
        int length = direction < 0 ? -step : step;
        g_lineLength[0] = length - 1;
        g_lineLength[1] = length - 1;

        if (rest) {
            g_lineStep[0] += direction;
            g_lineLength[0]++;
        }
    }
    else {
        g_lineLength[1] = 0;
        g_lineLength[0] = 0;
        g_lineStep[1] = 0;
        g_lineStep[0] = direction;
    }

    if (rest < 0) {
        rest = -rest;
    }

    unsigned int fraction = (unsigned int) (((unsigned __int64) (unsigned int) rest << 32) / (unsigned int) rows);
    // index into g_lineStep and g_lineLength, 0 if the fraction carried over
    int index = 1 - (int) (fraction >> 31);
    int length = g_lineLength[index];
    unsigned int increment = fraction + 1;
    unsigned int error;

    if (step) {
        error = (unsigned int) (((unsigned __int64) ((unsigned int) rows >> 1) << 32) / (unsigned int) rows);
    }
    else {
        unsigned int pixels = abs(toX - fromX) + 1;
        index = 1;

        if (rows <= (int) ((pixels >> 1) + pixels)) {
            index = 0;
        }

        error = (unsigned int) (((unsigned __int64) (pixels >> 1) << 32) / (unsigned int) rows);
    }

    error += increment;

    Span* span = p_spans;
    int x = fromX;

    if (direction < 0) {
        // the runs go to the left, x is the left end of each
        x += g_lineStep[index] + 1;

        if (!step) {
            x--;
            error -= increment;
            x -= g_lineStep[index];
        }

        do {
            span->m_x = x;
            span->m_length = length;
            span->m_flags = 0x20;
            span->m_next = span + 1;
            span++;

            unsigned int sum = error + increment;
            index = sum < error ? 0 : 1;
            error = sum;
            x += g_lineStep[index];
            length = g_lineLength[index];
        } while (--rows);
    }
    else {
        do {
            span->m_x = x;
            span->m_length = length;
            span->m_flags = 0x20;
            span->m_next = span + 1;
            span++;

            x += g_lineStep[index];
            unsigned int sum = error + increment;
            index = sum < error ? 0 : 1;
            error = sum;
            length = g_lineLength[index];
        } while (--rows);
    }

    span[-1].m_next = 0;
    p_spans->m_flags = 0;
}
