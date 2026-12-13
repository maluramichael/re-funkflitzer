// Copying rectangles to 16 bit surfaces. All of this is hand written assembly in the original and nothing calls
// it. Widths and heights are pixels and at least 1, the skips are bytes from the end of a row to the start of the
// next one. p_mirror reads the source from right to left, p_source is then its rightmost pixel. The stippled
// routines draw every second pixel as on a chess board, p_phase selects which half. Some routines exist twice.
// The names are invented.

// the identity at start, chaos/graph/fill.cpp
extern unsigned char g_colorTranslation[256];

// the step to the next source row of the stretch routines: [0] with carry of the fraction, [1] without
// GLOBAL: RCRACERS 0x0046d034
int g_stretchRowStep[2];

// the source position of a stretched copy, the fractions are 32 bits below the point
struct Stretch {
    unsigned int m_columns;      // whole source pixels for one drawn pixel
    unsigned int m_columnStep;   // and the fraction of one
    unsigned int m_columnStart;  // the fraction at the start of each row
    unsigned int m_rowStep;      // fraction of a source row for one drawn row
    unsigned int m_rowFraction;  // of the current row
};

// p_clipX and p_clipY are the pixels of the scaled picture that are cut off, p_pitch is in pixels
static inline void InitStretch(Stretch* p_stretch, unsigned int p_sourceWidth, unsigned int p_sourceHeight,
                               unsigned int p_scaledWidth, unsigned int p_scaledHeight, unsigned int p_clipX,
                               unsigned int p_clipY, int p_pitch)
{
    unsigned int rows = p_sourceHeight / p_scaledHeight;
    unsigned __int64 rest = p_sourceHeight % p_scaledHeight;

    g_stretchRowStep[0] = rows * p_pitch + p_pitch;
    g_stretchRowStep[1] = rows * p_pitch;
    p_stretch->m_rowStep = (unsigned int) ((rest << 32) / p_scaledHeight);
    p_stretch->m_rowFraction = p_stretch->m_rowStep * p_clipY;

    p_stretch->m_columns = p_sourceWidth / p_scaledWidth;
    rest = p_sourceWidth % p_scaledWidth;
    p_stretch->m_columnStep = (unsigned int) ((rest << 32) / p_scaledWidth);
    p_stretch->m_columnStart = p_stretch->m_columnStep * p_clipX;
}

static inline void NextColumn(const Stretch* p_stretch, const unsigned short*& p_source, unsigned int& p_fraction)
{
    unsigned int previous = p_fraction;

    p_fraction += p_stretch->m_columnStep;
    p_source += p_stretch->m_columns + (p_fraction < previous);
}

static inline void NextRow(Stretch* p_stretch, const unsigned short*& p_row)
{
    unsigned int previous = p_stretch->m_rowFraction;

    p_stretch->m_rowFraction += p_stretch->m_rowStep;
    p_row += g_stretchRowStep[p_stretch->m_rowFraction < previous ? 0 : 1];
}

// FUNCTION: RCRACERS 0x0044176c
void __cdecl CopyRect16(unsigned short* p_dest, const unsigned short* p_source, int p_width, int p_height,
                        int p_sourceSkip, int p_destSkip, int p_mirror)
{
    int step = p_mirror & 1 ? -1 : 1;

    do {
        int count = p_width;

        do {
            *p_dest++ = *p_source;
            p_source += step;
        } while (--count);

        p_source = (const unsigned short*) ((const char*) p_source + p_sourceSkip);
        p_dest = (unsigned short*) ((char*) p_dest + p_destSkip);
    } while (--p_height);
}

