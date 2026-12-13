// 8 bit pictures drawn into 16 bit buffers, the routines of the tables g_blit8To16 and g_blit8To16Mirrored.
// All of this is hand written assembly in the original.
// p_dest points to 16 bit pixels, the skips lead from the end of a row to the start of the next one,
// p_destSkip in bytes. p_palette is the address of 256 16 bit colours, aligned to 512 bytes. A mirrored
// routine reads the rows of the source from right to left.

// defined in fill.cpp
extern unsigned char g_colorTranslation[256];

// what a routine does with a pixel, the bits are those of the index into the tables
enum {
    c_keyed = 1,      // colour 0 is transparent
    c_translated = 2, // the source goes through g_colorTranslation first
    c_empty = 4,      // only where the target is 0
    c_stipple = 8,    // every second pixel as on a chess board, p_parity selects which half
    c_xor = 16
};

static __forceinline void PutPixel(unsigned short* p_pixel, const unsigned char* p_source,
                                   const unsigned short* p_colors, int p_mode)
{
    if ((p_mode & c_empty) && *p_pixel) {
        return;
    }

    unsigned char index = *p_source;

    if (p_mode & c_translated) {
        index = g_colorTranslation[index];
    }

    unsigned short color = p_colors[index];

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

// p_direction is the step through a row of the source, -1 for the mirrored routines
static __forceinline void BlitPixels(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                     int p_sourceSkip, int p_destSkip, unsigned int p_palette, int p_parity, int p_mode,
                                     int p_direction)
{
    unsigned short* pixel = (unsigned short*) p_dest;
    const unsigned short* colors = (const unsigned short*) p_palette;
    unsigned char rowParity = (unsigned char) p_parity ^ 1;

    do {
        unsigned char parity = rowParity;
        int count = p_width;

        do {
            if (p_mode & c_stipple) {
                parity ^= 1;

                if (!parity) {
                    PutPixel(pixel, p_source, colors, p_mode);
                }
            }
            else {
                PutPixel(pixel, p_source, colors, p_mode);
            }

            p_source += p_direction;
            pixel++;
        } while (--count);

        rowParity ^= 1;
        pixel = (unsigned short*) ((unsigned char*) pixel + p_destSkip);
        p_source += p_sourceSkip;
    } while (--p_height);
}

// FUNCTION: RCRACERS 0x00442974
void __cdecl Blit8To16EmptyTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                      int p_sourceSkip, int p_destSkip, unsigned int p_palette, int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, p_palette, p_parity,
               c_empty | c_keyed | c_translated, 1);
}

// FUNCTION: RCRACERS 0x004429ca
void __cdecl Blit8To16Stipple(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                              int p_sourceSkip, int p_destSkip, unsigned int p_palette, int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, p_palette, p_parity, c_stipple, 1);
}

// FUNCTION: RCRACERS 0x00442a1b
void __cdecl Blit8To16StippleKeyed(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                   int p_sourceSkip, int p_destSkip, unsigned int p_palette, int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, p_palette, p_parity, c_stipple | c_keyed,
               1);
}

// FUNCTION: RCRACERS 0x00442a72
void __cdecl Blit8To16StippleTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                        int p_sourceSkip, int p_destSkip, unsigned int p_palette, int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, p_palette, p_parity,
               c_stipple | c_translated, 1);
}

// FUNCTION: RCRACERS 0x00442acd
void __cdecl Blit8To16StippleKeyedTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width,
                                             int p_height, int p_sourceSkip, int p_destSkip, unsigned int p_palette,
                                             int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, p_palette, p_parity,
               c_stipple | c_keyed | c_translated, 1);
}

// FUNCTION: RCRACERS 0x00442b2e
void __cdecl Blit8To16StippleEmpty(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                   int p_sourceSkip, int p_destSkip, unsigned int p_palette, int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, p_palette, p_parity,
               c_stipple | c_empty | c_keyed, 1);
}

// FUNCTION: RCRACERS 0x00442b8b
void __cdecl Blit8To16StippleEmptyTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width,
                                             int p_height, int p_sourceSkip, int p_destSkip, unsigned int p_palette,
                                             int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, p_palette, p_parity,
               c_stipple | c_empty | c_keyed | c_translated, 1);
}

// FUNCTION: RCRACERS 0x00442bf2
void __cdecl Blit8To16Xor(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                          int p_sourceSkip, int p_destSkip, unsigned int p_palette, int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, p_palette, p_parity, c_xor | c_keyed, 1);
}

// FUNCTION: RCRACERS 0x00442c38
void __cdecl Blit8To16XorTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                    int p_sourceSkip, int p_destSkip, unsigned int p_palette, int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, p_palette, p_parity,
               c_xor | c_keyed | c_translated, 1);
}

// FUNCTION: RCRACERS 0x00442c88
void __cdecl Blit8To16XorStipple(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                 int p_sourceSkip, int p_destSkip, unsigned int p_palette, int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, p_palette, p_parity,
               c_xor | c_stipple | c_keyed, 1);
}

