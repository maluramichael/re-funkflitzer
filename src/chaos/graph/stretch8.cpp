// 8 bit pictures stretched into 8 bit buffers, the routines of the table g_stretch8. All of this is hand
// written assembly in the original. The parameters are those of the routines in stretch8to16.cpp. p_flags
// mirrors: the rows of the target are written from right to left, p_dest is the right end then. The first two
// routines mirror for every p_flags other than 0, the others look at bit 0.

#include "chaos/graph/pixel8.h"

// from one line of the source to the next: [0] with carry of the fraction, [1] without
// GLOBAL: RCRACERS 0x0046d464
int g_stretch8RowStep[2];

// the same for the two routines that only copy
// GLOBAL: RCRACERS 0x0046d474
int g_stretch8CopyRowStep[2];

// p_direction is the step through a row of the target
static __forceinline void StretchPixels(const unsigned char* p_source, int p_sourcePitch, int p_fullWidth,
                                        int p_fullHeight, unsigned char* p_dest, int p_destSkip, int p_width,
                                        int p_height, int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft,
                                        int p_skipTop, int p_direction, int p_parity, int p_mode, int* p_rowStep)
{
    unsigned char rowParity = (unsigned char) (p_parity & 1) ^ 1;

    int lines = (unsigned int) p_fullHeight / (unsigned int) p_fullDestHeight;
    p_rowStep[1] = lines * p_sourcePitch;
    p_rowStep[0] = p_rowStep[1] + p_sourcePitch;

    unsigned int rest = (unsigned int) p_fullHeight % (unsigned int) p_fullDestHeight;
    unsigned int rowFraction = (unsigned int) (((unsigned __int64) rest << 32) / (unsigned int) p_fullDestHeight);
    unsigned int rowError = rowFraction * p_skipTop;

    int step = (unsigned int) p_fullWidth / (unsigned int) p_fullDestWidth;
    rest = (unsigned int) p_fullWidth % (unsigned int) p_fullDestWidth;
    unsigned int fraction = (unsigned int) (((unsigned __int64) rest << 32) / (unsigned int) p_fullDestWidth);
    unsigned int start = fraction * p_skipLeft;

    const unsigned char* row = p_source;
    unsigned char* pixel = p_dest;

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
                    PutPixel(pixel, source, p_mode);
                }
            }
            else {
                PutPixel(pixel, source, p_mode);
            }

            unsigned int sum = error + fraction;
            source += step + (sum < error);
            error = sum;
            pixel += p_direction;
        } while (--count);

        pixel += p_destSkip;

        unsigned int sum = rowError + rowFraction;
        row += p_rowStep[sum < rowError ? 0 : 1];
        rowError = sum;
    } while (--p_height);
}

// p_sourceWidth and p_sourceHeight are unused

// FUNCTION: RCRACERS 0x00445016
void __cdecl Stretch8(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth, int p_sourceHeight,
                      int p_fullWidth, int p_fullHeight, unsigned char* p_dest, int p_destSkip, int p_width,
                      int p_height, int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                      int p_flags, int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, p_flags ? -1 : 1, p_parity, 0,
                  g_stretch8CopyRowStep);
}

// FUNCTION: RCRACERS 0x00445195
void __cdecl Stretch8Keyed(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth, int p_sourceHeight,
                           int p_fullWidth, int p_fullHeight, unsigned char* p_dest, int p_destSkip, int p_width,
                           int p_height, int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                           int p_flags, int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, p_flags ? -1 : 1, p_parity, c_keyed,
                  g_stretch8CopyRowStep);
}

extern unsigned char g_colorTranslation[256];
// FUNCTION: RCRACERS 0x004457f4
void __cdecl Stretch8Translated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth, int p_sourceHeight,
                                int p_fullWidth, int p_fullHeight, unsigned char* p_dest, int p_destSkip, int p_width,
                                int p_height, int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                                int p_flags, int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, (p_flags & 1) ? -1 : 1, p_parity,
                  c_translated, g_stretch8RowStep);
}

// FUNCTION: RCRACERS 0x004458ac
void __cdecl Stretch8KeyedTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                     int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                     int p_destSkip, int p_width, int p_height, int p_fullDestWidth,
                                     int p_fullDestHeight, int p_skipLeft, int p_skipTop, int p_flags, int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, (p_flags & 1) ? -1 : 1, p_parity,
                  c_keyed | c_translated, g_stretch8RowStep);
}

// FUNCTION: RCRACERS 0x00445969
void __cdecl Stretch8Empty(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth, int p_sourceHeight,
                           int p_fullWidth, int p_fullHeight, unsigned char* p_dest, int p_destSkip, int p_width,
                           int p_height, int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                           int p_flags, int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, (p_flags & 1) ? -1 : 1, p_parity,
                  c_empty | c_keyed, g_stretch8RowStep);
}