// colour 0 of the source is transparent
// FUNCTION: RCRACERS 0x00441838
void __cdecl CopyRectKeyed16(unsigned short* p_dest, const unsigned short* p_source, int p_width, int p_height,
                             int p_sourceSkip, int p_destSkip, int p_mirror)
{
    int step = p_mirror & 1 ? -1 : 1;

    do {
        int count = p_width;

        do {
            unsigned short color = *p_source;

            p_source += step;
            if (color) {
                *p_dest = color;
            }
            p_dest++;
        } while (--count);

        p_source = (const unsigned short*) ((const char*) p_source + p_sourceSkip);
        p_dest = (unsigned short*) ((char*) p_dest + p_destSkip);
    } while (--p_height);
}

// FUNCTION: RCRACERS 0x004418cb
void __cdecl BlitRect16(unsigned short* p_dest, const unsigned short* p_source, int p_width, int p_height,
                        int p_sourceSkip, int p_destSkip, int p_mirror)
{
    p_sourceSkip = (unsigned int) p_sourceSkip >> 1;
    p_destSkip = (unsigned int) p_destSkip >> 1;

    int step = p_mirror & 1 ? -1 : 1;

    do {
        int count = p_width;

        do {
            *p_dest = *p_source;
            p_source += step;
            p_dest++;
        } while (--count);

        p_dest += p_destSkip;
        p_source += p_sourceSkip;
    } while (--p_height);
}

// FUNCTION: RCRACERS 0x0044192c
void __cdecl BlitRectKeyed16(unsigned short* p_dest, const unsigned short* p_source, int p_width, int p_height,
                             int p_sourceSkip, int p_destSkip, int p_mirror)
{
    p_sourceSkip = (unsigned int) p_sourceSkip >> 1;
    p_destSkip = (unsigned int) p_destSkip >> 1;

    int step = p_mirror & 1 ? -1 : 1;

    do {
        int count = p_width;

        do {
            if (*p_source) {
                *p_dest = *p_source;
            }
            p_source += step;
            p_dest++;
        } while (--count);

        p_dest += p_destSkip;
        p_source += p_sourceSkip;
    } while (--p_height);
}

// only where the destination is 0
// FUNCTION: RCRACERS 0x00441993
void __cdecl BlitRectBehind16(unsigned short* p_dest, const unsigned short* p_source, int p_width, int p_height,
                              int p_sourceSkip, int p_destSkip, int p_mirror)
{
    p_sourceSkip = (unsigned int) p_sourceSkip >> 1;
    p_destSkip = (unsigned int) p_destSkip >> 1;

    int step = p_mirror & 1 ? -1 : 1;

    do {
        int count = p_width;

        do {
            if (!*p_dest && *p_source) {
                *p_dest = *p_source;
            }
            p_source += step;
            p_dest++;
        } while (--count);

        p_dest += p_destSkip;
        p_source += p_sourceSkip;
    } while (--p_height);
}

// FUNCTION: RCRACERS 0x00441a05
void __cdecl BlitRectBehind16Copy(unsigned short* p_dest, const unsigned short* p_source, int p_width, int p_height,
                                  int p_sourceSkip, int p_destSkip, int p_mirror)
{
    p_sourceSkip = (unsigned int) p_sourceSkip >> 1;
    p_destSkip = (unsigned int) p_destSkip >> 1;

    int step = p_mirror & 1 ? -1 : 1;

    do {
        int count = p_width;

        do {
            if (!*p_dest && *p_source) {
                *p_dest = *p_source;
            }
            p_source += step;
            p_dest++;
        } while (--count);

        p_dest += p_destSkip;
        p_source += p_sourceSkip;
    } while (--p_height);
}

// FUNCTION: RCRACERS 0x00441a77
void __cdecl StippleRect16(unsigned short* p_dest, const unsigned short* p_source, int p_width, int p_height,
                           int p_sourceSkip, int p_destSkip, int p_mirror, int p_phase)
{
    p_sourceSkip = (unsigned int) p_sourceSkip >> 1;
    p_destSkip = (unsigned int) p_destSkip >> 1;

    int step = p_mirror & 1 ? -1 : 1;
    int row = (p_phase & 1) ^ 1;

    do {
        row ^= 1;

        int skip = row;
        int count = p_width;

        do {
            skip ^= 1;
            if (!skip) {
                *p_dest = *p_source;
            }
            p_source += step;
            p_dest++;
        } while (--count);

        p_dest += p_destSkip;
        p_source += p_sourceSkip;
    } while (--p_height);
}

