// The buffer behind a window (TBWinBuffer), the clean up of the buffers left at exit and the palette
// of the windows.
// NO-EH

#define TBWINBUFFER_OWNER    // this file has the vtable of TBWinBuffer
#define TBPALETTE_DESTRUCTOR // for the static palette
#define TBPALETTE_COPY

#include <string.h>
#include <windows.h>

#include "chaos/graph/tbbuffer.h"
#include "chaos/graph/tbpalette.h"
#include "chaos/graph/wing.h"
#include "chaos/gui/editbutton.h"
#include "chaos/input/mouse.h"
#include "shell/gamescreen.h"
#include "shell/menulib.h"

struct WinBuffer;

extern HWND g_window;          // 0x10dbefc
extern WinBuffer* g_winBuffer; // 0x10dbec8, here the first of the ring of all buffers

void __cdecl Trace(const char* p_format, ...);                // 0x4033d0, empty
void* __fastcall AllocMemory(unsigned int p_size, unsigned int p_flags); // 0x440990
void __fastcall FreeMemory(void* p_data);                     // 0x4409b0
void __fastcall ApplyPalette(TBPalette* p_palette, int p_update); // 0x43a680
LOGPALETTE* __fastcall CreateLogPalette(TBPalette* p_palette);    // 0x43a940

// the palette the windows were given last
class AppliedPalette {
public:
    static TBPalette m_palette; // 0x10dbfb0
};

// SYNTHETIC: RCRACERS 0x00439f00
// $E16

// SYNTHETIC: RCRACERS 0x00439f10
// $E12

// SYNTHETIC: RCRACERS 0x00439f20
// $E15

// SYNTHETIC: RCRACERS 0x00439f30
// $E13

// SYNTHETIC: RCRACERS 0x00439f50
// $E21

// SYNTHETIC: RCRACERS 0x00439f60
// $E18

// SYNTHETIC: RCRACERS 0x00439f70
// $E20

// SYNTHETIC: RCRACERS 0x00439f80
// $E19

// the guard byte of the static palette
// GLOBAL: RCRACERS 0x010dbfa8
// $S14

// GLOBAL: RCRACERS 0x010dbfb0
// AppliedPalette::m_palette
TBPalette AppliedPalette::m_palette(0, 0);

// deletes the window buffers that are left when the program ends
class TBWinBufferManager {
public:
    TBWinBufferManager() {}

    ~TBWinBufferManager(); // 0x439f90
};

// GLOBAL: RCRACERS 0x010dbfa9
TBWinBufferManager g_winBufferManager;

// FUNCTION: RCRACERS 0x00439f90
TBWinBufferManager::~TBWinBufferManager()
{
    TBBuffer* buffer = (TBBuffer*) g_winBuffer;

    while (buffer) {
        TBBuffer* next = buffer->m_next;
        if (buffer->m_type == 2) {
            Trace("TBWinBufferManager : Cleaning up a window buffer (%p) at exit.", buffer);
            delete buffer;
        }
        buffer = next;
        if (buffer == (TBBuffer*) g_winBuffer) {
            break;
        }
    }
}

// FUNCTION: RCRACERS 0x00439fe0
TBWinBuffer::TBWinBuffer(int p_width, int p_height, int p_bitsPerPixel, int p_create)
    : TBBuffer(p_width, p_height, p_bitsPerPixel, 0)
{
    memset(&m_window, 0, sizeof(TBWinBuffer) - sizeof(TBBuffer));
    m_type = 2;

    if (p_create) {
        AllocateImage();
    }
}

// SYNTHETIC: RCRACERS 0x0043a030
// TBWinBuffer::`scalar deleting destructor'

// FUNCTION: RCRACERS 0x0043a050
TBWinBuffer::TBWinBuffer(HWND p_window, int p_bitsPerPixel, int p_create) : TBBuffer(0, 0, 0, 0)
{
    memset(&m_window, 0, sizeof(TBWinBuffer) - sizeof(TBBuffer));
    m_type = 2;

    m_bytesPerPixel = p_bitsPerPixel / 8;
    if (!m_bytesPerPixel) {
        HDC dc = GetDC(p_window);
        if (!dc) {
            Trace("TBWinBuffer : Invalid window handle specified! - %p", p_window);
        } else {
            m_bytesPerPixel = GetDeviceCaps(dc, BITSPIXEL) / 8;
            ReleaseDC(p_window, dc);
        }
    }

    RECT client;
    GetClientRect(p_window, &client);
    int width = client.right - client.left;
    int height = client.bottom - client.top;
    m_height = height;
    m_clip.m_height = height;
    m_width = width;
    m_pitch = (m_bytesPerPixel * width + 3) & ~3;
    m_clip.m_x = 0;
    m_clip.m_height = client.bottom - client.top;
    m_clip.m_y = 0;
    m_clip.m_width = width;
    SetWindow(p_window);

    if (p_create) {
        AllocateImage();
    }
}

