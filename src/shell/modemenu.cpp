// the "Modes" menu with the resolutions of the display
#include "menus/screens.h"

#include "shell/controls.h"
#include "shell/library.h"

#include <ddraw.h>
#include <windows.h>

#define MODE_FIRST_ID 50000
#define MODE_END_ID 50100

extern HWND g_menuBar;
extern int g_unk0x010da960; // the chosen resolution, width in the low, height in the high word

void __fastcall SelectResolution(unsigned int p_id);
HRESULT __stdcall AddDisplayMode(DDSURFACEDESC* p_mode, void* p_menu);

// checks the entry of p_resolution and returns it; without one, 800 x 600 or the first entry
// FUNCTION: RCRACERS 0x0042b490
int __fastcall ApplyResolution(int p_resolution)
{
    HMENU menu = GetMenu(g_menuBar);
    int fallback = 0;
    int found = 0;

    for (int id = MODE_FIRST_ID; id < MODE_END_ID; id++) {
        MENUITEMINFOA info;
        info.cbSize = sizeof(info);
        info.fMask = MIIM_DATA;

        if (GetMenuItemInfoA(menu, id, 0, &info)) {
            if (info.dwItemData == p_resolution) {
                CheckMenuItem(menu, id, MF_CHECKED);
                found = 1;
            } else {
                CheckMenuItem(menu, id, MF_UNCHECKED);

                if (!fallback || ((info.dwItemData & 0xffff) == 800 && (info.dwItemData & 0xffff0000) == 600 << 16)) {
                    fallback = info.dwItemData;
                }
            }
        }
    }

    if (!found && p_resolution) {
        p_resolution = ApplyResolution(fallback);
    }

    return p_resolution;
}

// FUNCTION: RCRACERS 0x0042b560
void InitPalette()
{
    HMENU modes = CreatePopupMenu();
    InsertMenuA(GetMenu(g_menuBar), 4, MF_BYPOSITION | MF_POPUP, (UINT) modes, "&Modes");

    IDirectDraw* draw;

    if (!DirectDrawCreate(0, &draw, 0)) {
        if (draw->SetCooperativeLevel(g_window, DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN)) {
            draw->Release();
            return;
        }

        draw->EnumDisplayModes(0, 0, modes, (LPDDENUMMODESCALLBACK) AddDisplayMode);
        draw->SetCooperativeLevel(g_window, DDSCL_NORMAL);
        draw->Release();
        g_unk0x010da960 = ApplyResolution(g_unk0x010da960);
    }
}

// FUNCTION: RCRACERS 0x0042b600
HRESULT __stdcall AddDisplayMode(DDSURFACEDESC* p_mode, void* p_menu)
{
    int width = p_mode->dwWidth;
    int height = p_mode->dwHeight;

    if (p_mode->ddpfPixelFormat.dwRGBBitCount == 8 &&
        ((width == 640 && height == 480) || (width == 800 && height == 600) || (width == 1024 && height == 768))) {
        int count = GetMenuItemCount((HMENU) p_menu);

        char name[0x50];
        wsprintfA(name, "%d x %d", width, height);
        AppendMenuA((HMENU) p_menu, MF_STRING, count + MODE_FIRST_ID, name);

        MENUITEMINFOA info;
        info.cbSize = sizeof(info);
        info.fMask = MIIM_DATA;
        info.dwItemData = height << 16 | width;
        SetMenuItemInfoA((HMENU) p_menu, count + MODE_FIRST_ID, 0, &info);
    }

    return DDENUMRET_OK;
}

// only acts on ids of resolutions
// FUNCTION: RCRACERS 0x0042b6d0
void __fastcall SelectResolution(unsigned int p_id)
{
    if ((unsigned short) p_id >= MODE_FIRST_ID && (unsigned short) p_id < MODE_END_ID) {
        MENUITEMINFOA info;
        info.cbSize = sizeof(info);
        info.fMask = MIIM_DATA;
        GetMenuItemInfoA(GetMenu(g_menuBar), (unsigned short) p_id, 0, &info);
        g_unk0x010da960 = ApplyResolution(info.dwItemData);
    }
}
