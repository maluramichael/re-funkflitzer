// The main window of the program: creation, placement and the window procedures
#define TBPALETTE_DESTRUCTOR // the palettes of Open and SetColorDepth, see chaos/graph/palette.h

#include <windows.h>

#include "chaos/graph/bmtable.h"
#include "chaos/graph/surface.h"
#include "chaos/graph/tbbuffer.h"
#include "chaos/input/gameinput.h"
#include "chaos/sound/device.h"
#include "shell/app.h"
#include "shell/controls.h"
#include "shell/tooltip.h"
#include "shell/windowlib.h"
#include "chaos/sound/redbook.h"
#include "sim/race.h"
#include "util/string.h"
#include "chaos/input/mouse.h"

#define MAX_VALUE(a, b) ((a) > (b) ? (a) : (b))

extern const char* g_iconResource;      // 0x46bebc
extern const char* g_childIconResource; // 0x46bec0
extern int g_fullWindow;                // 0x46fb18
extern int g_unk0x010da960;             // 0x10da960, resolution: width in the low word, height above
extern unsigned char g_restorable;      // 0x10e0285
extern Race g_race;                     // 0x10d1be0

LRESULT CALLBACK ViewWindowProc(HWND p_window, UINT p_message, WPARAM p_wParam, LPARAM p_lParam);
LRESULT CALLBACK FrameWindowProc(HWND p_window, UINT p_message, WPARAM p_wParam, LPARAM p_lParam);

// GLOBAL: RCRACERS 0x00469090
char g_windowTitle[256] = "Default Window Title";

// GLOBAL: RCRACERS 0x004719e0
int g_menuCursorY;

// GLOBAL: RCRACERS 0x00471a44
int g_wasMinimized;

// GLOBAL: RCRACERS 0x00471a48
int g_maximizedBeforeSwitch;

// GLOBAL: RCRACERS 0x00471a50
int g_repaintPending;

// GLOBAL: RCRACERS 0x00471a54
int g_menuCursorX;

// GLOBAL: RCRACERS 0x00471a58
unsigned int g_menuShowTime;

// GLOBAL: RCRACERS 0x00471a5c
int g_idleMouseX;

// GLOBAL: RCRACERS 0x00471a60
int g_idleMouseY;

// GLOBAL: RCRACERS 0x010dbef8
int g_unk0x010dbef8;

// GLOBAL: RCRACERS 0x010dc7b4
int g_unk0x010dc7b4;

// GLOBAL: RCRACERS 0x010dd0a4
int g_unk0x010dd0a4;

// GLOBAL: RCRACERS 0x004719e8
MainWindow g_mainWin;

// SYNTHETIC: RCRACERS 0x0040a210
// $E8

// SYNTHETIC: RCRACERS 0x0040a220
// $E5

// SYNTHETIC: RCRACERS 0x0040a230
// $E7

// SYNTHETIC: RCRACERS 0x0040a240
// $E6

inline void SetToResolution(RECT* p_rect)
{
    if (g_unk0x010da960) {
        p_rect->right = g_unk0x010da960 & 0xffff;
        p_rect->bottom = (g_unk0x010da960 >> 16) & 0xffff;
    } else {
        p_rect->right = 800;
        p_rect->bottom = 600;
    }
}

// the first control on p_buffer
inline TBHotspot* FindBufferControl(TBBuffer* p_buffer)
{
    TBHotspot* control;
    for (control = g_controlList; control; control = control->m_next) {
        if (control->m_surface == p_buffer && control->m_id != 0xfe63) {
            break;
        }
    }
    return control;
}

// FUNCTION: RCRACERS 0x0040a250
MainWindow::MainWindow()
{
    memset(this, 0, sizeof(*this));
    m_menuHidden = 0;
    m_maximized = 1;
    m_stretched = 0;
    m_depth = 8;
    m_flags = 0xf;
    m_mode = 0;
    m_windowStyle = WS_CAPTION | WS_SYSMENU | WS_THICKFRAME | WS_MAXIMIZEBOX;
    m_fixedWidth = 640;
    m_fixedHeight = 480;
    m_minWidth = 10;
    m_minHeight = 10;
}

// FUNCTION: RCRACERS 0x0040a2b0
MainWindow::~MainWindow()
{
    if (g_window) {
        DestroyControl(g_window);
    }
}

