// 8 bit pictures stretched and turned into 8 bit buffers, routines of the table g_rotateStretch8. All of
// this is hand written assembly in the original. A target line runs down the rows of the source, the next
// target line is taken further right in the source: p_fullHeight source rows cover p_fullLength pixels of a
// target line, p_fullWidth source columns cover p_fullLines lines. p_lines lines of p_length pixels are
// drawn from column p_skipColumns and row p_skipRows on, p_source is already there. A mirrored routine
// writes the target lines from right to left.
#include "chaos/graph/rotate8modes.h"

// from one row of the source to the next: [0] with carry of the fraction, [1] without
// GLOBAL: RCRACERS 0x0046d584
int g_turnedRowStep[2];

static __forceinline void RotateStretchPixels(const unsigned char* p_source, int p_sourcePitch, int p_fullWidth,
                                              int p_fullHeight, unsigned char* p_dest, int p_destSkip, int p_lines,
                                              int p_length, int p_fullLength, int p_fullLines, int p_skipColumns,
                                              int p_skipRows, int p_mirrored, int p_parity, int p_mode)
{
    unsigned char rowParity = (unsigned char) (p_parity & 1) ^ 1;

    int rows = (unsigned int) p_fullHeight / (unsigned int) p_fullLength;
    g_turnedRowStep[1] = rows * p_sourcePitch;
    g_turnedRowStep[0] = g_turnedRowStep[1] + p_sourcePitch;

    unsigned int rest = (unsigned int) p_fullHeight % (unsigned int) p_fullLength;
    unsigned int rowFraction = (unsigned int) (((unsigned __int64) rest << 32) / (unsigned int) p_fullLength);
    unsigned int rowStart = rowFraction * p_skipRows;

    int step = (unsigned int) p_fullWidth / (unsigned int) p_fullLines;
    rest = (unsigned int) p_fullWidth % (unsigned int) p_fullLines;
    unsigned int fraction = (unsigned int) (((unsigned __int64) rest << 32) / (unsigned int) p_fullLines);
    unsigned int columnError = fraction * p_skipColumns;

    const unsigned char* line = p_source;
    int direction = 1;

    if (p_mirrored & 1) {
        direction = -1;
    }

    do {
        const unsigned char* source = line;
        unsigned int error = rowStart;
        int count = p_length;

        rowParity ^= 1;
        unsigned char parity = rowParity;

        do {
            if (p_mode & c_stipple) {
                parity ^= 1;

                if (!parity) {
                    PutPixel(p_dest, source, p_mode);
                }
            }
            else {
                PutPixel(p_dest, source, p_mode);
            }

            unsigned int sum = error + rowFraction;
            source += g_turnedRowStep[sum < error ? 0 : 1];
            error = sum;
            p_dest += direction;
        } while (--count);

        p_dest += p_destSkip;

        unsigned int sum = columnError + fraction;
        line += step + (sum < columnError);
        columnError = sum;
    } while (--p_lines);
}

// FUNCTION: RCRACERS 0x004466e4
void __cdecl RotateStretch8(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth, int p_sourceHeight,
                            int p_fullWidth, int p_fullHeight, unsigned char* p_dest, int p_destSkip, int p_lines,
                            int p_length, int p_fullLength, int p_fullLines, int p_skipColumns, int p_skipRows,
                            int p_mirrored, int p_parity)
{
    RotateStretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_lines, p_length,
                        p_fullLength, p_fullLines, p_skipColumns, p_skipRows, p_mirrored, p_parity, 0);
}

// FUNCTION: RCRACERS 0x00446790
void __cdecl RotateStretch8Keyed(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                 int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                 int p_destSkip, int p_lines, int p_length, int p_fullLength, int p_fullLines,
                                 int p_skipColumns, int p_skipRows, int p_mirrored, int p_parity)
{
    RotateStretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_lines, p_length,
                        p_fullLength, p_fullLines, p_skipColumns, p_skipRows, p_mirrored, p_parity, c_keyed);
}

