// 8 bit pictures drawn turned into 8 bit buffers, routines of the table g_rotate8. All of this is hand
// written assembly in the original. p_stepX leads through the source from one target pixel to the next,
// p_stepY from the end of one target line to the next, p_destSkip is the same for the target.
#include "chaos/graph/rotate8modes.h"

static __forceinline void RotatePixels(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                       int p_stepX, int p_stepY, int p_destSkip, int p_parity, int p_mode)
{
    unsigned char rowParity = (unsigned char) (p_parity & 1) ^ 1;

    do {
        rowParity ^= 1;
        unsigned char parity = rowParity;
        int count = p_width;

        do {
            if (p_mode & c_stipple) {
                parity ^= 1;

                if (!parity) {
                    PutPixel(p_dest, p_source, p_mode);
                }
            }
            else {
                PutPixel(p_dest, p_source, p_mode);
            }

            p_source += p_stepX;
            p_dest++;
        } while (--count);

        p_dest += p_destSkip;
        p_source += p_stepY;
    } while (--p_height);
}

extern unsigned char g_colorTranslation[256];
// FUNCTION: RCRACERS 0x004463b6
void __cdecl Rotate8EmptyTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                    int p_stepX, int p_stepY, int p_destSkip, int p_parity)
{
    RotatePixels(p_dest, p_source, p_width, p_height, p_stepX, p_stepY, p_destSkip, p_parity,
                 c_empty | c_keyed | c_translated);
}

// FUNCTION: RCRACERS 0x004463f8
void __cdecl Rotate8Stipple(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                            int p_stepX, int p_stepY, int p_destSkip, int p_parity)
{
    RotatePixels(p_dest, p_source, p_width, p_height, p_stepX, p_stepY, p_destSkip, p_parity, c_stipple);
}

// FUNCTION: RCRACERS 0x0044643f
void __cdecl Rotate8StippleKeyed(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                 int p_stepX, int p_stepY, int p_destSkip, int p_parity)
{
    RotatePixels(p_dest, p_source, p_width, p_height, p_stepX, p_stepY, p_destSkip, p_parity, c_stipple | c_keyed);
}

// FUNCTION: RCRACERS 0x0044648b
void __cdecl Rotate8StippleTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                      int p_stepX, int p_stepY, int p_destSkip, int p_parity)
{
    RotatePixels(p_dest, p_source, p_width, p_height, p_stepX, p_stepY, p_destSkip, p_parity, c_stipple | c_translated);
}

// FUNCTION: RCRACERS 0x004464d8
void __cdecl Rotate8StippleKeyedTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width,
                                           int p_height, int p_stepX, int p_stepY, int p_destSkip, int p_parity)
{
    RotatePixels(p_dest, p_source, p_width, p_height, p_stepX, p_stepY, p_destSkip, p_parity,
                 c_stipple | c_keyed | c_translated);
}

// FUNCTION: RCRACERS 0x0044652a
void __cdecl Rotate8StippleEmpty(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                 int p_stepX, int p_stepY, int p_destSkip, int p_parity)
{
    RotatePixels(p_dest, p_source, p_width, p_height, p_stepX, p_stepY, p_destSkip, p_parity,
                 c_stipple | c_empty | c_keyed);
}

// FUNCTION: RCRACERS 0x0044657b
void __cdecl Rotate8StippleEmptyTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width,
                                           int p_height, int p_stepX, int p_stepY, int p_destSkip, int p_parity)
{
    RotatePixels(p_dest, p_source, p_width, p_height, p_stepX, p_stepY, p_destSkip, p_parity,
                 c_stipple | c_empty | c_keyed | c_translated);
}

// FUNCTION: RCRACERS 0x004465d2
void __cdecl Rotate8Xor(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height, int p_stepX,
                        int p_stepY, int p_destSkip, int p_parity)
{
    RotatePixels(p_dest, p_source, p_width, p_height, p_stepX, p_stepY, p_destSkip, p_parity, c_xor | c_keyed);
}

// FUNCTION: RCRACERS 0x00446609
void __cdecl Rotate8XorTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                  int p_stepX, int p_stepY, int p_destSkip, int p_parity)
{
    RotatePixels(p_dest, p_source, p_width, p_height, p_stepX, p_stepY, p_destSkip, p_parity,
                 c_xor | c_keyed | c_translated);
}

// FUNCTION: RCRACERS 0x00446646
void __cdecl Rotate8XorStipple(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                               int p_stepX, int p_stepY, int p_destSkip, int p_parity)
{
    RotatePixels(p_dest, p_source, p_width, p_height, p_stepX, p_stepY, p_destSkip, p_parity,
                 c_xor | c_stipple | c_keyed);
}

// FUNCTION: RCRACERS 0x00446692
void __cdecl Rotate8XorStippleTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width,
                                         int p_height, int p_stepX, int p_stepY, int p_destSkip, int p_parity)
{
    RotatePixels(p_dest, p_source, p_width, p_height, p_stepX, p_stepY, p_destSkip, p_parity,
                 c_xor | c_stipple | c_keyed | c_translated);
}