// FUNCTION: RCRACERS 0x0040a2f0
void MainWindow::Open(int p_depth)
{
    TBRect bounds;
    Wait(0, 0);
    if (!g_window && !m_window) {
        bounds.m_width = 640;
        bounds.m_height = 480;
        bounds.m_x = (GetSystemMetrics(SM_CXSCREEN) - bounds.m_width) / 2;
        bounds.m_y = (GetSystemMetrics(SM_CYSCREEN) - bounds.m_height) / 2;
        g_tooltipBrush = (HBRUSH) GetStockObject(BLACK_BRUSH);
        g_unk0x010dc7b4 = 0;
        CreateFrameWindow(g_windowTitle, FrameWindowProc, 0xce0000, bounds.m_x, bounds.m_y, bounds.m_width,
                          bounds.m_height);
        ATOM atom = AddAtomA("WinControlClass");
        SetPropA(g_window, (LPCSTR) atom, this);
        DWORD style = m_mode == 1 ? m_fixedStyle : m_windowStyle;
        g_childIconResource = g_iconResource;
        g_tooltipBrush = 0;
        m_window = CreateViewWindow(g_windowTitle, ViewWindowProc, style, bounds.m_x, bounds.m_y, bounds.m_width,
                                    bounds.m_height);
        SetPropA(m_window, (LPCSTR) atom, this);
        m_bounds = bounds;
        GetPlacement(g_window, 0);
        m_maximized = 1;
        m_stretched = 0;
        GetPlacement(m_window, 0);
        EnableMenuItem(GetSystemMenu(m_window, FALSE), SC_CLOSE, MF_GRAYED);
        SetColorDepth(p_depth ? p_depth : m_depth);
        m_buffer->SetPalette(&TBPalette("wallpaper.pal", 0));
        m_buffer->UpdatePalette(0);
        g_unk0x010dc7b4 = 3;
        ShowWindow(g_window, SW_SHOWMAXIMIZED);
        Wait(0, 0);
        SetTimer(g_window, 1, 1000, 0);
    }
}

// FUNCTION: RCRACERS 0x0040a520
int MainWindow::SetColorDepth(int p_depth)
{
    if (m_buffer && m_buffer->m_bytesPerPixel * 8 == p_depth) {
        return 1;
    }
    if (!p_depth && m_buffer) {
        p_depth = m_buffer->m_bytesPerPixel * 8;
    }
    if (p_depth != 8 && p_depth != 16) {
        return 0;
    }
    if (!m_window) {
        m_depth = p_depth;
        return 1;
    }

    if (!m_buffer) {
        m_buffer = new TBWinBuffer(m_window, p_depth, 1);
        m_buffer->SetBackColor(0);
    } else {
        TBPalette palette(0, 0);
        if (m_buffer->m_palette) {
            ((PaletteColors*) &palette)->CopyColors(m_buffer->m_palette);
        }
        TBBuffer* previous = m_buffer;
        m_buffer = new TBWinBuffer(m_bufferWidth, m_bufferHeight, p_depth, 1);
        {
            TBRect area(0, 0, previous->m_width, previous->m_height);
            previous->Blit(&area, m_buffer, &area);
        }
        delete previous;
        if (m_buffer) {
            ((TBWinBuffer*) m_buffer)->SetWindow(m_window);
            m_buffer->SetPalette(&palette);
        }
        MoveControls(previous, m_buffer);
    }

    if (!m_buffer) {
        Trace("Unable to create the main buffer.");
        FatalError();
    }
    m_buffer->Select();
    TBBuffer* buffer = m_buffer;
    buffer->Show(&TBRect(0, 0, buffer->m_width, buffer->m_height));
    m_buffer->SetMode(0x10);
    m_depth = m_buffer->m_bytesPerPixel * 8;
    m_bufferWidth = m_buffer->m_width;
    m_bufferHeight = m_buffer->m_height;

    TBHotspot* control = FindBufferControl(m_buffer);
    if (control) {
        RedrawControls(1, 0, control->m_unk0x28);
    }
    return 1;
}