// FUNCTION: RCRACERS 0x00441af3
void __cdecl StippleRectKeyed16(unsigned short* p_dest, const unsigned short* p_source, int p_width, int p_height,
                                int p_sourceSkip, int p_destSkip, int p_mirror, int p_phase)
{
    p_sourceSkip = (unsigned int) p_sourceSkip >> 1;
    p_destSkip = (unsigned int) p_destSkip >> 1;

    int step = p_mirror & 1 ? -1 : 1;
    int row = (p_phase & 1) ^ 1;

    do {
        row ^= 1;

        int skip = row;
        int count = p_width;

        do {
            skip ^= 1;
            if (!skip && *p_source) {
                *p_dest = *p_source;
            }
            p_source += step;
            p_dest++;
        } while (--count);

        p_dest += p_destSkip;
        p_source += p_sourceSkip;
    } while (--p_height);
}

// FUNCTION: RCRACERS 0x00441b75
void __cdecl StippleRect16Copy(unsigned short* p_dest, const unsigned short* p_source, int p_width, int p_height,
                               int p_sourceSkip, int p_destSkip, int p_mirror, int p_phase)
{
    p_sourceSkip = (unsigned int) p_sourceSkip >> 1;
    p_destSkip = (unsigned int) p_destSkip >> 1;

    int step = p_mirror & 1 ? -1 : 1;
    int row = (p_phase & 1) ^ 1;

    do {
        row ^= 1;

        int skip = row;
        int count = p_width;

        do {
            skip ^= 1;
            if (!skip) {
                *p_dest = *p_source;
            }
            p_source += step;
            p_dest++;
        } while (--count);

        p_dest += p_destSkip;
        p_source += p_sourceSkip;
    } while (--p_height);
}

// FUNCTION: RCRACERS 0x00441bf1
void __cdecl StippleRectKeyed16Copy(unsigned short* p_dest, const unsigned short* p_source, int p_width, int p_height,
                                    int p_sourceSkip, int p_destSkip, int p_mirror, int p_phase)
{
    p_sourceSkip = (unsigned int) p_sourceSkip >> 1;
    p_destSkip = (unsigned int) p_destSkip >> 1;

    int step = p_mirror & 1 ? -1 : 1;
    int row = (p_phase & 1) ^ 1;

    do {
        row ^= 1;

        int skip = row;
        int count = p_width;

        do {
            skip ^= 1;
            if (!skip && *p_source) {
                *p_dest = *p_source;
            }
            p_source += step;
            p_dest++;
        } while (--count);

        p_dest += p_destSkip;
        p_source += p_sourceSkip;
    } while (--p_height);
}

// FUNCTION: RCRACERS 0x00441c73
void __cdecl StippleRectBehind16(unsigned short* p_dest, const unsigned short* p_source, int p_width, int p_height,
                                 int p_sourceSkip, int p_destSkip, int p_mirror, int p_phase)
{
    p_sourceSkip = (unsigned int) p_sourceSkip >> 1;
    p_destSkip = (unsigned int) p_destSkip >> 1;

    int step = p_mirror & 1 ? -1 : 1;
    int row = (p_phase & 1) ^ 1;

    do {
        row ^= 1;

        int skip = row;
        int count = p_width;

        do {
            skip ^= 1;
            if (!skip && !*p_dest && *p_source) {
                *p_dest = *p_source;
            }
            p_source += step;
            p_dest++;
        } while (--count);

        p_dest += p_destSkip;
        p_source += p_sourceSkip;
    } while (--p_height);
}

