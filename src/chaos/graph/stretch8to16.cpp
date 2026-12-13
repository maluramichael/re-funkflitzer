// 8 bit pictures stretched into 16 bit buffers, the routines of the tables g_stretch8To16 and
// g_stretch8To16Mirrored. All of this is hand written assembly in the original.
// p_fullWidth x p_fullHeight source pixels cover p_fullDestWidth x p_fullDestHeight pixels, of which
// p_width x p_height are drawn from column p_skipLeft and line p_skipTop on. p_source is already at the
// first of them. p_dest points to 16 bit pixels, p_destSkip is in bytes, p_palette is the address of 256
// 16 bit colours. A mirrored routine writes the rows of the target from right to left.

// defined in fill.cpp
extern unsigned char g_colorTranslation[256];

// from one line of the source to the next: [0] with carry of the fraction, [1] without
// GLOBAL: RCRACERS 0x0046d14c
int g_sourceRowStep[2];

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

// p_direction is the step through a row of the target, -1 for the mirrored routines
static __forceinline void StretchPixels(const unsigned char* p_source, int p_sourcePitch, int p_fullWidth,
                                        int p_fullHeight, unsigned char* p_dest, int p_destSkip, int p_width,
                                        int p_height, int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft,
                                        int p_skipTop, unsigned int p_palette, int p_parity, int p_mode,
                                        int p_direction)
{
    unsigned char rowParity = (unsigned char) (p_parity & 1) ^ 1;

    int lines = (unsigned int) p_fullHeight / (unsigned int) p_fullDestHeight;
    g_sourceRowStep[1] = lines * p_sourcePitch;
    g_sourceRowStep[0] = g_sourceRowStep[1] + p_sourcePitch;

    unsigned int rest = (unsigned int) p_fullHeight % (unsigned int) p_fullDestHeight;
    unsigned int rowFraction = (unsigned int) (((unsigned __int64) rest << 32) / (unsigned int) p_fullDestHeight);
    unsigned int rowError = rowFraction * p_skipTop;

    int step = (unsigned int) p_fullWidth / (unsigned int) p_fullDestWidth;
    rest = (unsigned int) p_fullWidth % (unsigned int) p_fullDestWidth;
    unsigned int fraction = (unsigned int) (((unsigned __int64) rest << 32) / (unsigned int) p_fullDestWidth);
    unsigned int start = fraction * p_skipLeft;

    const unsigned char* row = p_source;
    unsigned short* pixel = (unsigned short*) p_dest;
    const unsigned short* colors = (const unsigned short*) p_palette;

    do {
        const unsigned char* source = row;
        unsigned int error = start;
        int count = p_width;

        rowParity ^= 1;
        unsigned char parity = rowParity;

        do {
            if (p_mode & c_stipple) {
                parity ^= 1;

                if (!parity) {
                    PutPixel(pixel, source, colors, p_mode);
                }
            }
            else {
                PutPixel(pixel, source, colors, p_mode);
            }

            unsigned int sum = error + fraction;
            source += step + (sum < error);
            error = sum;
            pixel += p_direction;
        } while (--count);

        pixel = (unsigned short*) ((unsigned char*) pixel + p_destSkip);

        unsigned int sum = rowError + rowFraction;
        row += g_sourceRowStep[sum < rowError ? 0 : 1];
        rowError = sum;
    } while (--p_height);
}

// p_sourceWidth and p_sourceHeight are unused

// FUNCTION: RCRACERS 0x004431f2
void __cdecl Stretch8To16(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth, int p_sourceHeight,
                          int p_fullWidth, int p_fullHeight, unsigned char* p_dest, int p_destSkip, int p_width,
                          int p_height, int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                          unsigned int p_palette, int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, p_palette, p_parity, 0, 1);
}

// FUNCTION: RCRACERS 0x0044329d
void __cdecl Stretch8To16Keyed(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth, int p_sourceHeight,
                               int p_fullWidth, int p_fullHeight, unsigned char* p_dest, int p_destSkip, int p_width,
                               int p_height, int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                               unsigned int p_palette, int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, p_palette, p_parity, c_keyed, 1);
}

// FUNCTION: RCRACERS 0x0044334e
void __cdecl Stretch8To16Translated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                    int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                    int p_destSkip, int p_width, int p_height, int p_fullDestWidth,
                                    int p_fullDestHeight, int p_skipLeft, int p_skipTop, unsigned int p_palette,
                                    int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, p_palette, p_parity, c_translated, 1);
}

