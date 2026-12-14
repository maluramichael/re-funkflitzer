// the parts of the screen of up to four players and the part of the backdrop each one shows
#include "chaos/graph/palette.h"
#include "chaos/graph/surface.h"
#include "shell/app.h"
#include "sim/dirty.h"
#include "sim/race.h"
#include "sim/sounds.h"
#include "sim/track.h"
#include "sim/view.h"

#include <math.h>
#include <string.h>
#include <windows.h>

extern int g_unk0x010da960; // the chosen resolution, height in the high word, 0 = window
extern int g_swapStatus;    // the two players have changed sides
extern HCURSOR g_cursor;
extern Race g_race;
extern DirtyRect g_dirtyRects[];
extern unsigned short g_backdrop[];
extern unsigned short* g_frame;
extern unsigned char g_backdropPixels[];

// part of the backdrop a view shows
struct ViewScroll {
    int x;
    int y;
};

// size assumed
// GLOBAL: RCRACERS 0x00469734
int g_currentView = -1; // place on screen of the view being drawn, -1 = the whole screen

// GLOBAL: RCRACERS 0x004753b0
ViewScroll g_viewScroll[4];

// GLOBAL: RCRACERS 0x00893ed8
int g_viewCount; // parts the screen is split into

// GLOBAL: RCRACERS 0x00893edc
int g_screenHeight; // of the whole screen while g_screen is one part of it

// GLOBAL: RCRACERS 0x00894524
int g_screenWidth;

// GLOBAL: RCRACERS 0x010d1b28
int g_viewSlots[4]; // place on screen of each view, -1 = not shown

// GLOBAL: RCRACERS 0x010d1b40
unsigned char* g_screenPixels;

// GLOBAL: RCRACERS 0x010d1b48
unsigned char g_viewsOpen;

// GLOBAL: RCRACERS 0x010d1b4c
unsigned int g_backdropSum;

void AssignViews();     // 0x412e30
void CloseMainWindow(); // 0x401870
void SumBackdrop();     // 0x413490

static inline int ClampPercent(int p_value)
{
    return p_value >= 100 ? 100 : p_value <= 0 ? 0 : p_value;
}

// one view over the whole screen, the other three are not drawn
void AssignViews();      // 0x412e30
void CloseMainWindow();  // 0x401870
void SumBackdrop();      // 0x413490
extern unsigned char g_backdropPixels[];

// FUNCTION: RCRACERS 0x00412b90
void ShowSingleView(int p_view)
{
    g_viewCount = 1;
    for (int i = 0; i < 4; i++) {
        g_viewSlots[i] = -1;
    }
    g_viewSlots[p_view] = 0;
}

// volume in percent of a sound at p_position, from its distance to the closest view
// FUNCTION: RCRACERS 0x00412bc0
int GetLoudness(const Vector3& p_position)
{
    LinePoint point;

    if (!g_track.m_camera.ProjectPoint(p_position, &point)) {
        return 0;
    }
    point.x += g_scrollX;
    point.y += g_scrollY;

    int width;
    int height;
    if (g_unk0x010da960) {
        width = g_unk0x010da960 & 0xffff;
        height = g_unk0x010da960 >> 16 & 0xffff;
    } else {
        width = 800;
        height = 600;
    }
    if (g_viewCount > 1) {
        width >>= 1;
        if (g_viewCount > 2) {
            height >>= 1;
        }
    }

    int nearest = 9999;
    for (unsigned int i = 0; i < g_views.m_count; i++) {
        int slot = g_viewSlots[i];

        if (slot != -1) {
            int left = g_viewScroll[slot].x;
            if (point.x >= left && point.x < left + width) {
                int top = g_viewScroll[slot].y;
                if (point.y >= top && point.y < top + height) {
                    Point center;
                    center.x = (width >> 1) + left;
                    center.y = (height >> 1) + top;
                    int dy = point.y - center.y;
                    int dx = point.x - center.x;
                    int distance = (int) sqrt((double) (dx * dx + dy * dy));

                    if (distance < nearest) {
                        nearest = distance;
                    }
                }
            }
        }
    }
    if (nearest == 9999) {
        return 0;
    }

    int reach = (int) sqrt((double) (height * height + width * width)) >> 2;
    if (nearest < reach) {
        return 100;
    }
    return ClampPercent((reach - nearest) * 100 / reach + 100);
}

// the screen of a race
// FUNCTION: RCRACERS 0x00412d60
void OpenViews()
{
    AssignViews();
    CloseMainWindow();
    if (g_unk0x010da960) {
        g_mainWin.SetWallpaper(0, 0);
        SetCursor(0);
        g_screen.Open(1, g_unk0x010da960 & 0xffff, g_unk0x010da960 >> 16 & 0xffff,
                      (tagPALETTEENTRY*) g_track.m_palette);
    } else {
        g_screen.Open(0, 800, 600, (tagPALETTEENTRY*) g_track.m_palette);
    }
    g_screen.m_second.Create(g_screen.m_first.m_width * 2, g_screen.m_first.m_height, g_backdropPitch * 2);
    delete g_frame;
    g_frame = new unsigned short[g_screen.m_first.m_width * g_screen.m_first.m_height];
    SumBackdrop();
    ResetDirtyRects();
    g_viewsOpen = 1;
}