// FUNCTION: RCRACERS 0x0043a140
TBWinBuffer::~TBWinBuffer()
{
    ForgetBuffer(this);

    if (m_oldBitmap) {
        SelectObject(m_memoryDC, m_oldBitmap);
    }
    if (m_memoryDC) {
        DeleteDC(m_memoryDC);
    }
    if (m_bitmap) {
        DeleteObject(m_bitmap);
    }
    m_bits = 0;
}

// FUNCTION: RCRACERS 0x0043a190
void TBWinBuffer::AllocateImage()
{
    if (m_bits || !m_width || !m_height || !m_pitch) {
        return;
    }

    m_memoryDC = WinG::m_createDC();
    if (!m_memoryDC) {
        Trace("TBWinBuffer::AllocateImage - Unable to allocate WinG device context");
        return;
    }

    PALETTEENTRY entries[256];
    HDC dc = GetDC(0);
    GetSystemPaletteEntries(dc, 0, 256, entries);
    ReleaseDC(0, dc);

    struct {
        BITMAPINFOHEADER m_header;
        RGBQUAD m_colors[256];
    } info;

    info.m_header.biSize = sizeof(BITMAPINFOHEADER);
    info.m_header.biWidth = m_width;
    info.m_header.biHeight = -m_height;
    info.m_header.biPlanes = 1;
    info.m_header.biBitCount = (WORD) (m_bytesPerPixel << 3);
    info.m_header.biSizeImage = 0;
    info.m_header.biXPelsPerMeter = 0;
    info.m_header.biYPelsPerMeter = 0;
    info.m_header.biClrUsed = 0;
    info.m_header.biClrImportant = 0;

    switch (m_bytesPerPixel) {
    case 1:
        m_palette = (TBPaletteSearch*) new TBPalette(entries, 0, 256);
        ((SystemPalette*) m_palette)->LoadSystem();
        info.m_header.biCompression = BI_RGB;
        info.m_header.biClrUsed = 256;
        {
            for (int i = 0; i < 256; i++) {
                info.m_colors[i].rgbRed = entries[i].peRed;
                info.m_colors[i].rgbGreen = entries[i].peGreen;
                info.m_colors[i].rgbBlue = entries[i].peBlue;
                info.m_colors[i].rgbReserved = 0;
            }
        }
        break;
    case 2:
        info.m_header.biCompression = BI_BITFIELDS;
        *(DWORD*) &info.m_colors[0] = 0x7c00;
        *(DWORD*) &info.m_colors[1] = 0x3e0;
        *(DWORD*) &info.m_colors[2] = 0x1f;
        break;
    case 3:
        info.m_header.biCompression = BI_RGB;
        break;
    default:
        Trace("TBWinBuffer::AllocateImage : %d bit depth mode not support.", m_bytesPerPixel << 3);
        break;
    }

    HDC memoryDC = m_memoryDC;
    m_bitmap = WinG::m_createBitmap(memoryDC, (BITMAPINFO*) &info, (void**) &m_bits);
    if (!m_bitmap) {
        Trace("TBWinBuffer::AllocateImage - Unable to allocate WinG bitmap");
        DeleteDC(m_memoryDC);
        m_memoryDC = 0;
        return;
    }

    m_oldBitmap = (HBITMAP) SelectObject(m_memoryDC, m_bitmap);
    if (m_bytesPerPixel == 1) {
        WinG::m_setColorTable(m_memoryDC, 0, 256, info.m_colors);
    }
    if (!m_bits) {
        Trace("TBBuffer::AllocateImage : Unable to allocate image for buffer!");
    }
}

// FUNCTION: RCRACERS 0x0043a3a0
void TBWinBuffer::SetWindow(HWND p_window)
{
    m_window = p_window;
}

// FUNCTION: RCRACERS 0x0043a3b0
HWND TBWinBuffer::GetWindow()
{
    return m_window;
}