// FUNCTION: RCRACERS 0x00441d00
void __cdecl StippleRectBehind16Copy(unsigned short* p_dest, const unsigned short* p_source, int p_width, int p_height,
                                     int p_sourceSkip, int p_destSkip, int p_mirror, int p_phase)
{
    p_sourceSkip = (unsigned int) p_sourceSkip >> 1;
    p_destSkip = (unsigned int) p_destSkip >> 1;

    int step = p_mirror & 1 ? -1 : 1;
    int row = (p_phase & 1) ^ 1;

    do {
        row ^= 1;

        int skip = row;
        int count = p_width;

        do {
            skip ^= 1;
            if (!skip && !*p_dest && *p_source) {
                *p_dest = *p_source;
            }
            p_source += step;
            p_dest++;
        } while (--count);

        p_dest += p_destSkip;
        p_source += p_sourceSkip;
    } while (--p_height);
}

// FUNCTION: RCRACERS 0x00441d8d
void __cdecl XorBlitKeyed16(unsigned short* p_dest, const unsigned short* p_source, int p_width, int p_height,
                            int p_sourceSkip, int p_destSkip, int p_mirror)
{
    p_sourceSkip = (unsigned int) p_sourceSkip >> 1;
    p_destSkip = (unsigned int) p_destSkip >> 1;

    int step = p_mirror & 1 ? -1 : 1;

    do {
        int count = p_width;

        do {
            if (*p_source) {
                *p_dest ^= *p_source;
            }
            p_source += step;
            p_dest++;
        } while (--count);

        p_dest += p_destSkip;
        p_source += p_sourceSkip;
    } while (--p_height);
}

// FUNCTION: RCRACERS 0x00441df4
void __cdecl XorBlitKeyed16Copy(unsigned short* p_dest, const unsigned short* p_source, int p_width, int p_height,
                                int p_sourceSkip, int p_destSkip, int p_mirror)
{
    p_sourceSkip = (unsigned int) p_sourceSkip >> 1;
    p_destSkip = (unsigned int) p_destSkip >> 1;

    int step = p_mirror & 1 ? -1 : 1;

    do {
        int count = p_width;

        do {
            if (*p_source) {
                *p_dest ^= *p_source;
            }
            p_source += step;
            p_dest++;
        } while (--count);

        p_dest += p_destSkip;
        p_source += p_sourceSkip;
    } while (--p_height);
}

// FUNCTION: RCRACERS 0x00441e5b
void __cdecl XorStippleRectKeyed16(unsigned short* p_dest, const unsigned short* p_source, int p_width, int p_height,
                                   int p_sourceSkip, int p_destSkip, int p_mirror, int p_phase)
{
    p_sourceSkip = (unsigned int) p_sourceSkip >> 1;
    p_destSkip = (unsigned int) p_destSkip >> 1;

    int step = p_mirror & 1 ? -1 : 1;
    int row = (p_phase & 1) ^ 1;

    do {
        row ^= 1;

        int skip = row;
        int count = p_width;

        do {
            skip ^= 1;
            if (!skip && *p_source) {
                *p_dest ^= *p_source;
            }
            p_source += step;
            p_dest++;
        } while (--count);

        p_dest += p_destSkip;
        p_source += p_sourceSkip;
    } while (--p_height);
}

// FUNCTION: RCRACERS 0x00441edd
void __cdecl XorStippleRectKeyed16Copy(unsigned short* p_dest, const unsigned short* p_source, int p_width,
                                       int p_height, int p_sourceSkip, int p_destSkip, int p_mirror, int p_phase)
{
    p_sourceSkip = (unsigned int) p_sourceSkip >> 1;
    p_destSkip = (unsigned int) p_destSkip >> 1;

    int step = p_mirror & 1 ? -1 : 1;
    int row = (p_phase & 1) ^ 1;

    do {
        row ^= 1;

        int skip = row;
        int count = p_width;

        do {
            skip ^= 1;
            if (!skip && *p_source) {
                *p_dest ^= *p_source;
            }
            p_source += step;
            p_dest++;
        } while (--count);

        p_dest += p_destSkip;
        p_source += p_sourceSkip;
    } while (--p_height);
}