// FUNCTION: RCRACERS 0x00443403
void __cdecl Stretch8To16KeyedTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                         int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                         int p_destSkip, int p_width, int p_height, int p_fullDestWidth,
                                         int p_fullDestHeight, int p_skipLeft, int p_skipTop, unsigned int p_palette,
                                         int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, p_palette, p_parity, c_keyed | c_translated,
                  1);
}

// FUNCTION: RCRACERS 0x004434be
void __cdecl Stretch8To16Empty(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth, int p_sourceHeight,
                               int p_fullWidth, int p_fullHeight, unsigned char* p_dest, int p_destSkip, int p_width,
                               int p_height, int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                               unsigned int p_palette, int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, p_palette, p_parity, c_empty | c_keyed, 1);
}

// FUNCTION: RCRACERS 0x00443575
void __cdecl Stretch8To16EmptyTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                         int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                         int p_destSkip, int p_width, int p_height, int p_fullDestWidth,
                                         int p_fullDestHeight, int p_skipLeft, int p_skipTop, unsigned int p_palette,
                                         int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, p_palette, p_parity,
                  c_empty | c_keyed | c_translated, 1);
}

// FUNCTION: RCRACERS 0x00443636
void __cdecl Stretch8To16Stipple(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                 int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                 int p_destSkip, int p_width, int p_height, int p_fullDestWidth, int p_fullDestHeight,
                                 int p_skipLeft, int p_skipTop, unsigned int p_palette, int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, p_palette, p_parity, c_stipple, 1);
}

// FUNCTION: RCRACERS 0x004436ff
void __cdecl Stretch8To16StippleKeyed(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                      int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                      int p_destSkip, int p_width, int p_height, int p_fullDestWidth,
                                      int p_fullDestHeight, int p_skipLeft, int p_skipTop, unsigned int p_palette,
                                      int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, p_palette, p_parity, c_stipple | c_keyed,
                  1);
}

// FUNCTION: RCRACERS 0x004437ce
void __cdecl Stretch8To16StippleTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                           int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                           int p_destSkip, int p_width, int p_height, int p_fullDestWidth,
                                           int p_fullDestHeight, int p_skipLeft, int p_skipTop, unsigned int p_palette,
                                           int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, p_palette, p_parity,
                  c_stipple | c_translated, 1);
}

// FUNCTION: RCRACERS 0x004438a1
void __cdecl Stretch8To16StippleKeyedTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                                int p_sourceHeight, int p_fullWidth, int p_fullHeight,
                                                unsigned char* p_dest, int p_destSkip, int p_width, int p_height,
                                                int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft,
                                                int p_skipTop, unsigned int p_palette, int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, p_palette, p_parity,
                  c_stipple | c_keyed | c_translated, 1);
}

// FUNCTION: RCRACERS 0x0044397a
void __cdecl Stretch8To16StippleEmpty(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                      int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                      int p_destSkip, int p_width, int p_height, int p_fullDestWidth,
                                      int p_fullDestHeight, int p_skipLeft, int p_skipTop, unsigned int p_palette,
                                      int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, p_palette, p_parity,
                  c_stipple | c_empty | c_keyed, 1);
}

// FUNCTION: RCRACERS 0x00443a4f
void __cdecl Stretch8To16StippleEmptyTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                                int p_sourceHeight, int p_fullWidth, int p_fullHeight,
                                                unsigned char* p_dest, int p_destSkip, int p_width, int p_height,
                                                int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft,
                                                int p_skipTop, unsigned int p_palette, int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, p_palette, p_parity,
                  c_stipple | c_empty | c_keyed | c_translated, 1);
}

// FUNCTION: RCRACERS 0x00443b2e
void __cdecl Stretch8To16Xor(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth, int p_sourceHeight,
                             int p_fullWidth, int p_fullHeight, unsigned char* p_dest, int p_destSkip, int p_width,
                             int p_height, int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                             unsigned int p_palette, int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, p_palette, p_parity, c_xor | c_keyed, 1);
}

// FUNCTION: RCRACERS 0x00443bdf
void __cdecl Stretch8To16XorTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                       int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                       int p_destSkip, int p_width, int p_height, int p_fullDestWidth,
                                       int p_fullDestHeight, int p_skipLeft, int p_skipTop, unsigned int p_palette,
                                       int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, p_palette, p_parity,
                  c_xor | c_keyed | c_translated, 1);
}

// FUNCTION: RCRACERS 0x00443c9a
void __cdecl Stretch8To16XorStipple(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                    int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                    int p_destSkip, int p_width, int p_height, int p_fullDestWidth,
                                    int p_fullDestHeight, int p_skipLeft, int p_skipTop, unsigned int p_palette,
                                    int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, p_palette, p_parity,
                  c_xor | c_stipple | c_keyed, 1);
}