// FUNCTION: RCRACERS 0x0043a3c0
void TBWinBuffer::Show(const TBRect* p_rect)
{
    TBRect rect = *p_rect;

    if (!m_window || !m_bits) {
        TBBuffer::Show(p_rect);
        return;
    }

    if (rect.m_x < 0) {
        rect.m_width += rect.m_x;
        rect.m_x = 0;
    }
    if (rect.m_x + rect.m_width > m_width) {
        rect.m_width = m_width - rect.m_x;
    }
    if (rect.m_y < 0) {
        rect.m_height += rect.m_y;
        rect.m_y = 0;
    }
    if (rect.m_y + rect.m_height > m_height) {
        rect.m_height = m_height - rect.m_y;
    }
    if (rect.m_width <= 0 || rect.m_height <= 0) {
        return;
    }

    TBRect dest;
    if (!(m_mode & 0x40)) {
        dest = rect;
    } else {
        RECT client;
        GetClientRect(m_window, &client);
        dest.m_x = client.right * rect.m_x / m_width;
        dest.m_y = client.bottom * rect.m_y / m_height;
        dest.m_width = client.right * rect.m_width / m_width;
        dest.m_height = client.bottom * rect.m_height / m_height;
    }
    dest.m_x -= m_originX;
    dest.m_y -= m_originY;

    Lock(1);
    WinG::m_stretchBlt(m_windowDC, dest.m_x, dest.m_y, dest.m_width, dest.m_height, m_memoryDC, rect.m_x, rect.m_y,
                       rect.m_width, rect.m_height);
    Unlock(1);
}

// FUNCTION: RCRACERS 0x0043a520
void TBWinBuffer::Lock(int p_select)
{
    if (p_select && !m_lockCount++ && m_window) {
        m_windowDC = GetDC(m_window);
        m_oldPalette = SelectPalette(m_windowDC, g_palette, FALSE);
    }
}

// FUNCTION: RCRACERS 0x0043a560
void TBWinBuffer::Unlock(int p_select)
{
    if (p_select && !--m_lockCount && m_window) {
        SelectPalette(m_windowDC, m_oldPalette, FALSE);
        ReleaseDC(m_window, m_windowDC);
        m_windowDC = 0;
    }
}

// FUNCTION: RCRACERS 0x0043a5b0
TBWinBuffer* FindWinBuffer(HWND p_window)
{
    TBBuffer* buffer = p_window ? (TBBuffer*) g_winBuffer : 0;

    while (buffer) {
        if (buffer->m_type == 2 && ((TBWinBuffer*) buffer)->m_window == p_window) {
            break;
        }
        buffer = buffer->m_next;
        if (buffer == (TBBuffer*) g_winBuffer) {
            buffer = 0;
        }
    }

    return (TBWinBuffer*) buffer;
}

// FUNCTION: RCRACERS 0x0043a5e0
void TBWinBuffer::Paint(HWND p_window, HDC p_dc)
{
    if (p_window && p_dc && m_window == p_window) {
        HDC windowDC = m_windowDC;
        m_lockCount++;
        m_windowDC = p_dc;
        HPALETTE old = SelectPalette(p_dc, g_palette, FALSE);

        TBRect rect(0, 0, m_width, m_height);
        Show(&rect);

        m_lockCount--;
        m_windowDC = windowDC;
        SelectPalette(p_dc, old, FALSE);
    }
}

// FUNCTION: RCRACERS 0x0043a670
void TBWinBuffer::UpdatePalette(int p_flags)
{
    ApplyPalette(m_palette, p_flags);
}

