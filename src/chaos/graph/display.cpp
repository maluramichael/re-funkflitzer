// The DirectDraw side of the screen surface: mode, page flipping and locking
// NO-EH
#include "chaos/graph/surface.h"
#include "chaos/input/gameinput.h"

#include <string.h>
#include <windows.h>
#include <ddraw.h>

// GLOBAL: RCRACERS 0x010e0270
IDirectDraw* g_directDraw;

// GLOBAL: RCRACERS 0x010e0274
IDirectDrawSurface* g_flipSurface;

// GLOBAL: RCRACERS 0x010e0278
IDirectDrawPalette* g_palette;

// GLOBAL: RCRACERS 0x010e027c
IDirectDrawSurface* g_workSurface;

// GLOBAL: RCRACERS 0x010e0280
IDirectDrawSurface* g_primarySurface;

// GLOBAL: RCRACERS 0x010e0284
unsigned char g_screenOpen;

// GLOBAL: RCRACERS 0x010e0285
unsigned char g_restorable;

inline void ShowBlack(Surface* p_screen)
{
    if (p_screen->Lock()) {
        p_screen->Clear(0);
        p_screen->Unlock();
        p_screen->Flip();
    }
}

// FUNCTION: RCRACERS 0x0044b8a0
bool Surface::IsDirectDraw()
{
    return g_directDraw != 0;
}

// FUNCTION: RCRACERS 0x0044b8b0
void Surface::Close()
{
    Unlock();

    // black on both pages
    if (g_screenOpen) {
        ShowBlack(this);
    }

    if (g_screenOpen) {
        ShowBlack(this);
    }

    if (g_directDraw) {
        if (g_primarySurface) {
            g_primarySurface->Release();
            g_primarySurface = 0;
        }

        if (g_workSurface) {
            g_workSurface->Release();
            g_workSurface = 0;
        }

        if (g_palette) {
            g_palette->Release();
            g_palette = 0;
        }

        g_directDraw->SetCooperativeLevel(g_window, DDSCL_NORMAL);
        SetThreadPriority(GetCurrentProcess(), THREAD_PRIORITY_NORMAL);
        g_directDraw->Release();
        g_directDraw = 0;
    }

    g_screenOpen = 0;
}

// FUNCTION: RCRACERS 0x0044b9a0
bool Surface::Open(unsigned char p_fullscreen, int p_width, int p_height, tagPALETTEENTRY* p_palette)
{
    Close();

    if (!p_fullscreen) {
        Create(p_width, p_height, 0);
        return 1;
    }

    if (DirectDrawCreate(0, &g_directDraw, 0)) {
        Close();
        return 0;
    }

    if (g_directDraw->SetCooperativeLevel(g_window, DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN)) {
        Close();
        return 0;
    }

    SetThreadPriority(GetCurrentProcess(), THREAD_PRIORITY_HIGHEST);

    if (g_directDraw->SetDisplayMode(p_width, p_height, 8)) {
        Close();
        return 0;
    }

    DDSURFACEDESC desc;
    desc.dwSize = sizeof(desc);
    desc.dwFlags = DDSD_CAPS | DDSD_BACKBUFFERCOUNT;
    desc.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE | DDSCAPS_FLIP | DDSCAPS_COMPLEX;
    desc.dwBackBufferCount = 1;

    if (g_directDraw->CreateSurface(&desc, &g_primarySurface, 0)) {
        Close();
        return 0;
    }

    DDSCAPS caps;
    caps.dwCaps = DDSCAPS_BACKBUFFER;

    if (g_primarySurface->GetAttachedSurface(&caps, &g_flipSurface)) {
        Close();
        return 0;
    }

    desc.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH;
    desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
    desc.dwWidth = p_width;
    desc.dwHeight = p_height;

    if (g_directDraw->CreateSurface(&desc, &g_workSurface, 0)) {
        Close();
        return 0;
    }

    if (g_workSurface->GetSurfaceDesc(&desc)) {
        Close();
        return 0;
    }

    Create(p_width, p_height, desc.lPitch);
    ShowBlack(this);

    PALETTEENTRY entries[256];

    if (!p_palette) {
        memset(entries, 0, sizeof(entries));

        for (int red = 0; red < 6; red++) {
            for (int green = 0; green < 6; green++) {
                for (int blue = 0; blue < 6; blue++) {
entries[10 + red * green * blue].peRed = red * 0x33;
entries[10 + red * green * blue].peGreen = green * 0x33;
entries[10 + red * green * blue].peBlue = blue * 0x33;
                }
            }
        }

        entries[255].peRed = 0xff;
        entries[255].peGreen = 0xff;
        entries[255].peBlue = 0xff;
        p_palette = entries;
    }

    if (g_directDraw->CreatePalette(DDPCAPS_8BIT, p_palette, &g_palette, 0)) {
        Close();
        return 0;
    }

    g_primarySurface->SetPalette(g_palette);
    g_screenOpen = 1;
    return 1;
}