// every human player gets a part of the screen
// FUNCTION: RCRACERS 0x00412e30
void AssignViews()
{
    if (g_race.m_mode == 4) {
        ShowSingleView(0);
        return;
    }

    unsigned int count = g_views.m_count;
    g_viewCount = 0;
    for (unsigned int i = 0; i < 4; i++) {
        if (i < count && !g_views.m_views[i].IsComputer()) {
            g_viewSlots[i] = g_viewCount++;
        } else {
            g_viewSlots[i] = -1;
        }
    }
    if (g_viewCount == 0) {
        for (unsigned int i = 0; i < count; i++) {
            g_viewSlots[i] = g_viewCount++;
        }
    }
    if (g_viewCount == 3 && count == 4) {
        g_viewCount = 0;
        for (int i = 0; i < 4; i++) {
            g_viewSlots[i] = g_viewCount++;
        }
    }
}

// FUNCTION: RCRACERS 0x00412ee0
void CloseViews()
{
    g_screen.Close();
    SetCursor(g_cursor);
    delete g_frame;
    g_frame = 0;
    g_viewsOpen = 0;
}

inline void SetScroll(const ViewScroll& p_scroll)
{
    g_scrollX = p_scroll.x;
    g_scrollY = p_scroll.y;
}

// makes g_screen the part of one view, false if that view is not shown
// FUNCTION: RCRACERS 0x00412f20
bool SelectView(unsigned int p_view)
{
    g_currentView = g_viewSlots[p_view];
    if (g_currentView == -1) {
        return false;
    }
    SetScroll(g_viewScroll[g_currentView]);

    g_screenPixels = g_screen.m_first.m_pixels;
    g_screenWidth = g_screen.m_first.m_width;
    g_screenHeight = g_screen.m_first.m_height;

    switch (g_viewCount) {
    case 2:
        if ((g_currentView == 0) == (g_swapStatus != 0)) {
            g_screen.m_first.m_pixels += g_screenWidth / 2 + g_screen.m_first.m_lines[0];
        }
        g_screen.SetSize(g_screenWidth / 2, g_screenHeight);
        break;
    case 3:
    case 4:
        switch (g_currentView) {
        case 0:
            g_screen.m_first.m_pixels += g_screenWidth / 2 + g_screen.m_first.m_lines[0];
            break;
        case 1:
            g_screen.m_first.m_pixels += g_screen.m_first.m_lines[0];
            break;
        case 2:
            g_screen.m_first.m_pixels += g_screen.m_first.m_lines[g_screenHeight / 2];
            break;
        case 3:
            g_screen.m_first.m_pixels += g_screen.m_first.m_lines[g_screenHeight / 2] + g_screenWidth / 2;
            break;
        }
        g_screen.SetSize(g_screenWidth / 2, g_screenHeight / 2);
        break;
    }
    ResetDirtyRects();
    return true;
}

