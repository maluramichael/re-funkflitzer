// 8 bit pictures drawn into 8 bit buffers, the routines of the table g_blit8. All of this is hand written
// assembly in the original. The skips lead from the end of a row to the start of the next one. Bit 0 of
// p_flags mirrors: the rows of the source are read from right to left. The two Aligned routines are in no
// table, they are like the next two but move four pixels at once where the target is aligned.

#include "chaos/graph/pixel8.h"

// p_direction is the step through a row of the source
static __forceinline void BlitPixels(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                     int p_sourceSkip, int p_destSkip, int p_direction, int p_parity, int p_mode)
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

            p_source += p_direction;
            p_dest++;
        } while (--count);

        p_dest += p_destSkip;
        p_source += p_sourceSkip;
    } while (--p_height);
}

// FUNCTION: RCRACERS 0x00444df0
void __cdecl Blit8Aligned(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                          int p_sourceSkip, int p_destSkip, int p_flags, int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, (p_flags & 1) ? -1 : 1, p_parity, 0);
}

// FUNCTION: RCRACERS 0x00444eb8
void __cdecl Blit8KeyedAligned(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                               int p_sourceSkip, int p_destSkip, int p_flags, int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, (p_flags & 1) ? -1 : 1, p_parity, c_keyed);
}

// FUNCTION: RCRACERS 0x00444f55
void __cdecl Blit8(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height, int p_sourceSkip,
                   int p_destSkip, int p_flags, int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, (p_flags & 1) ? -1 : 1, p_parity, 0);
}

// FUNCTION: RCRACERS 0x00444fd9
void __cdecl Blit8Keyed(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                        int p_sourceSkip, int p_destSkip, int p_flags, int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, (p_flags & 1) ? -1 : 1, p_parity, c_keyed);
}

extern unsigned char g_colorTranslation[256];
// FUNCTION: RCRACERS 0x0044536d
void __cdecl Blit8Translated(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                             int p_sourceSkip, int p_destSkip, int p_flags, int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, (p_flags & 1) ? -1 : 1, p_parity,
               c_translated);
}

// FUNCTION: RCRACERS 0x004453b1
void __cdecl Blit8KeyedTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                  int p_sourceSkip, int p_destSkip, int p_flags, int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, (p_flags & 1) ? -1 : 1, p_parity,
               c_keyed | c_translated);
}

// FUNCTION: RCRACERS 0x004453fa
void __cdecl Blit8Empty(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                        int p_sourceSkip, int p_destSkip, int p_flags, int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, (p_flags & 1) ? -1 : 1, p_parity,
               c_empty | c_keyed);
}

// FUNCTION: RCRACERS 0x00445442
void __cdecl Blit8EmptyTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                  int p_sourceSkip, int p_destSkip, int p_flags, int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, (p_flags & 1) ? -1 : 1, p_parity,
               c_empty | c_keyed | c_translated);
}

// FUNCTION: RCRACERS 0x00445490
void __cdecl Blit8Stipple(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                          int p_sourceSkip, int p_destSkip, int p_flags, int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, (p_flags & 1) ? -1 : 1, p_parity,
               c_stipple);
}

// FUNCTION: RCRACERS 0x004454e3
void __cdecl Blit8StippleKeyed(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                               int p_sourceSkip, int p_destSkip, int p_flags, int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, (p_flags & 1) ? -1 : 1, p_parity,
               c_stipple | c_keyed);
}

// FUNCTION: RCRACERS 0x0044553b
void __cdecl Blit8StippleTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                    int p_sourceSkip, int p_destSkip, int p_flags, int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, (p_flags & 1) ? -1 : 1, p_parity,
               c_stipple | c_translated);
}

// FUNCTION: RCRACERS 0x00445594
void __cdecl Blit8StippleKeyedTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width,
                                         int p_height, int p_sourceSkip, int p_destSkip, int p_flags, int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, (p_flags & 1) ? -1 : 1, p_parity,
               c_stipple | c_keyed | c_translated);
}

// FUNCTION: RCRACERS 0x004455f2
void __cdecl Blit8StippleEmpty(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                               int p_sourceSkip, int p_destSkip, int p_flags, int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, (p_flags & 1) ? -1 : 1, p_parity,
               c_stipple | c_empty | c_keyed);
}

// FUNCTION: RCRACERS 0x0044564f
void __cdecl Blit8StippleEmptyTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width,
                                         int p_height, int p_sourceSkip, int p_destSkip, int p_flags, int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, (p_flags & 1) ? -1 : 1, p_parity,
               c_stipple | c_empty | c_keyed | c_translated);
}

// FUNCTION: RCRACERS 0x004456b2
void __cdecl Blit8Xor(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height, int p_sourceSkip,
                      int p_destSkip, int p_flags, int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, (p_flags & 1) ? -1 : 1, p_parity,
               c_xor | c_keyed);
}

// FUNCTION: RCRACERS 0x004456f5
void __cdecl Blit8XorTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                int p_sourceSkip, int p_destSkip, int p_flags, int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, (p_flags & 1) ? -1 : 1, p_parity,
               c_xor | c_keyed | c_translated);
}

// FUNCTION: RCRACERS 0x0044573e
void __cdecl Blit8XorStipple(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                             int p_sourceSkip, int p_destSkip, int p_flags, int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, (p_flags & 1) ? -1 : 1, p_parity,
               c_xor | c_stipple | c_keyed);
}

// FUNCTION: RCRACERS 0x00445796
void __cdecl Blit8XorStippleTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                       int p_sourceSkip, int p_destSkip, int p_flags, int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, (p_flags & 1) ? -1 : 1, p_parity,
               c_xor | c_stipple | c_keyed | c_translated);
}