// FUNCTION: RCRACERS 0x0044bcb0
bool Surface::Lock()
{
    if (!m_first.m_pixels) {
        if (g_directDraw) {
            DDSURFACEDESC desc;
            desc.dwSize = sizeof(desc);
            HRESULT result;

            while (1) {
                result = g_workSurface->Lock(0, &desc, 0, 0);

                if (!result) {
                    break;
                }

                if (result == DDERR_SURFACELOST) {
                    Restore();
                    goto failed;
                }

                if (result != DDERR_WASSTILLDRAWING) {
                    break;
                }
            }

            if (!result) {
                m_first.m_pixels = (unsigned char*) desc.lpSurface;
            }
            else {
                return 0;
            }
        }
        else {
            m_first.m_pixels = g_winBuffer->m_bits;
        }
    }

    return 1;

failed:
    return 0;
}

// FUNCTION: RCRACERS 0x0044bd30
bool Surface::Restore()
{
    if (g_restorable && !g_primarySurface->Restore() && !g_workSurface->Restore()) {
        if (g_palette) {
            g_primarySurface->SetPalette(g_palette);
        }

        return 1;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x0044bd80
void Surface::Unlock()
{
    if (m_first.m_pixels) {
        if (g_directDraw) {
            g_workSurface->Unlock(0);
        }

        m_first.m_pixels = 0;
    }
}

// FUNCTION: RCRACERS 0x0044bdb0
void Surface::Flip()
{
    if (g_directDraw) {
        RECT rect;
        rect.left = 0;
        rect.top = 0;
        rect.right = m_first.m_width;
        rect.bottom = m_first.m_height;
        HRESULT result;

        while (1) {
            result = g_flipSurface->BltFast(0, 0, g_workSurface, &rect, 0);

            if (!result) {
                break;
            }

            if (result == DDERR_SURFACELOST) {
                Restore();
                break;
            }

            if (result != DDERR_WASSTILLDRAWING) {
                break;
            }
        }

        while (1) {
            result = g_primarySurface->Flip(0, 0);

            if (!result) {
                break;
            }

            if (result == DDERR_SURFACELOST) {
                Restore();
                break;
            }

            if (result != DDERR_WASSTILLDRAWING) {
                break;
            }
        }
    } else {
        if (g_winBuffer->m_updates) {
            g_winBuffer->m_updates->Clear();
        }

        g_winBuffer->Show(0, 0, g_screen.m_first.m_width, g_screen.m_first.m_height, 1);
    }
}

// SYNTHETIC: RCRACERS 0x0044be80
// $E4

// SYNTHETIC: RCRACERS 0x0044be90
// $E1

// SYNTHETIC: RCRACERS 0x0044bea0
// $E3

// SYNTHETIC: RCRACERS 0x0044beb0
// $E2

// GLOBAL: RCRACERS 0x010f4288
Surface g_screen;