// FUNCTION: RCRACERS 0x0040a780
void MainWindow::Update(int p_hideMenu)
{
    UpdateMenuBar();
    if (((g_unk0x010dbf50 | g_unk0x010dbf54) & 8) || g_mouseX != g_idleMouseX || g_mouseY != g_idleMouseY) {
        g_idleMouseX = g_mouseX;
        g_idleMouseY = g_mouseY;
        ResetMenuTimeout();
    }

    POINT cursor;
    GetCursorPos(&cursor);
    if (p_hideMenu) {
        cursor.y = 99999;
    }
    int menuHidden = m_menuHidden;
    RECT frame;
    GetWindowRect(g_window, &frame);

    if (!p_hideMenu && !(m_flags & 4)
        && (m_maximized || (!m_mode && GetSystemMetrics(SM_CXSCREEN) <= m_fixedWidth))) {
        m_menuHidden = -1;
        g_menuShowTime = 0;
    } else if (!m_menuHidden && cursor.y < GetSystemMetrics(SM_CYMENU) + GetSystemMetrics(SM_CYCAPTION)
               && (m_maximized || (m_mode && GetSystemMetrics(SM_CXSCREEN) <= m_fixedWidth))) {
        if (!g_menuShowTime) {
            g_menuShowTime = timeGetTime() + 500;
        } else if (g_menuShowTime < timeGetTime()) {
            m_menuHidden = 1;
            g_menuShowTime = 0;
        }
    } else {
        if (m_menuHidden == 1
            && cursor.y > GetSystemMetrics(SM_CYMENU) + GetSystemMetrics(SM_CYCAPTION) + 2) {
            m_menuHidden = 0;
        }
        g_menuShowTime = 0;
    }

    if (m_menuHidden != menuHidden) {
        TBRect rect;
        m_updates++;
        GetPlacement(m_window, (RECT*) &rect);
        MoveWindow(m_window, rect.m_x, rect.m_y, rect.m_width, rect.m_height, FALSE);
        GetPlacement(g_window, (RECT*) &rect);
        MoveWindow(g_window, rect.m_x, rect.m_y, rect.m_width, rect.m_height, FALSE);
        m_updates--;
        InvalidateRect(0, 0, TRUE);
    }

    if (m_menuHidden || g_unk0x010dbf50 || g_unk0x010dbf54 || cursor.x != g_menuCursorX
        || cursor.y != g_menuCursorY) {
        g_menuCursorX = cursor.x;
        g_menuCursorY = cursor.y;
    }
}

