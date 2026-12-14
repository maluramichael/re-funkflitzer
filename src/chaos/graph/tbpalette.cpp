// The colour table of the library (TBPalette).
// NO-EH

#define TBPALETTE_COPY // the copy constructor, only this file and winbuffer.cpp use it

#include <string.h>
#include <windows.h>

#include "chaos/graph/tbbuffer.h"
#include "chaos/graph/tbpalette.h"
#include "chaos/io/bfile.h"
#include "chaos/misc/error.h"
#include "shell/gamescreen.h"
#include "shell/menulib.h"

void __cdecl Trace(const char* p_format, ...); // 0x4033d0, empty

// the colour of GetSysColor has the layout of a palette entry
inline bool IsColor(const PALETTEENTRY& p_entry, const COLORREF& p_color)
{
    const PALETTEENTRY* color = (const PALETTEENTRY*) &p_color;

    return p_entry.peRed == color->peRed && p_entry.peGreen == color->peGreen && p_entry.peBlue == color->peBlue;
}

// FUNCTION: RCRACERS 0x00439960
TBPalette::TBPalette(const char* p_file, bool p_system)
{
    memset(this, 0, sizeof(TBPalette));
    m_handle = ((unsigned int) this + 0x1ff) & ~0x1ff;

    if (p_file) {
        ((PaletteData*) this)->Load(p_file);
    }
    if (p_system) {
        ((SystemPalette*) this)->LoadSystem();
    }
}

// FUNCTION: RCRACERS 0x004399b0
TBPalette::TBPalette(const tagPALETTEENTRY* p_entries, int p_first, int p_count)
{
    memset(this, 0, sizeof(TBPalette));
    m_handle = ((unsigned int) this + 0x1ff) & ~0x1ff;

    if (p_entries) {
        for (int i = p_first; i < p_first + p_count; i++) {
            GetColors(this)[i] = *p_entries++;
        }
        Update();
    }
}

// FUNCTION: RCRACERS 0x00439a10
TBPalette::TBPalette(const TBPalette* p_source)
{
    memset(this, 0, sizeof(TBPalette));
    ((PaletteColors*) this)->CopyColors(p_source);
}

// FUNCTION: RCRACERS 0x00439a40
TBPalette* PaletteColors::CopyColors(const TBPalette* p_source)
{
    memcpy(m_colors, p_source->m_colors, sizeof(m_colors));
    Update();
    return this;
}

// FUNCTION: RCRACERS 0x00439a70
bool PaletteData::Load(const char* p_file)
{
    TBFile file;

    if (file.Open(p_file, "rb")) {
        unsigned int value;
        file.Read(&value, 4);
        if (value == 'FFIR') {
            file.Read(&value, 4);
            if (value) {
                file.Read(&value, 4);
                if (value == ' LAP') {
                    file.Read(&value, 4);
                    if (value == 'atad') {
                        file.Read(&value, 4);
                        if (value) {
                            file.Read(&value, 2);
                            if ((unsigned short) value == 0x300) {
                                file.Read(&value, 2);
                                file.Read(m_colors, (unsigned short) value * 4);
                                Update();
                                return true;
                            }
                        }
                    }
                }
            }
        }

        g_lastError = 2;
        Trace("\"%s\" is not a Microsoft palette file", p_file);
    }

    return false;
}

// FUNCTION: RCRACERS 0x00439bc0
void TBPalette::Update()
{
    if (m_handle) {
        for (int i = 0; i < 256; i++) {
            ((unsigned short*) m_handle)[i] =
                (((m_colors[i * 4] & 0xfff8) << 5 | m_colors[i * 4 + 1] & 0xfff8) << 2) | m_colors[i * 4 + 2] >> 3;
        }
    }
}

// FUNCTION: RCRACERS 0x00439c20
int TBPaletteSearch::FindNearest(const tagPALETTEENTRY* p_color, int p_first, int p_count)
{
    int nearest = 0;
    unsigned int best = 0xffffffff;

    for (int i = p_first; i < p_first + p_count; i++) {
        int red = (p_color->peRed - GetColors(this)[i].peRed) * 0x76 / 100;
        int green = (p_color->peGreen - GetColors(this)[i].peGreen) * 0x4b / 100;
        int blue = (p_color->peBlue - GetColors(this)[i].peBlue) * 0x4b / 100;
        unsigned int distance = blue * blue + green * green + red * red;

        if (distance < best) {
            best = distance;
            nearest = i;
        }
    }

    return nearest;
}

// a colour as it lies in m_colors, the fourth byte does not count
struct PaletteColor {
    unsigned char m_red;
    unsigned char m_green;
    unsigned char m_blue;
    unsigned char m_flags;

    int operator!=(const PaletteColor& p_other) const
    {
        return m_red != p_other.m_red || m_green != p_other.m_green || m_blue != p_other.m_blue;
    }
};

// FUNCTION: RCRACERS 0x00439d30
bool PaletteData::IsEqual(const TBPalette* p_other)
{
    for (int i = 0; i < 256; i++) {
        if (((const PaletteColor*) m_colors)[i] != ((const PaletteColor*) p_other->m_colors)[i]) {
            return false;
        }
    }

    return true;
}

// puts the three greys of the windows into the system colours, if they are not there already
// FUNCTION: RCRACERS 0x00439d90
void SystemPalette::LoadSystem()
{
    HDC dc = GetDC(0);
    GetSystemPaletteEntries(dc, 0, 10, GetColors(this));
    GetSystemPaletteEntries(dc, 0xf6, 10, GetColors(this) + 0xf6);
    ReleaseDC(0, dc);

    COLORREF light = GetSysColor(COLOR_3DLIGHT);
    COLORREF highlight = GetSysColor(COLOR_BTNHIGHLIGHT);
    COLORREF shadow = GetSysColor(COLOR_BTNSHADOW);

    if (!IsColor(GetColors(this)[8], light) && !IsColor(GetColors(this)[8], highlight) && !IsColor(GetColors(this)[8], shadow)) {
        *(COLORREF*) &GetColors(this)[8] = shadow;
    }
    if (!IsColor(GetColors(this)[9], light) && !IsColor(GetColors(this)[9], highlight) && !IsColor(GetColors(this)[9], shadow)) {
        *(COLORREF*) &GetColors(this)[9] = light;
    }
    if (!IsColor(GetColors(this)[0xf6], light) && !IsColor(GetColors(this)[0xf6], highlight) && !IsColor(GetColors(this)[0xf6], shadow)) {
        *(COLORREF*) &GetColors(this)[0xf6] = highlight;
    }
}
