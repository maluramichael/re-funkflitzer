// 8 bit pictures drawn turned by a multiple of 90 degrees, the routines of the table g_rotate8. All of this is
// hand written assembly in the original. p_stepX leads from one pixel of the source to the next of the same
// row of the target, p_stepY from there to the start of the next row. p_parity is unused here.

#include "chaos/graph/pixel8.h"

static __forceinline void RotatePixels(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                       int p_stepX, int p_stepY, int p_destSkip, int p_mode)
{
    do {
        int count = p_width;

        do {
            PutPixel(p_dest, p_source, p_mode);
            p_source += p_stepX;
            p_dest++;
        } while (--count);

        p_dest += p_destSkip;
        p_source += p_stepY;
    } while (--p_height);
}

// FUNCTION: RCRACERS 0x0044629c
void __cdecl Rotate8(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height, int p_stepX,
                     int p_stepY, int p_destSkip, int p_parity)
{
    RotatePixels(p_dest, p_source, p_width, p_height, p_stepX, p_stepY, p_destSkip, 0);
}

// FUNCTION: RCRACERS 0x004462ce
void __cdecl Rotate8Keyed(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height, int p_stepX,
                          int p_stepY, int p_destSkip, int p_parity)
{
    RotatePixels(p_dest, p_source, p_width, p_height, p_stepX, p_stepY, p_destSkip, c_keyed);
}

extern unsigned char g_colorTranslation[256];
// FUNCTION: RCRACERS 0x00446305
void __cdecl Rotate8Translated(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                               int p_stepX, int p_stepY, int p_destSkip, int p_parity)
{
    RotatePixels(p_dest, p_source, p_width, p_height, p_stepX, p_stepY, p_destSkip, c_translated);
}

// FUNCTION: RCRACERS 0x0044633d
void __cdecl Rotate8KeyedTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                    int p_stepX, int p_stepY, int p_destSkip, int p_parity)
{
    RotatePixels(p_dest, p_source, p_width, p_height, p_stepX, p_stepY, p_destSkip, c_keyed | c_translated);
}

// FUNCTION: RCRACERS 0x0044637a
void __cdecl Rotate8Empty(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height, int p_stepX,
                          int p_stepY, int p_destSkip, int p_parity)
{
    RotatePixels(p_dest, p_source, p_width, p_height, p_stepX, p_stepY, p_destSkip, c_empty | c_keyed);
}