// keeps what was drawn over the backdrop; after the last view the whole screen gets its borders
// FUNCTION: RCRACERS 0x00413090
void FinishView()
{
    if (g_dirtyCount) {
        for (int i = 0; i < g_dirtyCount; i++) {
            const DirtyRect& rect = g_dirtyRects[i];
            unsigned short* source = g_frame + rect.min.y * g_screen.m_first.m_width + rect.min.x;
            unsigned short* dest =
                g_backdrop + (rect.min.y + g_scrollY) * g_backdropPitch + rect.min.x + g_scrollX;
            int width = rect.max.x - rect.min.x + 1;

            for (int rows = rect.max.y - rect.min.y + 1; rows; rows--) {
                memcpy(dest, source, width * 2);
                source += g_screen.m_first.m_width;
                dest += g_backdropPitch;
            }
        }
    }
    ResetDirtyRects();

    if (g_viewCount > 1 && g_currentView == g_viewCount - 1) {
        if (g_viewCount == 3) {
            // the fourth part stays empty
            g_screen.m_first.m_pixels = g_screenPixels;
            g_screen.m_first.m_pixels += g_screen.m_first.m_lines[g_screenHeight / 2] + g_screenWidth / 2;
            g_screen.SetSize(g_screenWidth / 2, g_screenHeight / 2);
            g_screen.Clear(g_fixedColorIndex[0]);
        }
        g_screen.m_first.m_pixels = g_screenPixels;
        g_screen.SetSize(g_screenWidth, g_screenHeight);
        g_screen.m_second.m_pixels = 0;

        if (g_viewCount > 2) {
            int x = g_screen.m_first.m_width >> 1;
            int y = g_screen.m_first.m_height >> 1;

            g_screen.DrawLine(x - 2, 0, x - 2, g_screen.m_first.m_height - 1, g_fixedColorIndex[16]);
            g_screen.DrawLine(x - 1, 0, x - 1, g_screen.m_first.m_height - 1, g_fixedColorIndex[7]);
            g_screen.DrawLine(x, 0, x, g_screen.m_first.m_height - 1, g_fixedColorIndex[8]);
            g_screen.DrawLine(x + 1, 0, x + 1, g_screen.m_first.m_height - 1, g_fixedColorIndex[0]);
            g_screen.DrawLine(0, y - 2, g_screen.m_first.m_width - 1, y - 2, g_fixedColorIndex[16]);
            g_screen.DrawLine(0, y - 1, g_screen.m_first.m_width - 1, y - 1, g_fixedColorIndex[7]);
            g_screen.DrawLine(0, y, g_screen.m_first.m_width - 1, y, g_fixedColorIndex[8]);
            g_screen.DrawLine(0, y + 1, g_screen.m_first.m_width - 1, y + 1, g_fixedColorIndex[0]);
        } else {
            int x = g_screen.m_first.m_width >> 1;
            g_screen.DrawLine(x - 2, 0, x - 2, g_screen.m_first.m_height - 1, g_fixedColorIndex[16]);
            g_screen.DrawLine(x - 1, 0, x - 1, g_screen.m_first.m_height - 1, g_fixedColorIndex[7]);
            g_screen.DrawLine(x, 0, x, g_screen.m_first.m_height - 1, g_fixedColorIndex[8]);
            g_screen.DrawLine(x + 1, 0, x + 1, g_screen.m_first.m_height - 1, g_fixedColorIndex[0]);
        }
    } else {
        g_screen.m_first.m_pixels = g_screenPixels;
        g_screen.SetSize(g_screenWidth, g_screenHeight);
        g_screen.m_second.m_pixels = 0;
    }
    g_currentView = -1;
}

// FUNCTION: RCRACERS 0x004133f0
void SetBackdropSize(int p_width, int p_height)
{
    g_backdropPitch = p_width;
    g_backdropHeight = p_height;
    g_scrollX = 0;
    g_scrollY = 0;
}

static inline int NotNegative(int p_value)
{
    return p_value < 0 ? 0 : p_value;
}

// moves the current view, not beyond the backdrop
// FUNCTION: RCRACERS 0x00413410
void ScrollTo(const Point* p_position)
{
    g_scrollX = p_position->x;
    g_scrollY = p_position->y;
    g_scrollX = NotNegative(g_scrollX);
    if (g_backdropPitch - g_screen.m_first.m_width < g_scrollX) {
        g_scrollX = g_backdropPitch - g_screen.m_first.m_width;
    }
    g_scrollY = NotNegative(g_scrollY);
    if (g_backdropHeight - g_screen.m_first.m_height < g_scrollY) {
        g_scrollY = g_backdropHeight - g_screen.m_first.m_height;
    }
    if (g_currentView != -1) {
        ViewScroll& scroll = g_viewScroll[g_currentView];
        scroll.x = g_scrollX;
        scroll.y = g_scrollY;
    }
}

// over colours and depths of the backdrop, a check value
// FUNCTION: RCRACERS 0x00413490
void SumBackdrop()
{
    g_backdropSum = 0;
    for (int i = 0; i < g_backdropHeight * g_backdropPitch; i++) {
        g_backdropSum += g_backdrop[i] + g_backdropPixels[i];
    }
}

// the part of the backdrop picture from p_x, p_y, scaled to the whole screen
// FUNCTION: RCRACERS 0x004134e0
void DrawBackdropPart(int p_x, int p_y, int p_width, int p_height)
{
    int width = g_screen.m_first.m_width;
    int height = g_screen.m_first.m_height;
    int stepX = (p_width << 16) / width;
    int y = p_y << 16;
    int stepY = (p_height << 16) / height;
    unsigned char* pixel = g_screen.m_first.m_pixels;

    for (int row = height; row; row--) {
        int x = p_x << 16;

        for (int column = g_screen.m_first.m_width; column; column--) {
            *pixel++ = g_backdropPixels[(y >> 16) * g_backdropPitch + (x >> 16)];
            x += stepX;
        }
        pixel += g_screen.m_first.m_pitch - g_screen.m_first.m_width;

        y += stepY;
    }
}

// the part of the backdrop a view shows, and the depth that belongs to it
// FUNCTION: RCRACERS 0x00413590
void Unk0x00413590()
{
    int offset = g_backdropPitch * g_scrollY + g_scrollX;
    unsigned char* source = g_backdropPixels + offset;
    unsigned char* pixel = g_screen.m_first.m_pixels;

    for (int row = g_screen.m_first.m_height; row; row--) {
        memcpy(pixel, source, g_screen.m_first.m_width);
        source += g_backdropPitch;
        pixel += g_screen.m_first.m_pitch;
    }

    g_screen.m_second.m_pixels = (unsigned char*) (g_backdrop + offset);
}