// FUNCTION: RCRACERS 0x0040a9b0
void MainWindow::GetPlacement(HWND p_window, RECT* p_rect)
{
    RECT own = {0, 0, 0, 0};
    if (!p_window) {
        return;
    }
    if (!p_rect) {
        p_rect = &own;
    }

    if (!m_mode && g_fullWindow) {
        m_bounds.m_width = GetSystemMetrics(SM_CXSCREEN);
        m_bounds.m_height = GetSystemMetrics(SM_CYSCREEN);
        m_bounds.m_x = 0;
        m_bounds.m_y = 0;
    } else {
        m_bounds.m_width = MAX_VALUE(m_minWidth, m_bounds.m_width);
        m_bounds.m_height = MAX_VALUE(m_minHeight, m_bounds.m_height);
        m_bounds.m_x = MAX_VALUE(GetSystemMetrics(SM_CXFRAME) * 2 - m_bounds.m_width, m_bounds.m_x);
        m_bounds.m_y = MAX_VALUE(GetSystemMetrics(SM_CYFRAME) - GetSystemMetrics(SM_CYCAPTION), m_bounds.m_y);
    }
    m_bounds.m_x -= m_bounds.m_x % 4;

    if (p_window == g_window) {
        *p_rect = *(RECT*) &m_bounds;
        if (!m_maximized && m_mode != 2) {
            if (m_mode) {
                if (GetSystemMetrics(SM_CXSCREEN) <= m_fixedWidth) {
                    p_rect->left = p_rect->top = 0;
                }
                p_rect->right = m_fixedWidth;
                p_rect->bottom = m_fixedHeight;
            }
        } else {
            p_rect->left = 0;
            p_rect->top = 0;
            p_rect->right = GetSystemMetrics(SM_CXSCREEN);
            p_rect->bottom = GetSystemMetrics(SM_CYSCREEN);
        }
        if (p_rect->right < m_minWidth) {
            p_rect->right = m_minWidth;
        }
        if (p_rect->bottom < m_minHeight) {
            p_rect->bottom = m_minHeight;
        }
        p_rect->left -= p_rect->left % 4;
        p_rect->right += p_rect->left;
        p_rect->bottom += p_rect->top;
        LONG style = GetWindowLongA(p_window, GWL_STYLE);
        AdjustWindowRect(p_rect, style, GetMenu(g_window) != 0);
        p_rect->right -= p_rect->left;
        p_rect->bottom -= p_rect->top;
        if (m_menuHidden && GetMenu(g_window)) {
            p_rect->top += GetSystemMetrics(SM_CYMENU) + GetSystemMetrics(SM_CYCAPTION);
        }
    } else if (p_window == m_window) {
        *p_rect = *(RECT*) &m_bounds;
        if (!m_maximized && m_mode != 2) {
            p_rect->left = p_rect->top = 0;
            if (m_mode) {
                p_rect->right = m_fixedWidth;
                p_rect->bottom = m_fixedHeight;
            }
            if (!m_mode) {
                SetToResolution(p_rect);
            }
        } else {
            if (!m_mode) {
                if (GetSystemMetrics(SM_CXSCREEN) <= m_fixedWidth) {
                    p_rect->left = p_rect->top = 0;
                }
                SetToResolution(p_rect);
                if (m_maximized) {
                    p_rect->left = (GetSystemMetrics(SM_CXSCREEN) - p_rect->right) / 2;
                    p_rect->top = (GetSystemMetrics(SM_CYSCREEN) - p_rect->bottom) / 2;
                }
            }
            if (m_mode == 1) {
                if (GetSystemMetrics(SM_CXSCREEN) <= m_fixedWidth) {
                    p_rect->left = p_rect->top = 0;
                }
                p_rect->right = m_fixedWidth;
                p_rect->bottom = m_fixedHeight;
                if (m_maximized) {
                    p_rect->left = (GetSystemMetrics(SM_CXSCREEN) - p_rect->right) / 2;
                    p_rect->top = (GetSystemMetrics(SM_CYSCREEN) - p_rect->bottom) / 2;
                }
            } else if (m_stretched || m_mode == 2) {
                p_rect->left = 0;
                p_rect->top = 0;
                p_rect->right = GetSystemMetrics(SM_CXSCREEN);
                p_rect->bottom = GetSystemMetrics(SM_CYSCREEN);
            }
        }
        if (p_rect->right < m_minWidth) {
            p_rect->right = m_minWidth;
        }
        if (p_rect->bottom < m_minHeight) {
            p_rect->bottom = m_minHeight;
        }
        p_rect->left -= p_rect->left % 4;
        p_rect->right += p_rect->left;
        p_rect->bottom += p_rect->top;
        LONG style = GetWindowLongA(p_window, GWL_STYLE);
        AdjustWindowRect(p_rect, style, FALSE);
        p_rect->right -= p_rect->left;
        p_rect->bottom -= p_rect->top;
        if (m_menuHidden && GetMenu(g_window)) {
            p_rect->top -= GetSystemMetrics(SM_CYMENU) + GetSystemMetrics(SM_CYCAPTION);
        }
    } else {
        GetWindowRect(p_window, p_rect);
    }

    if (p_rect == &own) {
        MoveWindow(p_window, p_rect->left, p_rect->top, p_rect->right, p_rect->bottom, m_menuHidden == 0);
    }
}

// FUNCTION: RCRACERS 0x0040ae00
void MainWindow::SetTitle(const char* p_title)
{
    CopyStringN(g_windowTitle, p_title, 255);
    if (g_window) {
        SetWindowTextA(g_window, g_windowTitle);
    }
    if (m_window) {
        SetWindowTextA(m_window, g_windowTitle);
    }
}

// FUNCTION: RCRACERS 0x0040ae50
int MainWindow::SetWallpaper(const char* p_name, int p_index)
{
    if (!p_name) {
        if (m_wallpaper) {
            delete m_wallpaper;
            m_wallpaper = 0;
        }
        return 1;
    }

    int result = 0;
    LoadedTable* table = (LoadedTable*) LoadBitmapFont(p_name, g_unk0x010dd0a4);
    if (table) {
        TableImage* image = table->GetImage(p_index);
        if (image) {
            if (m_wallpaper) {
                delete m_wallpaper;
            }
            m_wallpaper = new TBWinBuffer(image->m_width, image->m_height, image->m_bytesPerPixel * 8, 1);
            if (m_wallpaper) {
                m_wallpaper->DrawImage(image, 0, 0, 0);
                m_wallpaper->SetPalette(table->m_palette);
                result = 1;
            }
        }
        table->Release();
    }
    return result;
}

// FUNCTION: RCRACERS 0x0040af50
int MainWindow::SetStyle(int p_style)
{
    p_style &= 0x10cf0000;
    int previous = m_fixedStyle;
    m_fixedStyle = p_style;
    if (m_window && m_mode == 1) {
        previous = GetWindowLongA(m_window, GWL_STYLE);
        SetWindowLongA(m_window, GWL_STYLE, (previous & 0xff30ffff) | p_style);
    }
    return previous & 0xcf0000;
}

