// Rectangles filled with one colour, routines of the tables g_fill16 and g_fill8 (the XOR routines of the
// 8 bit table are in fill.cpp). All of this is hand written assembly in the original. p_skip leads from the
// end of a line to the start of the next one, in bytes.

// defined in fill.cpp
extern unsigned char g_colorTranslation[256];

// what a routine does with a pixel
enum {
    c_translated = 1, // the colour goes through g_colorTranslation first
    c_empty = 2,      // only where the target is 0
    c_stipple = 4,    // every second pixel as on a chess board, p_parity selects which half
    c_xor = 8
};

template <class Pixel>
static __forceinline void FillPixels(unsigned char* p_dest, int p_skip, int p_width, int p_height, Pixel p_color,
                                     int p_parity, int p_mode)
{
    unsigned char rowParity = (unsigned char) (p_parity & 1) ^ 1;

    if (p_mode & c_translated) {
        p_color = g_colorTranslation[(unsigned char) p_color];
    }

    do {
        rowParity ^= 1;
        unsigned char parity = rowParity;
        int count = p_width;

        do {
            int draw = 1;

            if (p_mode & c_stipple) {
                parity ^= 1;
                draw = !parity;
            }

            if (draw && (!(p_mode & c_empty) || !*(Pixel*) p_dest)) {
                if (p_mode & c_xor) {
                    *(Pixel*) p_dest ^= p_color;
                }
                else {
                    *(Pixel*) p_dest = p_color;
                }
            }

            p_dest += sizeof(Pixel);
        } while (--count);

        p_dest += p_skip;
    } while (--p_height);
}

// FUNCTION: RCRACERS 0x004472d4
void __cdecl FillRect16(unsigned char* p_dest, int p_skip, int p_width, int p_height, unsigned short p_color)
{
    FillPixels(p_dest, p_skip, p_width, p_height, p_color, 0, 0);
}

// FUNCTION: RCRACERS 0x0044732f
void __cdecl FillRectEmpty16(unsigned char* p_dest, int p_skip, int p_width, int p_height, unsigned short p_color)
{
    FillPixels(p_dest, p_skip, p_width, p_height, p_color, 0, c_empty);
}

// FUNCTION: RCRACERS 0x00447367
void __cdecl FillStipple16(unsigned char* p_dest, int p_skip, int p_width, int p_height, unsigned short p_color,
                           unsigned char p_parity)
{
    FillPixels(p_dest, p_skip, p_width, p_height, p_color, p_parity, c_stipple);
}

// FUNCTION: RCRACERS 0x004473ab
void __cdecl FillStippleEmpty16(unsigned char* p_dest, int p_skip, int p_width, int p_height, unsigned short p_color,
                                unsigned char p_parity)
{
    FillPixels(p_dest, p_skip, p_width, p_height, p_color, p_parity, c_stipple | c_empty);
}

// FUNCTION: RCRACERS 0x004473f5
void __cdecl XorRect16(unsigned char* p_dest, int p_skip, int p_width, int p_height, unsigned short p_color)
{
    FillPixels(p_dest, p_skip, p_width, p_height, p_color, 0, c_xor);
}

// FUNCTION: RCRACERS 0x00447427
void __cdecl XorRectEmpty16(unsigned char* p_dest, int p_skip, int p_width, int p_height, unsigned short p_color)
{
    FillPixels(p_dest, p_skip, p_width, p_height, p_color, 0, c_xor | c_empty);
}

// FUNCTION: RCRACERS 0x0044745f
void __cdecl XorStipple16(unsigned char* p_dest, int p_skip, int p_width, int p_height, unsigned short p_color,
                          unsigned char p_parity)
{
    FillPixels(p_dest, p_skip, p_width, p_height, p_color, p_parity, c_xor | c_stipple);
}

// FUNCTION: RCRACERS 0x004474a3
void __cdecl XorStippleEmpty16(unsigned char* p_dest, int p_skip, int p_width, int p_height, unsigned short p_color,
                               unsigned char p_parity)
{
    FillPixels(p_dest, p_skip, p_width, p_height, p_color, p_parity, c_xor | c_stipple | c_empty);
}

// FUNCTION: RCRACERS 0x004474f0
void __cdecl FillRect8(unsigned char* p_dest, int p_skip, int p_width, int p_height, unsigned char p_color)
{
    FillPixels(p_dest, p_skip, p_width, p_height, p_color, 0, 0);
}

// FUNCTION: RCRACERS 0x00447549
void __cdecl FillRect8Translated(unsigned char* p_dest, int p_skip, int p_width, int p_height, unsigned char p_color)
{
    FillPixels(p_dest, p_skip, p_width, p_height, p_color, 0, c_translated);
}

// FUNCTION: RCRACERS 0x0044757d
void __cdecl FillRect8Empty(unsigned char* p_dest, int p_skip, int p_width, int p_height, unsigned char p_color)
{
    FillPixels(p_dest, p_skip, p_width, p_height, p_color, 0, c_empty);
}

// FUNCTION: RCRACERS 0x004475b0
void __cdecl FillRect8EmptyTranslated(unsigned char* p_dest, int p_skip, int p_width, int p_height,
                                      unsigned char p_color)
{
    FillPixels(p_dest, p_skip, p_width, p_height, p_color, 0, c_empty | c_translated);
}

// FUNCTION: RCRACERS 0x004475e9
void __cdecl FillStipple8(unsigned char* p_dest, int p_skip, int p_width, int p_height, unsigned char p_color,
                          unsigned char p_parity)
{
    FillPixels(p_dest, p_skip, p_width, p_height, p_color, p_parity, c_stipple);
}

// FUNCTION: RCRACERS 0x00447629
void __cdecl FillStipple8Translated(unsigned char* p_dest, int p_skip, int p_width, int p_height, unsigned char p_color,
                                    unsigned char p_parity)
{
    FillPixels(p_dest, p_skip, p_width, p_height, p_color, p_parity, c_stipple | c_translated);
}

// FUNCTION: RCRACERS 0x0044766f
void __cdecl FillStipple8Empty(unsigned char* p_dest, int p_skip, int p_width, int p_height, unsigned char p_color,
                               unsigned char p_parity)
{
    FillPixels(p_dest, p_skip, p_width, p_height, p_color, p_parity, c_stipple | c_empty);
}

// FUNCTION: RCRACERS 0x004476b4
void __cdecl FillStipple8EmptyTranslated(unsigned char* p_dest, int p_skip, int p_width, int p_height,
                                         unsigned char p_color, unsigned char p_parity)
{
    FillPixels(p_dest, p_skip, p_width, p_height, p_color, p_parity, c_stipple | c_empty | c_translated);
}