// FUNCTION: RCRACERS 0x00445a25
void __cdecl Stretch8EmptyTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                     int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                     int p_destSkip, int p_width, int p_height, int p_fullDestWidth,
                                     int p_fullDestHeight, int p_skipLeft, int p_skipTop, int p_flags, int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, (p_flags & 1) ? -1 : 1, p_parity,
                  c_empty | c_keyed | c_translated, g_stretch8RowStep);
}

// FUNCTION: RCRACERS 0x00445ae7
void __cdecl Stretch8Stipple(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth, int p_sourceHeight,
                             int p_fullWidth, int p_fullHeight, unsigned char* p_dest, int p_destSkip, int p_width,
                             int p_height, int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                             int p_flags, int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, (p_flags & 1) ? -1 : 1, p_parity, c_stipple,
                  g_stretch8RowStep);
}

// FUNCTION: RCRACERS 0x00445ba7
void __cdecl Stretch8StippleKeyed(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                  int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                  int p_destSkip, int p_width, int p_height, int p_fullDestWidth, int p_fullDestHeight,
                                  int p_skipLeft, int p_skipTop, int p_flags, int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, (p_flags & 1) ? -1 : 1, p_parity,
                  c_stipple | c_keyed, g_stretch8RowStep);
}

// FUNCTION: RCRACERS 0x00445c6c
void __cdecl Stretch8StippleTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                       int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                       int p_destSkip, int p_width, int p_height, int p_fullDestWidth,
                                       int p_fullDestHeight, int p_skipLeft, int p_skipTop, int p_flags, int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, (p_flags & 1) ? -1 : 1, p_parity,
                  c_stipple | c_translated, g_stretch8RowStep);
}

// FUNCTION: RCRACERS 0x00445d32
void __cdecl Stretch8StippleKeyedTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                            int p_sourceHeight, int p_fullWidth, int p_fullHeight,
                                            unsigned char* p_dest, int p_destSkip, int p_width, int p_height,
                                            int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                                            int p_flags, int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, (p_flags & 1) ? -1 : 1, p_parity,
                  c_stipple | c_keyed | c_translated, g_stretch8RowStep);
}

// FUNCTION: RCRACERS 0x00445dfd
void __cdecl Stretch8StippleEmpty(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                  int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                  int p_destSkip, int p_width, int p_height, int p_fullDestWidth, int p_fullDestHeight,
                                  int p_skipLeft, int p_skipTop, int p_flags, int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, (p_flags & 1) ? -1 : 1, p_parity,
                  c_stipple | c_empty | c_keyed, g_stretch8RowStep);
}

// FUNCTION: RCRACERS 0x00445ec7
void __cdecl Stretch8StippleEmptyTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                            int p_sourceHeight, int p_fullWidth, int p_fullHeight,
                                            unsigned char* p_dest, int p_destSkip, int p_width, int p_height,
                                            int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                                            int p_flags, int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, (p_flags & 1) ? -1 : 1, p_parity,
                  c_stipple | c_empty | c_keyed | c_translated, g_stretch8RowStep);
}

// FUNCTION: RCRACERS 0x00445f97
void __cdecl Stretch8Xor(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth, int p_sourceHeight,
                         int p_fullWidth, int p_fullHeight, unsigned char* p_dest, int p_destSkip, int p_width,
                         int p_height, int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                         int p_flags, int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, (p_flags & 1) ? -1 : 1, p_parity,
                  c_xor | c_keyed, g_stretch8RowStep);
}

// FUNCTION: RCRACERS 0x0044604e
void __cdecl Stretch8XorTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                   int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                   int p_destSkip, int p_width, int p_height, int p_fullDestWidth, int p_fullDestHeight,
                                   int p_skipLeft, int p_skipTop, int p_flags, int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, (p_flags & 1) ? -1 : 1, p_parity,
                  c_xor | c_keyed | c_translated, g_stretch8RowStep);
}

// FUNCTION: RCRACERS 0x0044610b
void __cdecl Stretch8XorStipple(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth, int p_sourceHeight,
                                int p_fullWidth, int p_fullHeight, unsigned char* p_dest, int p_destSkip, int p_width,
                                int p_height, int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                                int p_flags, int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, (p_flags & 1) ? -1 : 1, p_parity,
                  c_xor | c_stipple | c_keyed, g_stretch8RowStep);
}

// FUNCTION: RCRACERS 0x004461d0
void __cdecl Stretch8XorStippleTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                          int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                          int p_destSkip, int p_width, int p_height, int p_fullDestWidth,
                                          int p_fullDestHeight, int p_skipLeft, int p_skipTop, int p_flags,
                                          int p_parity)
{
    StretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_width, p_height,
                  p_fullDestWidth, p_fullDestHeight, p_skipLeft, p_skipTop, (p_flags & 1) ? -1 : 1, p_parity,
                  c_xor | c_stipple | c_keyed | c_translated, g_stretch8RowStep);
}
