// The fixed colours of the game inside a palette and gamma correction
#include "chaos/graph/palette.h"

#include <math.h>
#include <windows.h>

// the 16 colours of the VGA text mode and black, red green blue
// GLOBAL: RCRACERS 0x00463940
extern const unsigned char g_fixedColors[17][4] = {
    {0x00, 0x00, 0x00}, {0x00, 0x00, 0xa8}, {0x00, 0xa8, 0x00}, {0x00, 0xa8, 0xa8}, {0xa8, 0x00, 0x00},
    {0xa8, 0x00, 0xa8}, {0xa8, 0x55, 0xa8}, {0xa8, 0xa8, 0xa8}, {0x55, 0x55, 0x55}, {0x55, 0x55, 0xff},
    {0x00, 0xff, 0x00}, {0x55, 0xff, 0xff}, {0xff, 0x55, 0x55}, {0xff, 0x55, 0xff}, {0xff, 0x00, 0x00},
    {0xff, 0xff, 0x00}, {0xff, 0xff, 0xff},
};

// where those colours are in the current palette
// GLOBAL: RCRACERS 0x0046df58
int g_fixedColorIndex[17] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 0};

// FUNCTION: RCRACERS 0x0044f070
void FindFixedColors(const PALETTEENTRY* p_palette)
{
    if (p_palette) {
        for (int i = 0; i <= 16; i++) {
            g_fixedColorIndex[i] = FindColor(p_palette, g_fixedColors[i]);
        }
    }
}

// FUNCTION: RCRACERS 0x0044f0a0
void ApplyGamma(PALETTEENTRY* p_palette, int p_first, double p_gamma, int p_last)
{
    if (p_palette && p_gamma > 0.0 && p_gamma != 1.0) {
        double exponent = 1.0 / p_gamma;
        PALETTEENTRY* entry = p_palette + p_first;

        for (int i = p_first; i <= p_last; i++) {
            entry->peRed = GammaValue(entry->peRed, exponent);
            entry->peGreen = GammaValue(entry->peGreen, exponent);
            entry->peBlue = GammaValue(entry->peBlue, exponent);
            entry++;
        }
    }
}

// FUNCTION: RCRACERS 0x0044f140
int GammaValue(unsigned char p_value, double p_exponent)
{
    int value = (int) (pow(p_value * (1.0 / 255.0), p_exponent) * 255.0 + 0.5);

    if (value >= 255) {
        return 255;
    }

    return value <= 0 ? 0 : value;
}