extern unsigned char g_colorTranslation[256];
// FUNCTION: RCRACERS 0x00446841
void __cdecl RotateStretch8Translated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                      int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                      int p_destSkip, int p_lines, int p_length, int p_fullLength, int p_fullLines,
                                      int p_skipColumns, int p_skipRows, int p_mirrored, int p_parity)
{
    RotateStretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_lines, p_length,
                        p_fullLength, p_fullLines, p_skipColumns, p_skipRows, p_mirrored, p_parity, c_translated);
}

// FUNCTION: RCRACERS 0x004468f3
void __cdecl RotateStretch8KeyedTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                           int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                           int p_destSkip, int p_lines, int p_length, int p_fullLength, int p_fullLines,
                                           int p_skipColumns, int p_skipRows, int p_mirrored, int p_parity)
{
    RotateStretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_lines, p_length,
                        p_fullLength, p_fullLines, p_skipColumns, p_skipRows, p_mirrored, p_parity,
                        c_keyed | c_translated);
}

// FUNCTION: RCRACERS 0x004469aa
void __cdecl RotateStretch8Empty(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                 int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                 int p_destSkip, int p_lines, int p_length, int p_fullLength, int p_fullLines,
                                 int p_skipColumns, int p_skipRows, int p_mirrored, int p_parity)
{
    RotateStretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_lines, p_length,
                        p_fullLength, p_fullLines, p_skipColumns, p_skipRows, p_mirrored, p_parity, c_empty | c_keyed);
}

// FUNCTION: RCRACERS 0x00446a60
void __cdecl RotateStretch8EmptyTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                           int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                           int p_destSkip, int p_lines, int p_length, int p_fullLength, int p_fullLines,
                                           int p_skipColumns, int p_skipRows, int p_mirrored, int p_parity)
{
    RotateStretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_lines, p_length,
                        p_fullLength, p_fullLines, p_skipColumns, p_skipRows, p_mirrored, p_parity,
                        c_empty | c_keyed | c_translated);
}

// FUNCTION: RCRACERS 0x00446b1c
void __cdecl RotateStretch8Stipple(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                   int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                   int p_destSkip, int p_lines, int p_length, int p_fullLength, int p_fullLines,
                                   int p_skipColumns, int p_skipRows, int p_mirrored, int p_parity)
{
    RotateStretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_lines, p_length,
                        p_fullLength, p_fullLines, p_skipColumns, p_skipRows, p_mirrored, p_parity, c_stipple);
}

// FUNCTION: RCRACERS 0x00446bde
void __cdecl RotateStretch8StippleKeyed(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                        int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                        int p_destSkip, int p_lines, int p_length, int p_fullLength, int p_fullLines,
                                        int p_skipColumns, int p_skipRows, int p_mirrored, int p_parity)
{
    RotateStretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_lines, p_length,
                        p_fullLength, p_fullLines, p_skipColumns, p_skipRows, p_mirrored, p_parity,
                        c_stipple | c_keyed);
}

// FUNCTION: RCRACERS 0x00446ca5
void __cdecl RotateStretch8StippleTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                             int p_sourceHeight, int p_fullWidth, int p_fullHeight,
                                             unsigned char* p_dest, int p_destSkip, int p_lines, int p_length,
                                             int p_fullLength, int p_fullLines, int p_skipColumns, int p_skipRows,
                                             int p_mirrored, int p_parity)
{
    RotateStretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_lines, p_length,
                        p_fullLength, p_fullLines, p_skipColumns, p_skipRows, p_mirrored, p_parity,
                        c_stipple | c_translated);
}

