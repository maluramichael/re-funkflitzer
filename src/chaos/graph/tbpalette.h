#ifndef TBPALETTE_H
#define TBPALETTE_H

#include <windows.h>

#include "chaos/graph/palette.h"

// more of TBPalette, kept apart from palette.h: declarations there change the code of Track::OnLoading
struct PaletteData : public TBPalette {
    // reads a Microsoft palette file, false if that failed
    bool Load(const char* p_file); // 0x439a70
    // true if the 256 colours are the same
    bool IsEqual(const TBPalette* p_other); // 0x439d30
};

// palette.h calls the two arrays m_entries and m_colors: the first one holds the 16 bit values of
// the colours, aligned to 512 bytes at the address in m_handle, the second one the colours
inline PALETTEENTRY* GetColors(const TBPalette* p_palette)
{
    return (PALETTEENTRY*) p_palette->m_colors;
}

#endif