// FUNCTION: RCRACERS 0x00443d69
void __cdecl Stretch8To16XorStippleTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                              int p_sourceHeight, int p_fullWidth, int p_fullHeight,
                                              unsigned char* p_dest, int p_destSkip, int p_width, int p_height,
                                              int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                                              unsigned int p_palette, int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, p_palette, p_parity,
                  c_xor | c_stipple | c_keyed | c_translated, 1);
}

// the next four are in no table

// FUNCTION: RCRACERS 0x00443e42
void __cdecl Stretch8To16XorStippleEmpty(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                         int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                         int p_destSkip, int p_width, int p_height, int p_fullDestWidth,
                                         int p_fullDestHeight, int p_skipLeft, int p_skipTop, unsigned int p_palette,
                                         int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, p_palette, p_parity,
                  c_xor | c_stipple | c_empty, 1);
}

// FUNCTION: RCRACERS 0x00443f11
void __cdecl Stretch8To16XorStippleEmptyKeyed(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                              int p_sourceHeight, int p_fullWidth, int p_fullHeight,
                                              unsigned char* p_dest, int p_destSkip, int p_width, int p_height,
                                              int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                                              unsigned int p_palette, int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, p_palette, p_parity,
                  c_xor | c_stipple | c_empty | c_keyed, 1);
}

// FUNCTION: RCRACERS 0x00443fe6
void __cdecl Stretch8To16XorStippleEmptyTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                                   int p_sourceHeight, int p_fullWidth, int p_fullHeight,
                                                   unsigned char* p_dest, int p_destSkip, int p_width, int p_height,
                                                   int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft,
                                                   int p_skipTop, unsigned int p_palette, int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, p_palette, p_parity,
                  c_xor | c_stipple | c_empty | c_translated, 1);
}

// FUNCTION: RCRACERS 0x004440bf
void __cdecl Stretch8To16XorStippleEmptyKeyedTranslated(const unsigned char* p_source, int p_sourcePitch,
                                                        int p_sourceWidth, int p_sourceHeight, int p_fullWidth,
                                                        int p_fullHeight, unsigned char* p_dest, int p_destSkip,
                                                        int p_width, int p_height, int p_fullDestWidth,
                                                        int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                                                        unsigned int p_palette, int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, p_palette, p_parity,
                  c_xor | c_stipple | c_empty | c_keyed | c_translated, 1);
}

// FUNCTION: RCRACERS 0x0044419e
void __cdecl Stretch8To16Mirrored(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                  int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                  int p_destSkip, int p_width, int p_height, int p_fullDestWidth, int p_fullDestHeight,
                                  int p_skipLeft, int p_skipTop, unsigned int p_palette, int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, p_palette, p_parity, 0, -1);
}

// FUNCTION: RCRACERS 0x00444249
void __cdecl Stretch8To16MirroredKeyed(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                       int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                       int p_destSkip, int p_width, int p_height, int p_fullDestWidth,
                                       int p_fullDestHeight, int p_skipLeft, int p_skipTop, unsigned int p_palette,
                                       int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, p_palette, p_parity, c_keyed, -1);
}

// FUNCTION: RCRACERS 0x004442fa
void __cdecl Stretch8To16MirroredTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                            int p_sourceHeight, int p_fullWidth, int p_fullHeight,
                                            unsigned char* p_dest, int p_destSkip, int p_width, int p_height,
                                            int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                                            unsigned int p_palette, int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, p_palette, p_parity, c_translated, -1);
}

// FUNCTION: RCRACERS 0x004443af
void __cdecl Stretch8To16MirroredKeyedTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                                 int p_sourceHeight, int p_fullWidth, int p_fullHeight,
                                                 unsigned char* p_dest, int p_destSkip, int p_width, int p_height,
                                                 int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft,
                                                 int p_skipTop, unsigned int p_palette, int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, p_palette, p_parity, c_keyed | c_translated,
                  -1);
}

// FUNCTION: RCRACERS 0x0044446a
void __cdecl Stretch8To16MirroredEmpty(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                       int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                       int p_destSkip, int p_width, int p_height, int p_fullDestWidth,
                                       int p_fullDestHeight, int p_skipLeft, int p_skipTop, unsigned int p_palette,
                                       int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, p_palette, p_parity, c_empty | c_keyed, -1);
}

// FUNCTION: RCRACERS 0x00444521
void __cdecl Stretch8To16MirroredEmptyTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                                 int p_sourceHeight, int p_fullWidth, int p_fullHeight,
                                                 unsigned char* p_dest, int p_destSkip, int p_width, int p_height,
                                                 int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft,
                                                 int p_skipTop, unsigned int p_palette, int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, p_palette, p_parity,
                  c_empty | c_keyed | c_translated, -1);
}