// gives the palette to Windows and lets the windows of the game show it, p_flags: 1 = black,
// 2 = realize, 4 = redraw, 8 = update the colours. One of them in each round over the windows
// FUNCTION: RCRACERS 0x0043a680
void __fastcall ApplyPalette(TBPalette* p_palette, int p_flags)
{
    if (!p_palette) {
        return;
    }

    bool unchanged = g_palette && ((PaletteData*) p_palette)->IsEqual(&AppliedPalette::m_palette);
    if (!unchanged) {
        LOGPALETTE* logPalette = CreateLogPalette(p_palette);
        if (logPalette) {
            if (g_palette) {
                DeleteObject(g_palette);
            }
            g_palette = CreatePalette(logPalette);
            FreeMemory(logPalette);
            ((PaletteColors*) &AppliedPalette::m_palette)->CopyColors(p_palette);
        }
    } else if (!p_flags) {
        return;
    }

    if (!g_palette) {
        return;
    }
    if (!p_flags) {
        p_flags = 7;
    }

    HDC screen = GetDC(0);
    if (GetDeviceCaps(screen, SIZEPALETTE) != 256) {
        p_flags &= ~0xd;
    }
    ReleaseDC(0, screen);

    while (p_flags) {
        int inChildren = 0;
        HWND window = GetWindow(g_window, GW_HWNDLAST);

        while (window) {
            if (window == g_window || GetParent(window) == g_window || IsChild(g_window, window)) {
                HDC dc = GetDC(window);
                if (p_flags & 1) {
                    RECT client;
                    GetClientRect(window, &client);
                    BitBlt(dc, 0, 0, client.right, client.bottom, 0, 0, 0, BLACKNESS);
                } else if ((p_flags & 2) && g_palette) {
                    SelectPalette(dc, g_palette, FALSE);
                    RealizePalette(dc);
                } else if (p_flags & 4) {
                    RedrawWindow(window, 0, 0, RDW_INVALIDATE | RDW_ERASE | RDW_UPDATENOW | RDW_FRAME);
                } else if (p_flags & 8) {
                    UpdateColors(dc);
                }
                ReleaseDC(window, dc);
            }

            if (window == g_window) {
                window = GetWindow(window, GW_CHILD);
                if (window) {
                    window = GetWindow(window, GW_HWNDLAST);
                }
                inChildren = 1;
            } else {
                window = GetWindow(window, GW_HWNDPREV);
            }

            if (!window && inChildren) {
                window = GetWindow(g_window, GW_HWNDPREV);
                inChildren = 0;
            }
        }

        if (p_flags & 1) {
            p_flags &= ~1;
        } else if (p_flags & 2) {
            p_flags &= ~2;
        } else if (p_flags & 4) {
            p_flags &= ~4;
        } else if (p_flags & 8) {
            p_flags &= ~8;
        } else {
            return;
        }
    }
}

inline void Swap(BYTE& p_a, BYTE& p_b)
{
    BYTE a = p_a;
    BYTE b = p_b;
    p_a = b;
    p_b = a;
}

// FUNCTION: RCRACERS 0x0043a8a0
void TBWinBuffer::SetPalette(TBPalette* p_palette)
{
    if (m_palette && p_palette && !((PaletteData*) m_palette)->IsEqual(p_palette)) {
        ((PaletteColors*) m_palette)->CopyColors(p_palette);

        if (m_bytesPerPixel == 1) {
            LOGPALETTE* logPalette = CreateLogPalette(m_palette);
            if (logPalette) {
                // the entries have red first, the colour table of a bitmap has blue first
                for (int i = 0; i < 256; i++) {
                    PALETTEENTRY& entry = logPalette->palPalEntry[i];
                    Swap(entry.peRed, entry.peBlue);
                    entry.peFlags = 0;
                }
                WinG::m_setColorTable(m_memoryDC, 0, 256, (RGBQUAD*) logPalette->palPalEntry);
                FreeMemory(logPalette);
            }
        }
    }
}

// FUNCTION: RCRACERS 0x0043a920
HDC TBWinBuffer::GetMemoryDC()
{
    return m_memoryDC;
}

// the body is the empty function at 0x43a930 (chaos/io/release.cpp)
void TBWinBuffer::Unk0x20()
{
}

// the last ten colours in front of the system colours must differ from the first ten, Windows would
// otherwise map them onto those
// FUNCTION: RCRACERS 0x0043a940
LOGPALETTE* __fastcall CreateLogPalette(TBPalette* p_palette)
{
    if (!p_palette) {
        return 0;
    }

    LOGPALETTE* logPalette = (LOGPALETTE*) AllocMemory(0x408, 0);
    if (!logPalette) {
        return 0;
    }

    TBPalette palette(p_palette);
    ((SystemPalette*) &palette)->LoadSystem();

    HDC dc = GetDC(0);
    memcpy(logPalette->palPalEntry, GetColors(&palette), 256 * sizeof(PALETTEENTRY));
    logPalette->palVersion = 0x300;
    logPalette->palNumEntries = 256;
    ReleaseDC(0, dc);

    for (int i = 10; i < 246; i++) {
        logPalette->palPalEntry[i].peFlags = PC_NOCOLLAPSE;

        for (int j = 246; j < 256; j++) {
            if (logPalette->palPalEntry[i].peRed == logPalette->palPalEntry[j].peRed && logPalette->palPalEntry[i].peGreen == logPalette->palPalEntry[j].peGreen
                && logPalette->palPalEntry[i].peBlue == logPalette->palPalEntry[j].peBlue) {
                if (logPalette->palPalEntry[i].peRed) {
                    logPalette->palPalEntry[i].peRed--;
                } else if (logPalette->palPalEntry[i].peGreen) {
                    logPalette->palPalEntry[i].peGreen--;
                } else if (logPalette->palPalEntry[i].peBlue) {
                    logPalette->palPalEntry[i].peBlue--;
                }
            }
        }
    }

    return logPalette;
}
