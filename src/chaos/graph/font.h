#ifndef FONT_H
#define FONT_H

#include "chaos/graph/surface.h"

// header of a font resource, the three pointers are offsets until Load fixes them up
struct FontData {
    char m_unk0x00[0x0c];
    int m_height; // 0x0c
    int m_unk0x10;
    int m_first;             // 0x14, first character in the font
    int m_count;             // 0x18
    int* m_offsets;          // 0x1c, start of each glyph in m_bits
    unsigned char* m_widths; // 0x20, one byte per character
    unsigned char* m_bits;   // 0x24, one bit per pixel
};

class Font {
public:
    bool Load(const char* p_name);
    void Free();
    int GetTextWidth(const unsigned char* p_text);
    int DrawChar(int p_x, int p_y, unsigned char p_char);
    int DrawText(const Point* p_pos, const char* p_text, int p_color);

    FontData* m_data;     // 0x00
    unsigned int m_flags; // 0x04, 1 = bold
};

#endif