// The stretch routines scale p_sourceWidth x p_sourceHeight to p_scaledWidth x p_scaledHeight and draw p_width x
// p_height pixels of the result. p_sourcePitch is in bytes, p_mirror writes the destination from right to left.

// FUNCTION: RCRACERS 0x00441f5f
void __cdecl StretchRect16(const unsigned short* p_source, int p_sourcePitch, int p_unused0, int p_unused1,
                           unsigned int p_sourceWidth, unsigned int p_sourceHeight, unsigned short* p_dest,
                           int p_destSkip, int p_width, int p_height, unsigned int p_scaledWidth,
                           unsigned int p_scaledHeight, unsigned int p_clipX, unsigned int p_clipY, int p_mirror)
{
    Stretch stretch;

    p_sourcePitch = (unsigned int) p_sourcePitch >> 1;
    p_destSkip = (unsigned int) p_destSkip >> 1;
    InitStretch(&stretch, p_sourceWidth, p_sourceHeight, p_scaledWidth, p_scaledHeight, p_clipX, p_clipY,
                p_sourcePitch);

    int step = p_mirror & 1 ? -1 : 1;

    do {
        const unsigned short* source = p_source;
        unsigned int fraction = stretch.m_columnStart;
        int count = p_width;

        do {
            *p_dest = *source;
            NextColumn(&stretch, source, fraction);
            p_dest += step;
        } while (--count);

        p_dest += p_destSkip;
        NextRow(&stretch, p_source);
    } while (--p_height);
}

// FUNCTION: RCRACERS 0x0044202c
void __cdecl StretchRectKeyed16(const unsigned short* p_source, int p_sourcePitch, int p_unused0, int p_unused1,
                                unsigned int p_sourceWidth, unsigned int p_sourceHeight, unsigned short* p_dest,
                                int p_destSkip, int p_width, int p_height, unsigned int p_scaledWidth,
                                unsigned int p_scaledHeight, unsigned int p_clipX, unsigned int p_clipY, int p_mirror)
{
    Stretch stretch;

    p_sourcePitch = (unsigned int) p_sourcePitch >> 1;
    p_destSkip = (unsigned int) p_destSkip >> 1;
    InitStretch(&stretch, p_sourceWidth, p_sourceHeight, p_scaledWidth, p_scaledHeight, p_clipX, p_clipY,
                p_sourcePitch);

    int step = p_mirror & 1 ? -1 : 1;

    do {
        const unsigned short* source = p_source;
        unsigned int fraction = stretch.m_columnStart;
        int count = p_width;

        do {
            if (*source) {
                *p_dest = *source;
            }
            NextColumn(&stretch, source, fraction);
            p_dest += step;
        } while (--count);

        p_dest += p_destSkip;
        NextRow(&stretch, p_source);
    } while (--p_height);
}

// FUNCTION: RCRACERS 0x004420ff
void __cdecl StretchRectBehind16(const unsigned short* p_source, int p_sourcePitch, int p_unused0, int p_unused1,
                                 unsigned int p_sourceWidth, unsigned int p_sourceHeight, unsigned short* p_dest,
                                 int p_destSkip, int p_width, int p_height, unsigned int p_scaledWidth,
                                 unsigned int p_scaledHeight, unsigned int p_clipX, unsigned int p_clipY, int p_mirror)
{
    Stretch stretch;

    p_sourcePitch = (unsigned int) p_sourcePitch >> 1;
    p_destSkip = (unsigned int) p_destSkip >> 1;
    InitStretch(&stretch, p_sourceWidth, p_sourceHeight, p_scaledWidth, p_scaledHeight, p_clipX, p_clipY,
                p_sourcePitch);

    int step = p_mirror & 1 ? -1 : 1;

    do {
        const unsigned short* source = p_source;
        unsigned int fraction = stretch.m_columnStart;
        int count = p_width;

        do {
            if (!*p_dest && *source) {
                *p_dest = *source;
            }
            NextColumn(&stretch, source, fraction);
            p_dest += step;
        } while (--count);

        p_dest += p_destSkip;
        NextRow(&stretch, p_source);
    } while (--p_height);
}