// FUNCTION: RCRACERS 0x004445e2
void __cdecl Stretch8To16MirroredStipple(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                         int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                         int p_destSkip, int p_width, int p_height, int p_fullDestWidth,
                                         int p_fullDestHeight, int p_skipLeft, int p_skipTop, unsigned int p_palette,
                                         int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, p_palette, p_parity, c_stipple, -1);
}

// FUNCTION: RCRACERS 0x004446ab
void __cdecl Stretch8To16MirroredStippleKeyed(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                              int p_sourceHeight, int p_fullWidth, int p_fullHeight,
                                              unsigned char* p_dest, int p_destSkip, int p_width, int p_height,
                                              int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                                              unsigned int p_palette, int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, p_palette, p_parity, c_stipple | c_keyed,
                  -1);
}

// FUNCTION: RCRACERS 0x0044477a
void __cdecl Stretch8To16MirroredStippleTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                                   int p_sourceHeight, int p_fullWidth, int p_fullHeight,
                                                   unsigned char* p_dest, int p_destSkip, int p_width, int p_height,
                                                   int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft,
                                                   int p_skipTop, unsigned int p_palette, int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, p_palette, p_parity,
                  c_stipple | c_translated, -1);
}

// FUNCTION: RCRACERS 0x0044484d
void __cdecl Stretch8To16MirroredStippleKeyedTranslated(const unsigned char* p_source, int p_sourcePitch,
                                                        int p_sourceWidth, int p_sourceHeight, int p_fullWidth,
                                                        int p_fullHeight, unsigned char* p_dest, int p_destSkip,
                                                        int p_width, int p_height, int p_fullDestWidth,
                                                        int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                                                        unsigned int p_palette, int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, p_palette, p_parity,
                  c_stipple | c_keyed | c_translated, -1);
}

// FUNCTION: RCRACERS 0x00444926
void __cdecl Stretch8To16MirroredStippleEmpty(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                              int p_sourceHeight, int p_fullWidth, int p_fullHeight,
                                              unsigned char* p_dest, int p_destSkip, int p_width, int p_height,
                                              int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                                              unsigned int p_palette, int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, p_palette, p_parity,
                  c_stipple | c_empty | c_keyed, -1);
}

// FUNCTION: RCRACERS 0x004449fb
void __cdecl Stretch8To16MirroredStippleEmptyTranslated(const unsigned char* p_source, int p_sourcePitch,
                                                        int p_sourceWidth, int p_sourceHeight, int p_fullWidth,
                                                        int p_fullHeight, unsigned char* p_dest, int p_destSkip,
                                                        int p_width, int p_height, int p_fullDestWidth,
                                                        int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                                                        unsigned int p_palette, int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, p_palette, p_parity,
                  c_stipple | c_empty | c_keyed | c_translated, -1);
}

// FUNCTION: RCRACERS 0x00444ada
void __cdecl Stretch8To16MirroredXor(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                     int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                     int p_destSkip, int p_width, int p_height, int p_fullDestWidth,
                                     int p_fullDestHeight, int p_skipLeft, int p_skipTop, unsigned int p_palette,
                                     int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, p_palette, p_parity, c_xor | c_keyed, -1);
}

// FUNCTION: RCRACERS 0x00444b8b
void __cdecl Stretch8To16MirroredXorTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                               int p_sourceHeight, int p_fullWidth, int p_fullHeight,
                                               unsigned char* p_dest, int p_destSkip, int p_width, int p_height,
                                               int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                                               unsigned int p_palette, int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, p_palette, p_parity,
                  c_xor | c_keyed | c_translated, -1);
}

// FUNCTION: RCRACERS 0x00444c46
void __cdecl Stretch8To16MirroredXorStipple(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                            int p_sourceHeight, int p_fullWidth, int p_fullHeight,
                                            unsigned char* p_dest, int p_destSkip, int p_width, int p_height,
                                            int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                                            unsigned int p_palette, int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, p_palette, p_parity,
                  c_xor | c_stipple | c_keyed, -1);
}

// FUNCTION: RCRACERS 0x00444d15
void __cdecl Stretch8To16MirroredXorStippleTranslated(const unsigned char* p_source, int p_sourcePitch,
                                                      int p_sourceWidth, int p_sourceHeight, int p_fullWidth,
                                                      int p_fullHeight, unsigned char* p_dest, int p_destSkip,
                                                      int p_width, int p_height, int p_fullDestWidth,
                                                      int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                                                      unsigned int p_palette, int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, p_palette, p_parity,
                  c_xor | c_stipple | c_keyed | c_translated, -1);
}
