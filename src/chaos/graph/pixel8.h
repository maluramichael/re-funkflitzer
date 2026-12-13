// What the routines that draw 8 bit pictures into 8 bit buffers do with a pixel.

#ifndef PIXEL8_H
#define PIXEL8_H

// defined in fill.cpp
extern unsigned char g_colorTranslation[256];

enum {
    c_keyed = 1,      // colour 0 is transparent
    c_translated = 2, // the source goes through g_colorTranslation first
    c_empty = 4,      // only where the target is 0
    c_stipple = 8,    // every second pixel as on a chess board, p_parity selects which half
    c_xor = 16
};

static __forceinline void PutPixel(unsigned char* p_pixel, const unsigned char* p_source, int p_mode)
{
    if ((p_mode & c_empty) && *p_pixel) {
        return;
    }

    unsigned char color = *p_source;

    if (p_mode & c_translated) {
        color = g_colorTranslation[color];
    }

    if ((p_mode & c_keyed) && !color) {
        return;
    }

    if (p_mode & c_xor) {
        *p_pixel ^= color;
    }
    else {
        *p_pixel = color;
    }
}

#endif