// FUNCTION: RCRACERS 0x004421dd
void __cdecl StretchStippleRect16(const unsigned short* p_source, int p_sourcePitch, int p_unused0, int p_unused1,
                                  unsigned int p_sourceWidth, unsigned int p_sourceHeight, unsigned short* p_dest,
                                  int p_destSkip, int p_width, int p_height, unsigned int p_scaledWidth,
                                  unsigned int p_scaledHeight, unsigned int p_clipX, unsigned int p_clipY,
                                  int p_mirror, int p_phase)
{
    Stretch stretch;
    int step = p_mirror & 1 ? -1 : 1;
    int row = (p_phase & 1) ^ 1;

    p_sourcePitch = (unsigned int) p_sourcePitch >> 1;
    p_destSkip = (unsigned int) p_destSkip >> 1;
    InitStretch(&stretch, p_sourceWidth, p_sourceHeight, p_scaledWidth, p_scaledHeight, p_clipX, p_clipY,
                p_sourcePitch);

    do {
        row ^= 1;

        int skip = row;
        const unsigned short* source = p_source;
        unsigned int fraction = stretch.m_columnStart;
        int count = p_width;

        do {
            skip ^= 1;
            if (!skip) {
                *p_dest = *source;
            }
            p_dest += step;
            NextColumn(&stretch, source, fraction);
        } while (--count);

        p_dest += p_destSkip;
        NextRow(&stretch, p_source);
    } while (--p_height);
}

// FUNCTION: RCRACERS 0x004422c6
void __cdecl StretchStippleRectKeyed16(const unsigned short* p_source, int p_sourcePitch, int p_unused0,
                                       int p_unused1, unsigned int p_sourceWidth, unsigned int p_sourceHeight,
                                       unsigned short* p_dest, int p_destSkip, int p_width, int p_height,
                                       unsigned int p_scaledWidth, unsigned int p_scaledHeight, unsigned int p_clipX,
                                       unsigned int p_clipY, int p_mirror, int p_phase)
{
    Stretch stretch;
    int step = p_mirror & 1 ? -1 : 1;
    int row = (p_phase & 1) ^ 1;

    p_sourcePitch = (unsigned int) p_sourcePitch >> 1;
    p_destSkip = (unsigned int) p_destSkip >> 1;
    InitStretch(&stretch, p_sourceWidth, p_sourceHeight, p_scaledWidth, p_scaledHeight, p_clipX, p_clipY,
                p_sourcePitch);

    do {
        row ^= 1;

        int skip = row;
        const unsigned short* source = p_source;
        unsigned int fraction = stretch.m_columnStart;
        int count = p_width;

        do {
            skip ^= 1;
            if (!skip && *source) {
                *p_dest = *source;
            }
            p_dest += step;
            NextColumn(&stretch, source, fraction);
        } while (--count);

        p_dest += p_destSkip;
        NextRow(&stretch, p_source);
    } while (--p_height);
}

