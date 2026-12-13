// what the camera of a track needs to draw
#include "chaos/graph/palette.h"
#include "sim/track.h"

#include <windows.h>

// FUNCTION: RCRACERS 0x00410200
int FindTrackColor(int p_color)
{
    unsigned char rgb[4] = {GetRValue(p_color), GetGValue(p_color), GetBValue(p_color), 0};

    return FindColor((const PALETTEENTRY*) g_track.m_palette, rgb);
}
