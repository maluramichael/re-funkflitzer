#ifndef TBFONT_H
#define TBFONT_H

// The whole font resource. The menus only see the part of it declared in menus/widgets.h.

#include <windows.h>

#include "chaos/graph/tbbuffer.h"
#include "chaos/io/tbresource.h"

struct FontGlyph {
    unsigned int m_offset; // into m_bits: bytes, or dwords for a font with one bit per pixel
    short m_left;
    short m_top;
    unsigned short m_width;
    unsigned short m_height;
    unsigned short m_advance;
    unsigned short m_lineHeight;
};

// VTABLE: RCRACERS 0x0046361c
class TBFont : public TBResource {
public:
    TBFont();
    virtual bool Release();

    int GetWidth(const char* p_text, int p_length, unsigned char p_kerning);
    int GetHeight(const char* p_text, int p_length);
    void DrawString(TBBuffer* p_buffer, const char* p_text, int p_x, int p_y, int p_length);
    int GetLineHeight();
    bool Save(const char* p_name);
    bool MakeAlpha();

    static TBPalette s_palette; // the colours the blend table was made for

    unsigned char* m_bits;     // 0x18
    unsigned int m_bitsSize;   // 0x1c
    FontGlyph m_glyphs[256];   // 0x20
    unsigned int m_flags;      // 0x1020, 1 = 65 gray levels, 2 = alpha
    char m_name[0x20];         // 0x1024
};

TBFont* __fastcall LoadFont(const char* p_name);
TBFont* __fastcall CreateFontResource(HFONT p_font, int p_antialias);

#endif
