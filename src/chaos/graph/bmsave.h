#ifndef BMSAVE_H
#define BMSAVE_H

#include "chaos/graph/palette.h"

// 8 bit picture with its palette, the rest is not known
struct PaletteImage {
    char m_unk0x00[0x0c];
    const unsigned char* m_bits; // 0x0c
    const TBPalette* m_palette;  // 0x10
    char m_unk0x14[0x1c];
    int m_width;                 // 0x30
    int m_height;                // 0x34
};

void __fastcall SaveBmp(const char* p_path, const PaletteImage* p_image);

#endif