// FUNCTION: RCRACERS 0x00446d6d
void __cdecl RotateStretch8StippleKeyedTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                                  int p_sourceHeight, int p_fullWidth, int p_fullHeight,
                                                  unsigned char* p_dest, int p_destSkip, int p_lines, int p_length,
                                                  int p_fullLength, int p_fullLines, int p_skipColumns, int p_skipRows,
                                                  int p_mirrored, int p_parity)
{
    RotateStretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_lines, p_length,
                        p_fullLength, p_fullLines, p_skipColumns, p_skipRows, p_mirrored, p_parity,
                        c_stipple | c_keyed | c_translated);
}

// FUNCTION: RCRACERS 0x00446e3a
void __cdecl RotateStretch8StippleEmpty(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                        int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                        int p_destSkip, int p_lines, int p_length, int p_fullLength, int p_fullLines,
                                        int p_skipColumns, int p_skipRows, int p_mirrored, int p_parity)
{
    RotateStretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_lines, p_length,
                        p_fullLength, p_fullLines, p_skipColumns, p_skipRows, p_mirrored, p_parity,
                        c_stipple | c_empty | c_keyed);
}

// FUNCTION: RCRACERS 0x00446f06
void __cdecl RotateStretch8StippleEmptyTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                                  int p_sourceHeight, int p_fullWidth, int p_fullHeight,
                                                  unsigned char* p_dest, int p_destSkip, int p_lines, int p_length,
                                                  int p_fullLength, int p_fullLines, int p_skipColumns, int p_skipRows,
                                                  int p_mirrored, int p_parity)
{
    RotateStretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_lines, p_length,
                        p_fullLength, p_fullLines, p_skipColumns, p_skipRows, p_mirrored, p_parity,
                        c_stipple | c_empty | c_keyed | c_translated);
}

// FUNCTION: RCRACERS 0x00446fd8
void __cdecl RotateStretch8Xor(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth, int p_sourceHeight,
                               int p_fullWidth, int p_fullHeight, unsigned char* p_dest, int p_destSkip, int p_lines,
                               int p_length, int p_fullLength, int p_fullLines, int p_skipColumns, int p_skipRows,
                               int p_mirrored, int p_parity)
{
    RotateStretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_lines, p_length,
                        p_fullLength, p_fullLines, p_skipColumns, p_skipRows, p_mirrored, p_parity, c_xor | c_keyed);
}

// FUNCTION: RCRACERS 0x00447089
void __cdecl RotateStretch8XorTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                         int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                         int p_destSkip, int p_lines, int p_length, int p_fullLength, int p_fullLines,
                                         int p_skipColumns, int p_skipRows, int p_mirrored, int p_parity)
{
    RotateStretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_lines, p_length,
                        p_fullLength, p_fullLines, p_skipColumns, p_skipRows, p_mirrored, p_parity,
                        c_xor | c_keyed | c_translated);
}

// FUNCTION: RCRACERS 0x00447140
void __cdecl RotateStretch8XorStipple(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                      int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                      int p_destSkip, int p_lines, int p_length, int p_fullLength, int p_fullLines,
                                      int p_skipColumns, int p_skipRows, int p_mirrored, int p_parity)
{
    RotateStretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_lines, p_length,
                        p_fullLength, p_fullLines, p_skipColumns, p_skipRows, p_mirrored, p_parity,
                        c_xor | c_stipple | c_keyed);
}

// FUNCTION: RCRACERS 0x00447207
void __cdecl RotateStretch8XorStippleTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                                int p_sourceHeight, int p_fullWidth, int p_fullHeight,
                                                unsigned char* p_dest, int p_destSkip, int p_lines, int p_length,
                                                int p_fullLength, int p_fullLines, int p_skipColumns, int p_skipRows,
                                                int p_mirrored, int p_parity)
{
    RotateStretchPixels(p_source, p_sourcePitch, p_fullWidth, p_fullHeight, p_dest, p_destSkip, p_lines, p_length,
                        p_fullLength, p_fullLines, p_skipColumns, p_skipRows, p_mirrored, p_parity,
                        c_xor | c_stipple | c_keyed | c_translated);
}
