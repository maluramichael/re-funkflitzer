// text with a shadow on the menu pages
#include "menus/widgets.h"

#include <windows.h>

inline TBBuffer* CurrentBuffer()
{
    return (TBBuffer*) g_winBuffer;
}

// FUNCTION: RCRACERS 0x0042fe70
void __fastcall DrawShadowedText(TBFont* p_font, const char* p_text, int p_x, int p_y, int p_color, int p_shadow)
{
    CurrentBuffer()->SetColor(p_shadow);
    p_font->DrawString(CurrentBuffer(), p_text, p_x - 3, p_y + 3, -1);
    CurrentBuffer()->SetColor(p_color);
    p_font->DrawString(CurrentBuffer(), p_text, p_x, p_y, -1);
}

// p_rgb is 0x00bbggrr, the shadow is black
// FUNCTION: RCRACERS 0x0042fee0
void __fastcall DrawRgbText(TBFont* p_font, const char* p_text, int p_x, int p_y, int p_rgb)
{
    PALETTEENTRY color;
    color.peRed = GetRValue(p_rgb);
    color.peGreen = GetGValue(p_rgb);
    color.peBlue = GetBValue(p_rgb);
    color.peFlags = 0;

    PALETTEENTRY black;
    black.peRed = 0;
    black.peGreen = 0;
    black.peBlue = 0;
    black.peFlags = 0;

    TBPaletteSearch* palette = CurrentBuffer()->m_palette;
    int index = palette->FindNearest(&color, 10, 0xec);
    DrawShadowedText(p_font, p_text, p_x, p_y, index, palette->FindNearest(&black, 10, 0xec));
}

// FUNCTION: RCRACERS 0x0042ff70
void __fastcall DrawStyledText(TBFont* p_font, const char* p_text, int p_x, int p_y, int p_style)
{
    int color = 0xf8f8f8;

    switch (p_style) {
    case 1:
        color = 0xfef00e;
        break;
    case 2:
        color = 0xffff;
        break;
    case 3:
        color = 0xff00;
        break;
    case 4:
        color = 0x5555ff;
        break;
    }

    DrawRgbText(p_font, p_text, p_x, p_y, color);
}