// FUNCTION: RCRACERS 0x0040afa0
int MainWindow::SetWindowStyle(int p_style)
{
    p_style &= 0x10cf0000;
    int previous = m_windowStyle;
    m_windowStyle = p_style;
    if (m_window && !m_mode) {
        previous = GetWindowLongA(m_window, GWL_STYLE);
        SetWindowLongA(m_window, GWL_STYLE, (previous & 0xff30ffff) | p_style);
    }
    return previous & 0xcf0000;
}

// FUNCTION: RCRACERS 0x0040aff0
int MainWindow::SetFlags(int p_flags)
{
    int previous = m_flags;
    m_flags = p_flags;
    if (p_flags != previous) {
        int mode = m_mode;
        m_mode = !mode;
        m_menuHidden = 0;
        SetMode(mode);
    }
    return previous;
}

// FUNCTION: RCRACERS 0x0040b020
void MainWindow::SetMode(int p_mode)
{
    if (p_mode != m_mode) {
        m_mode = p_mode;
        if (p_mode == 1) {
            SetStyle(m_fixedStyle);
        } else {
            SetWindowStyle(m_windowStyle);
        }

        RECT rect = {0, 0, 0, 0};
        GetPlacement(m_window, &rect);
        MoveWindow(m_window, rect.left, rect.top, rect.right, rect.bottom, FALSE);
        GetPlacement(g_window, &rect);
        MoveWindow(g_window, rect.left, rect.top, rect.right, rect.bottom, TRUE);
        if (m_maximized) {
            InvalidateRect(0, 0, TRUE);
        } else {
            UpdateWindow(g_window);
            UpdateWindow(m_window);
        }

        if (m_flags & 8) {
            HMENU menu = GetMenu(g_window);
            for (int i = 0; i < 20; i++) {
                EnableMenuItem(menu, i, (p_mode == 2 ? MF_GRAYED : MF_ENABLED) | MF_BYPOSITION);
            }
            DrawMenuBar(g_window);
        }
    }
}

// FUNCTION: RCRACERS 0x0040b140
int MainWindow::SetFixedSize(int p_width, int p_height)
{
    if (m_fixedWidth != p_width || m_fixedHeight != p_height) {
        m_fixedWidth = p_width;
        m_fixedHeight = p_height;
        if (m_mode == 1) {
            ShowWindow(m_window, SW_HIDE);
            UpdateWindow(g_window);
            m_mode = !m_mode;
            SetMode(1);
            return 1;
        }
    }
    return 0;
}

// FUNCTION: RCRACERS 0x0040b1b0
LRESULT CALLBACK ViewWindowProc(HWND p_window, UINT p_message, WPARAM p_wParam, LPARAM p_lParam)
{
    ATOM atom = FindAtomA("WinControlClass");
    MainWindow* window = (MainWindow*) GetPropA(p_window, (LPCSTR) atom);
    if (window) {
        return window->OnViewMessage(p_window, p_message, p_wParam, p_lParam);
    }
    return LibraryWindowProc(p_window, p_message, p_wParam, p_lParam);
}

