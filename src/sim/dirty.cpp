// DIRTY.CPP: the parts of the race view that were drawn over and have to come back from the backdrop
#include "chaos/common.h"
#include "chaos/graph/surface.h"
#include "sim/dirty.h"

#include <string.h>

#define SOURCE_FILE "c:\\rcracing\\Dev\\sim\\DIRTY.CPP"

// GLOBAL: RCRACERS 0x004753a8
int g_dirtyCount;

// GLOBAL: RCRACERS 0x00893ed0
int g_scrollX;

// GLOBAL: RCRACERS 0x00893ed4
int g_scrollY;

// GLOBAL: RCRACERS 0x00893ee0
DirtyRect g_dirtyRects[100];

// size assumed
// GLOBAL: RCRACERS 0x00894520
int g_backdropHeight;

// GLOBAL: RCRACERS 0x00894528
unsigned short g_backdrop[2048 * 2048];

// GLOBAL: RCRACERS 0x010d1b38
int g_backdropPitch;

// GLOBAL: RCRACERS 0x010d1b44
unsigned short* g_frame;

inline int ClampLow(int p_value)
{
    return p_value <= 0 ? 0 : p_value;
}

inline int ClampCoordinate(int p_value, int p_max)
{
    return p_value >= p_max ? p_max : ClampLow(p_value);
}

// FUNCTION: RCRACERS 0x004133e0
void ResetDirtyRects()
{
    g_dirtyCount = 0;
}

// FUNCTION: RCRACERS 0x00413620
void RestoreDirtyRect(const DirtyRect* p_rect, unsigned char p_unused)
{
    if (p_rect->max.x >= 0 && p_rect->min.x <= g_screen.m_first.m_width - 1 && p_rect->max.y >= 0 &&
        p_rect->min.y <= g_screen.m_first.m_height - 1) {
        DirtyRect rect;
        rect.max = p_rect->max;
        int left = ClampCoordinate(p_rect->min.x, g_screen.m_first.m_width - 1);
        int top = ClampCoordinate(p_rect->min.y, g_screen.m_first.m_height - 1);
        int right = ClampCoordinate(rect.max.x, g_screen.m_first.m_width - 1);
        int bottom = ClampCoordinate(rect.max.y, g_screen.m_first.m_height - 1);

        unsigned short* source = g_backdrop + (g_scrollY + top) * g_backdropPitch + g_scrollX + left;
        unsigned short* dest = g_frame + g_screen.m_first.m_width * top + left;
        int width = right - left + 1;

        for (int rows = bottom - top + 1; rows; rows--) {
            memcpy(dest, source, width * 2);
            source += g_backdropPitch;
            dest += g_screen.m_first.m_width;
        }

        if (g_dirtyCount >= 100) {
            Assert(SOURCE_FILE, 594, "", 1);
        }

        DirtyRect* dirty = &g_dirtyRects[g_dirtyCount++];
        dirty->min.x = left;
        dirty->min.y = top;
        dirty->max.x = right;
        dirty->max.y = bottom;
    }
}

// FUNCTION: RCRACERS 0x004137b0
void UpdateDirtyRect(const DirtyRect* p_rect)
{
    RestoreDirtyRect(p_rect, 1);
}