// FUNCTION: RCRACERS 0x00442cdf
void __cdecl Blit8To16XorStippleTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width,
                                           int p_height, int p_sourceSkip, int p_destSkip, unsigned int p_palette,
                                           int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, p_palette, p_parity,
               c_xor | c_stipple | c_keyed | c_translated, 1);
}

// FUNCTION: RCRACERS 0x00442d40
void __cdecl Blit8To16MirroredTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width,
                                         int p_height, int p_sourceSkip, int p_destSkip, unsigned int p_palette,
                                         int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, p_palette, p_parity, c_translated, -1);
}

// FUNCTION: RCRACERS 0x00442d8a
void __cdecl Blit8To16MirroredKeyedTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width,
                                              int p_height, int p_sourceSkip, int p_destSkip, unsigned int p_palette,
                                              int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, p_palette, p_parity,
               c_keyed | c_translated, -1);
}

// FUNCTION: RCRACERS 0x00442dda
void __cdecl Blit8To16MirroredEmpty(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                    int p_sourceSkip, int p_destSkip, unsigned int p_palette, int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, p_palette, p_parity, c_empty | c_keyed,
               -1);
}

// FUNCTION: RCRACERS 0x00442e26
void __cdecl Blit8To16MirroredEmptyTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width,
                                              int p_height, int p_sourceSkip, int p_destSkip, unsigned int p_palette,
                                              int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, p_palette, p_parity,
               c_empty | c_keyed | c_translated, -1);
}

// FUNCTION: RCRACERS 0x00442e7c
void __cdecl Blit8To16MirroredStipple(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                      int p_sourceSkip, int p_destSkip, unsigned int p_palette, int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, p_palette, p_parity, c_stipple, -1);
}

// FUNCTION: RCRACERS 0x00442ecd
void __cdecl Blit8To16MirroredStippleKeyed(unsigned char* p_dest, const unsigned char* p_source, int p_width,
                                           int p_height, int p_sourceSkip, int p_destSkip, unsigned int p_palette,
                                           int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, p_palette, p_parity, c_stipple | c_keyed,
               -1);
}

// FUNCTION: RCRACERS 0x00442f24
void __cdecl Blit8To16MirroredStippleTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width,
                                                int p_height, int p_sourceSkip, int p_destSkip, unsigned int p_palette,
                                                int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, p_palette, p_parity,
               c_stipple | c_translated, -1);
}

// FUNCTION: RCRACERS 0x00442f7f
void __cdecl Blit8To16MirroredStippleKeyedTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width,
                                                     int p_height, int p_sourceSkip, int p_destSkip,
                                                     unsigned int p_palette, int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, p_palette, p_parity,
               c_stipple | c_keyed | c_translated, -1);
}

// FUNCTION: RCRACERS 0x00442fe0
void __cdecl Blit8To16MirroredStippleEmpty(unsigned char* p_dest, const unsigned char* p_source, int p_width,
                                           int p_height, int p_sourceSkip, int p_destSkip, unsigned int p_palette,
                                           int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, p_palette, p_parity,
               c_stipple | c_empty | c_keyed, -1);
}

// FUNCTION: RCRACERS 0x0044303d
void __cdecl Blit8To16MirroredStippleEmptyTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width,
                                                     int p_height, int p_sourceSkip, int p_destSkip,
                                                     unsigned int p_palette, int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, p_palette, p_parity,
               c_stipple | c_empty | c_keyed | c_translated, -1);
}

// FUNCTION: RCRACERS 0x004430a4
void __cdecl Blit8To16MirroredXor(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                  int p_sourceSkip, int p_destSkip, unsigned int p_palette, int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, p_palette, p_parity, c_xor | c_keyed, -1);
}

// FUNCTION: RCRACERS 0x004430ea
void __cdecl Blit8To16MirroredXorTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width,
                                            int p_height, int p_sourceSkip, int p_destSkip, unsigned int p_palette,
                                            int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, p_palette, p_parity,
               c_xor | c_keyed | c_translated, -1);
}

// FUNCTION: RCRACERS 0x0044313a
void __cdecl Blit8To16MirroredXorStipple(unsigned char* p_dest, const unsigned char* p_source, int p_width,
                                         int p_height, int p_sourceSkip, int p_destSkip, unsigned int p_palette,
                                         int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, p_palette, p_parity,
               c_xor | c_stipple | c_keyed, -1);
}

// FUNCTION: RCRACERS 0x00443191
void __cdecl Blit8To16MirroredXorStippleTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width,
                                                   int p_height, int p_sourceSkip, int p_destSkip,
                                                   unsigned int p_palette, int p_parity)
{
    BlitPixels(p_dest, p_source, p_width, p_height, p_sourceSkip, p_destSkip, p_palette, p_parity,
               c_xor | c_stipple | c_keyed | c_translated, -1);
}