// FUNCTION: RCRACERS 0x0040b210
LRESULT MainWindow::OnViewMessage(HWND p_window, UINT p_message, WPARAM p_wParam, LPARAM p_lParam)
{
    switch (p_message) {
    case WM_CLOSE:
        if (g_race.IsRunning()) {
            g_race.Abort();
            return 0;
        }
        if (g_controlList) {
            TBHotspot* control = FindBufferControl(m_buffer);
            if (control && control->m_onRelease) {
                control->m_onRelease(-1, 0);
            }
        }
        return 0;
    case WM_DESTROY:
        if (m_buffer) {
            delete m_buffer;
            m_buffer = 0;
            m_window = 0;
        }
        break;
    case WM_GETMINMAXINFO:
        return FrameWindowProc(p_window, p_message, p_wParam, p_lParam);
    case WM_WINDOWPOSCHANGING:
        DefWindowProcA(p_window, p_message, p_wParam, p_lParam);
        if (!m_unk0x2c) {
            WINDOWPOS* position = (WINDOWPOS*) p_lParam;
            if (m_mode == 2 && position->cx && position->cy) {
                GetPlacement(p_window, (RECT*) &position->x);
                return 0;
            }
            if (m_maximized && (!m_stretched || m_mode) && position->cx && position->cy) {
                if (m_menuHidden != 1 && !m_updates) {
                    // the four values of a RECT, m_width and m_height are right and bottom here
                    TBRect rect(0, 0, 0, 0);
                    AdjustWindowRect((RECT*) &rect, GetWindowLongA(p_window, GWL_STYLE), GetMenu(p_window) != 0);
                    if (m_menuHidden && GetMenu(g_window)) {
                        rect.m_y = rect.m_y - GetSystemMetrics(SM_CYMENU) - GetSystemMetrics(SM_CYCAPTION);
                        rect.m_height = rect.m_height - GetSystemMetrics(SM_CYMENU) - GetSystemMetrics(SM_CYCAPTION);
                    }
                    int fixedFrame = GetSystemMetrics(SM_CXSCREEN) > m_fixedWidth && m_mode == 1
                        && (m_fixedStyle & WS_CAPTION) && !(m_fixedStyle & WS_DLGFRAME);
                    if (!m_mode || fixedFrame) {
                        m_bounds.m_x = position->x - rect.m_x;
                        m_bounds.m_y = position->y - rect.m_y;
                    }
                    if (!m_mode) {
                        m_bounds.m_width = position->cx - rect.m_width + rect.m_x;
                        m_bounds.m_height = position->cy - rect.m_height + rect.m_y;
                    }
                }
                GetPlacement(p_window, (RECT*) &position->x);
            }
            return 0;
        }
        break;
    case WM_SIZE:
        if (m_window && m_buffer && p_wParam != SIZE_MINIMIZED) {
            int width;
            int height;
            switch (m_mode) {
            default:
                width = LOWORD(p_lParam);
                height = HIWORD(p_lParam);
                break;
            case 2:
                width = GetSystemMetrics(SM_CXSCREEN);
                height = GetSystemMetrics(SM_CYSCREEN);
                break;
            case 1:
                width = m_fixedWidth;
                height = m_fixedHeight;
                break;
            }
            if (width != m_buffer->m_width || height != m_buffer->m_height) {
                m_bufferWidth = width;
                m_bufferHeight = height;
                SetColorDepth(0);
            }
        }
        return 0;
    case WM_NCHITTEST: {
        LRESULT hit = DefWindowProcA(p_window, WM_NCHITTEST, p_wParam, p_lParam);
        if (!(m_flags & 2) && hit == HTCAPTION) {
            hit = 0;
        }
        if (!m_mode && (m_flags & 1)) {
            return hit;
        }
        if (hit == HTSIZE || (hit > HTMAXBUTTON && hit <= HTBORDER)) {
            return 0;
        }
        return hit;
    }
    case WM_SYSCOMMAND: {
        int command = p_wParam & 0xfff0;
        if (!m_unk0x2c) {
            if (command == SC_MAXIMIZE) {
                if (m_maximized && !m_mode) {
                    m_stretched = 1;
                    GetPlacement(p_window, 0);
                }
                return 0;
            }
            if (command == SC_SIZE) {
                return 0;
            }
        }
        break;
    }
    case WM_CHAR:
    case WM_SYSCHAR:
        p_lParam &= 0xbfffffff;
        break;
    case WM_KEYDOWN:
        g_input.PressKey(p_wParam);
        break;
    case WM_KEYUP:
        g_input.ReleaseKey(p_wParam);
        break;
    }
    return LibraryWindowProc(p_window, p_message, p_wParam, p_lParam);
}

// FUNCTION: RCRACERS 0x0040b6a0
LRESULT CALLBACK FrameWindowProc(HWND p_window, UINT p_message, WPARAM p_wParam, LPARAM p_lParam)
{
    ATOM atom = FindAtomA("WinControlClass");
    MainWindow* window = (MainWindow*) GetPropA(p_window, (LPCSTR) atom);
    if (window) {
        return window->OnFrameMessage(p_window, p_message, p_wParam, p_lParam);
    }
    return LibraryFrameProc(p_window, p_message, p_wParam, p_lParam);
}

// GLOBAL: RCRACERS 0x00471a4c
int g_swapButtons = GetSystemMetrics(SM_SWAPBUTTON);

// SYNTHETIC: RCRACERS 0x0040b700
// $E11

// SYNTHETIC: RCRACERS 0x0040b710
// $E10

// The original has one more case here whose code is gone from the binary: only the shape of the
// switch tree shows it. Which messages it named is an assumption (the game runs with a palette).
inline void OnPaletteMessage()
{
}