// FUNCTION: RCRACERS 0x004423b5
void __cdecl StretchStippleRectBehind16(const unsigned short* p_source, int p_sourcePitch, int p_unused0,
                                        int p_unused1, unsigned int p_sourceWidth, unsigned int p_sourceHeight,
                                        unsigned short* p_dest, int p_destSkip, int p_width, int p_height,
                                        unsigned int p_scaledWidth, unsigned int p_scaledHeight, unsigned int p_clipX,
                                        unsigned int p_clipY, int p_mirror, int p_phase)
{
    Stretch stretch;
    int step = p_mirror & 1 ? -1 : 1;
    int row = (p_phase & 1) ^ 1;

    p_sourcePitch = (unsigned int) p_sourcePitch >> 1;
    p_destSkip = (unsigned int) p_destSkip >> 1;
    InitStretch(&stretch, p_sourceWidth, p_sourceHeight, p_scaledWidth, p_scaledHeight, p_clipX, p_clipY,
                p_sourcePitch);

    do {
        row ^= 1;

        int skip = row;
        const unsigned short* source = p_source;
        unsigned int fraction = stretch.m_columnStart;
        int count = p_width;

        do {
            skip ^= 1;
            if (!skip && !*p_dest && *source) {
                *p_dest = *source;
            }
            p_dest += step;
            NextColumn(&stretch, source, fraction);
        } while (--count);

        p_dest += p_destSkip;
        NextRow(&stretch, p_source);
    } while (--p_height);
}

// FUNCTION: RCRACERS 0x004424af
void __cdecl StretchXorRectKeyed16(const unsigned short* p_source, int p_sourcePitch, int p_unused0, int p_unused1,
                                   unsigned int p_sourceWidth, unsigned int p_sourceHeight, unsigned short* p_dest,
                                   int p_destSkip, int p_width, int p_height, unsigned int p_scaledWidth,
                                   unsigned int p_scaledHeight, unsigned int p_clipX, unsigned int p_clipY,
                                   int p_mirror)
{
    Stretch stretch;

    p_sourcePitch = (unsigned int) p_sourcePitch >> 1;
    p_destSkip = (unsigned int) p_destSkip >> 1;
    InitStretch(&stretch, p_sourceWidth, p_sourceHeight, p_scaledWidth, p_scaledHeight, p_clipX, p_clipY,
                p_sourcePitch);

    int step = p_mirror & 1 ? -1 : 1;

    do {
        const unsigned short* source = p_source;
        unsigned int fraction = stretch.m_columnStart;
        int count = p_width;

        do {
            if (*source) {
                *p_dest ^= *source;
            }
            NextColumn(&stretch, source, fraction);
            p_dest += step;
        } while (--count);

        p_dest += p_destSkip;
        NextRow(&stretch, p_source);
    } while (--p_height);
}

// FUNCTION: RCRACERS 0x00442582
void __cdecl StretchXorStippleRectKeyed16(const unsigned short* p_source, int p_sourcePitch, int p_unused0,
                                          int p_unused1, unsigned int p_sourceWidth, unsigned int p_sourceHeight,
                                          unsigned short* p_dest, int p_destSkip, int p_width, int p_height,
                                          unsigned int p_scaledWidth, unsigned int p_scaledHeight,
                                          unsigned int p_clipX, unsigned int p_clipY, int p_mirror, int p_phase)
{
    Stretch stretch;
    int step = p_mirror & 1 ? -1 : 1;
    int row = (p_phase & 1) ^ 1;

    p_sourcePitch = (unsigned int) p_sourcePitch >> 1;
    p_destSkip = (unsigned int) p_destSkip >> 1;
    InitStretch(&stretch, p_sourceWidth, p_sourceHeight, p_scaledWidth, p_scaledHeight, p_clipX, p_clipY,
                p_sourcePitch);

    do {
        row ^= 1;

        int skip = row;
        const unsigned short* source = p_source;
        unsigned int fraction = stretch.m_columnStart;
        int count = p_width;

        do {
            skip ^= 1;
            if (!skip && *source) {
                *p_dest ^= *source;
            }
            p_dest += step;
            NextColumn(&stretch, source, fraction);
        } while (--count);

        p_dest += p_destSkip;
        NextRow(&stretch, p_source);
    } while (--p_height);
}

// The palette routines copy 8 bit pixels through p_palette, which starts on a 512 byte boundary (the original
// puts the pixel into the low byte of its address).

// FUNCTION: RCRACERS 0x00442674
void __cdecl CopyPaletteRect16(unsigned short* p_dest, const unsigned char* p_source, int p_width, int p_height,
                               int p_sourceSkip, int p_destSkip, const unsigned short* p_palette)
{
    do {
        int count = p_width;

        do {
            *p_dest++ = p_palette[*p_source++];
        } while (--count);

        p_source += p_sourceSkip;
        p_dest = (unsigned short*) ((char*) p_dest + p_destSkip);
    } while (--p_height);
}

// FUNCTION: RCRACERS 0x004426f5
void __cdecl MirrorPaletteRect16(unsigned short* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                 int p_sourceSkip, int p_destSkip, const unsigned short* p_palette)
{
    do {
        int count = p_width;

        do {
            *p_dest++ = p_palette[*p_source--];
        } while (--count);

        p_source += p_sourceSkip;
        p_dest = (unsigned short*) ((char*) p_dest + p_destSkip);
    } while (--p_height);
}

// pixel 0 is transparent
// FUNCTION: RCRACERS 0x00442776
void __cdecl CopyPaletteRectKeyed16(unsigned short* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                    int p_sourceSkip, int p_destSkip, const unsigned short* p_palette)
{
    do {
        int count = p_width;

        do {
            unsigned char pixel = *p_source++;

            if (pixel) {
                *p_dest = p_palette[pixel];
            }
            p_dest++;
        } while (--count);

        p_source += p_sourceSkip;
        p_dest = (unsigned short*) ((char*) p_dest + p_destSkip);
    } while (--p_height);
}

// FUNCTION: RCRACERS 0x00442802
void __cdecl MirrorPaletteRectKeyed16(unsigned short* p_dest, const unsigned char* p_source, int p_width,
                                      int p_height, int p_sourceSkip, int p_destSkip, const unsigned short* p_palette)
{
    do {
        int count = p_width;

        do {
            unsigned char pixel = *p_source--;

            if (pixel) {
                *p_dest = p_palette[pixel];
            }
            p_dest++;
        } while (--count);

        p_source += p_sourceSkip;
        p_dest = (unsigned short*) ((char*) p_dest + p_destSkip);
    } while (--p_height);
}

// FUNCTION: RCRACERS 0x0044288e
void __cdecl CopyPaletteRectTranslated16(unsigned short* p_dest, const unsigned char* p_source, int p_width,
                                         int p_height, int p_sourceSkip, int p_destSkip,
                                         const unsigned short* p_palette)
{
    do {
        int count = p_width;

        do {
            *p_dest++ = p_palette[g_colorTranslation[*p_source++]];
        } while (--count);

        p_dest = (unsigned short*) ((char*) p_dest + p_destSkip);
        p_source += p_sourceSkip;
    } while (--p_height);
}

// colour 0 of the result is transparent
// FUNCTION: RCRACERS 0x004428d8
void __cdecl CopyPaletteRectTranslatedKeyed16(unsigned short* p_dest, const unsigned char* p_source, int p_width,
                                              int p_height, int p_sourceSkip, int p_destSkip,
                                              const unsigned short* p_palette)
{
    do {
        int count = p_width;

        do {
            unsigned short color = p_palette[g_colorTranslation[*p_source]];

            if (color) {
                *p_dest = color;
            }
            p_source++;
            p_dest++;
        } while (--count);

        p_dest = (unsigned short*) ((char*) p_dest + p_destSkip);
        p_source += p_sourceSkip;
    } while (--p_height);
}

// only where the destination is 0
// FUNCTION: RCRACERS 0x00442928
void __cdecl CopyPaletteRectBehind16(unsigned short* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                     int p_sourceSkip, int p_destSkip, const unsigned short* p_palette)
{
    do {
        int count = p_width;

        do {
            if (!*p_dest) {
                unsigned short color = p_palette[*p_source];

                if (color) {
                    *p_dest = color;
                }
            }
            p_source++;
            p_dest++;
        } while (--count);

        p_dest = (unsigned short*) ((char*) p_dest + p_destSkip);
        p_source += p_sourceSkip;
    } while (--p_height);
}