// FUNCTION: RCRACERS 0x0040b720
LRESULT MainWindow::OnFrameMessage(HWND p_window, UINT p_message, WPARAM p_wParam, LPARAM p_lParam)
{
    switch (p_message) {
    case WM_SETTINGCHANGE:
        g_swapButtons = GetSystemMetrics(SM_SWAPBUTTON);
        break;
    case WM_SETCURSOR:
        // static in surface.h, the original passes the screen
        if (((bool(__fastcall*)(Surface*)) Surface::IsDirectDraw)(&g_screen)) {
            SetCursor(0);
            return 1;
        }
        break;
    case WM_DESTROY:
        KillTimer(p_window, 1);
        if (m_wallpaper) {
            delete m_wallpaper;
            m_wallpaper = 0;
        }
        break;
    case WM_CANCELMODE:
        if (!g_unk0x010dbef8 && !m_unk0x2c) {
            g_unk0x010dbef8 = SetPointer(-3, -1);
            if (g_unk0x010dbef8) {
                SetPointer(0, -1);
            }
        }
        break;
    case WM_ACTIVATEAPP:
        g_restorable = p_wParam == 1 || p_wParam == 2;
        if (!m_unk0x2c) {
            ResetMenuTimeout();
            if (p_wParam) {
                if (PauseSound(-1, -1) && m_window) {
                    char path[280];
                    GetModuleFileNameA(g_instance, path, sizeof(path));
                    CopyString(FindLast(path, '\\'), 0);
                    ChangeDirectory(path);
                    WINDOWPLACEMENT placement;
                    placement.length = sizeof(placement);
                    GetWindowPlacement(p_window, &placement);
                    if (placement.showCmd == SW_SHOWMINIMIZED && m_window) {
                        g_maximizedBeforeSwitch = m_maximized;
                        ShowWindow(g_window, m_maximized ? SW_SHOWMAXIMIZED : SW_SHOWNORMAL);
                        UpdateWindow(m_window);
                    }
                    int pointer = SetPointer(-3, -1);
                    if (pointer != -5) {
                        pointer = 0;
                    }
                    SetPointer(-5, -1);
                    PauseSound(-1, 0);
                    SetPointer(pointer, -1);
                }
            } else {
                StopSoundStreams();
                StopDeviceSound(-1);
                PauseSound(-1, 1);
            }
            g_app.SetActive(p_wParam != 0);
            return DefWindowProcA(p_window, p_message, p_wParam, p_lParam);
        }
        break;
    case WM_CLOSE:
        ShowExitDialog(0);
        return 0;
    case WM_SIZE:
        ResetMenuTimeout();
        if (g_repaintPending) {
            InvalidateRect(0, 0, TRUE);
            g_repaintPending = 0;
        }
        if (!p_wParam && m_window && !m_mode) {
            RECT rect = {0, 0, 0, 0};
            GetPlacement(m_window, &rect);
            rect.right += LOWORD(p_lParam) - m_bounds.m_width;
            rect.bottom += HIWORD(p_lParam) - m_bounds.m_height;
            MoveWindow(m_window, rect.left, rect.top, rect.right, rect.bottom, TRUE);
        }
        return DefWindowProcA(p_window, p_message, p_wParam, p_lParam);
    case WM_GETMINMAXINFO: {
        DefWindowProcA(p_window, p_message, p_wParam, p_lParam);
        MINMAXINFO* info = (MINMAXINFO*) p_lParam;
        info->ptMaxTrackSize.x = GetSystemMetrics(SM_CXFRAME) * 2 + GetSystemMetrics(SM_CXSCREEN);
        info->ptMaxTrackSize.y = GetSystemMetrics(SM_CYFRAME) * 2 + GetSystemMetrics(SM_CYMENU)
            + GetSystemMetrics(SM_CYCAPTION) + GetSystemMetrics(SM_CYSCREEN);
        WINDOWPLACEMENT placement;
        placement.length = sizeof(placement);
        GetWindowPlacement(p_window, &placement);
        if (placement.showCmd == SW_SHOWMAXIMIZED) {
            info->ptMinTrackSize = info->ptMaxTrackSize;
            info->ptMaxPosition.x = -GetSystemMetrics(SM_CXFRAME);
            info->ptMaxPosition.y =
                -(GetSystemMetrics(SM_CYFRAME) + GetSystemMetrics(SM_CYMENU) + GetSystemMetrics(SM_CYCAPTION));
        }
        return 0;
    }
    case WM_WINDOWPOSCHANGING: {
        DefWindowProcA(p_window, p_message, p_wParam, p_lParam);
        WINDOWPLACEMENT placement;
        placement.length = sizeof(placement);
        GetWindowPlacement(p_window, &placement);
        if (!m_unk0x2c) {
            if (placement.showCmd == SW_SHOWMINIMIZED) {
                g_wasMinimized = 1;
                return 0;
            }
            WINDOWPOS* position = (WINDOWPOS*) p_lParam;
            if (m_mode == 2) {
                if (position->cx && position->cy) {
                    GetPlacement(p_window, (RECT*) &position->x);
                }
                return 0;
            }
            int maximized = m_maximized;
            m_maximized = placement.showCmd == SW_SHOWMAXIMIZED || placement.showCmd == SW_SHOWNORMAL;
            if (m_window && (g_wasMinimized || m_maximized != maximized)) {
                m_menuHidden = 0;
                if (m_maximized) {
                    m_stretched = 0;
                }
                GetPlacement(m_window, 0);
                g_repaintPending = 1;
                g_wasMinimized = 0;
            }
            if (position->cx && position->cy) {
                if (!m_menuHidden && placement.showCmd == SW_SHOWNORMAL && maximized == m_maximized) {
                    RECT rect = {0, 0, 0, 0};
                    AdjustWindowRect(&rect, GetWindowLongA(p_window, GWL_STYLE), GetMenu(p_window) != 0);
                }
                GetPlacement(p_window, (RECT*) &position->x);
            }
            return 0;
        }
        break;
    }
    case WM_ERASEBKGND:
        if (m_wallpaper) {
            if (m_maximized && (!m_stretched || m_mode == 1)) {
                RECT client;
                GetClientRect(p_window, &client);
                m_wallpaper->SetWindow(p_window);
                int top = m_menuHidden ? GetSystemMetrics(SM_CYMENU) + GetSystemMetrics(SM_CYCAPTION) : 0;
                for (int y = 0; y < client.bottom; y += m_wallpaper->m_height) {
                    for (int x = 0; x < client.right; x += m_wallpaper->m_width) {
                        m_wallpaper->SetOrigin(-x, top - y);
                        m_wallpaper->Paint(p_window, (HDC) p_wParam);
                    }
                }
                m_wallpaper->SetWindow(0);
            }
            return 0;
        }
        break;
    case WM_DISPLAYCHANGE:
        SetDisplayMode();
        break;
    case WM_NCHITTEST: {
        LRESULT hit = DefWindowProcA(p_window, p_message, p_wParam, p_lParam);
        if (!m_mode && (m_flags & 1)) {
            return hit;
        }
        if (hit == HTSIZE || (hit > HTMAXBUTTON && hit <= HTBORDER)) {
            return 0;
        }
        return hit;
    }
    case WM_CHAR:
    case WM_SYSCHAR:
        p_lParam &= 0xbfffffff;
        break;
    case WM_KEYDOWN:
        g_input.PressKey(p_wParam);
        break;
    case WM_KEYUP:
        g_input.ReleaseKey(p_wParam);
        break;
    case WM_SYSCOMMAND:
        if (!m_unk0x2c) {
            int command = p_wParam & 0xfff0;
            if ((command == SC_RESTORE || command == SC_MAXIMIZE)
                && GetSystemMetrics(SM_CXSCREEN) < m_fixedWidth && m_mode) {
                return 0;
            }
            if (command == SC_RESTORE) {
                WINDOWPLACEMENT placement;
                placement.length = sizeof(placement);
                GetWindowPlacement(p_window, &placement);
                if (placement.showCmd != SW_SHOWMINIMIZED) {
                    return 0;
                }
                ResetMouse();
                m_menuHidden = 0;
            } else if (command == SC_MAXIMIZE) {
                return DefWindowProcA(p_window, WM_SYSCOMMAND, p_wParam, p_lParam);
            } else if (command == SC_SIZE && m_mode) {
                return 0;
            }
        }
        break;
    case WM_QUERYNEWPALETTE:
    case WM_PALETTEISCHANGING:
        OnPaletteMessage();
        break;
    case WM_TIMER:
        g_app.RedrawScreen();
        break;
    case MM_MCINOTIFY:
    case 0x3d0:
    case 0x3d1:
        g_redbook.OnMessage(p_message, p_wParam, p_lParam);
        break;
    }
    return LibraryFrameProc(p_window, p_message, p_wParam, p_lParam);
}
