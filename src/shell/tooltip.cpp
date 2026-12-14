// the help texts that appear under the mouse

#include <windows.h>

#include "chaos/graph/palette.h"
#include "chaos/graph/surface.h"
#include "shell/app.h"
#include "shell/controls.h"
#include "chaos/misc/stringtable.h"
#include "shell/tooltip.h"
#include "shell/library.h"
#include "chaos/input/mouse.h"

// GLOBAL: RCRACERS 0x0046fc88
const char* g_hoverText;

// GLOBAL: RCRACERS 0x0046fc8c
int g_hoverId;

// GLOBAL: RCRACERS 0x0046fc90
int g_hoverTime;

// GLOBAL: RCRACERS 0x0046fc98
TBHotspot g_toolTip;

// GLOBAL: RCRACERS 0x0046fce4
TBHotspot* g_hoverControl;

// GLOBAL: RCRACERS 0x0046fce8
TBFont* g_helpFont;

// GLOBAL: RCRACERS 0x0046fcec
int g_toolTipUsers;

// GLOBAL: RCRACERS 0x0046fcf0
HWND g_toolTipWindow;

// GLOBAL: RCRACERS 0x0046fcf4
TBWinBuffer* g_toolTipBuffer;

// GLOBAL: RCRACERS 0x0046fcf8
int g_hoverArmed;

// SYNTHETIC: RCRACERS 0x00402c50
// $E7

// SYNTHETIC: RCRACERS 0x00402c60
// $E4

// SYNTHETIC: RCRACERS 0x00402c70
// $E6

// SYNTHETIC: RCRACERS 0x00402c80
// $E5

// FUNCTION: RCRACERS 0x00402c90
void InitToolTips()
{
    if (g_toolTipUsers++ == 0) {
        char path[260];
        g_helpFont = LoadFont("HELP.TBF");
        if (!g_helpFont) {
            HFONT font = CreateFontA(0xf, 0, 0, 0, FW_NORMAL, 0, 0, 0, 0, 0, 0, 0, 0, "Arial");
            TBFont* created = CreateFontResource(font, 0);
            created->Save("HELP.TBF");
            created->Release();
            DeleteObject(font);
            LoadFont("HELP.TBF");
        }
        GetModuleFileNameA(0, path, sizeof(path));
        LoadStringTable(0x1fa4, path, 0);
        g_toolTip.m_flags = 1;
        g_toolTip.m_draw = DrawToolTip;
        g_toolTip.m_onClick = (void(__fastcall*)(TBIButton*, int)) UpdateToolTip;
        g_toolTip.m_next = 0;
        g_toolTip.m_previous = 0;
        g_toolTip.m_unk0x28 = 0xfffa;
        g_toolTip.m_id = 0xfe63;
        AddControl(&g_toolTip);
    }
}

// FUNCTION: RCRACERS 0x00402d90
void FreeToolTips()
{
    if (g_toolTipUsers && --g_toolTipUsers == 0) {
        RemoveControl(g_toolTip.m_id, 0);
        TBText* table = FindStringTable(0x1fa4);
        if (table) {
            table->Release();
        }
        if (g_helpFont) {
            g_helpFont->Release();
        }
        g_helpFont = 0;
    }
}

// FUNCTION: RCRACERS 0x00402de0
int __fastcall UpdateToolTip(TBHotspot* p_control, int p_value)
{
    TBHotspot* control = 0;
    if (!g_activeButton && !g_unk0x010dbf50 && !g_unk0x010dbf54) {
        g_hoverText = 0;
        control = FindControls(g_controlList, 0, 0);
        TBBuffer* window = g_mouseBuffer;
        TBBuffer* buffer;
        int x;
        int y;
        if (!window && g_hoverId) {
            TBHotspot* hovered = FindButton(g_hoverId, 0);
            if (hovered && hovered == g_hoverControl) {
                buffer = g_hoverControl->m_surface;
                GetMousePos(buffer, &x, &y);
            }
        } else {
            POINT point;
            GetCursorPos(&point);
            if (window && window->m_type == 2) {
                point.x += window->m_originX;
                point.y += window->m_originY;
                ScreenToClient(((TBWinBuffer*) window)->m_window, &point);
                x = point.x;
                y = point.y;
            } else {
                x = g_mouseX;
                y = g_mouseY;
            }
            buffer = window;
        }

        for (; control; control = control->m_nextFound) {
            if (!(control->m_flags & 8) && buffer == control->m_surface && x >= control->m_x &&
                x < control->m_x + control->m_width && y >= control->m_y && y < control->m_y + control->m_height) {
                ToolTipText* text;
                for (text = g_toolTipTexts; text->m_control && text->m_control != control->m_id; text++) {
                }
                if (text->m_control) {
                    g_hoverText = GetTableString(text->m_string);
                    break;
                }
            }
        }
    }

    if (g_hoverControl) {
        if (g_hoverControl != control) {
            g_hoverControl = 0;
            g_hoverId = 0;
            if (g_toolTipWindow) {
                HideToolTip();
            }
            g_hoverArmed = 0;
            return 0;
        }
    } else if (control) {
        g_hoverControl = control;
        g_hoverId = control->m_id;
        g_hoverTime = timeGetTime();
        g_hoverArmed = 1;
        return 0;
    }

    if (g_toolTipWindow) {
        if (GetHoverTime() >= 8000) {
            HideToolTip();
            return 0;
        }
    } else if (g_hoverArmed && GetHoverTime() >= 1234) {
        g_hoverArmed = 0;
        g_hoverTime = timeGetTime();
        PressControl(0xfe63, 0);
    }
    return 0;
}

// FUNCTION: RCRACERS 0x00403010
void HideToolTip()
{
    DestroyWindow(g_toolTipWindow);
    g_toolTipWindow = 0;
    if (g_toolTipBuffer) {
        delete g_toolTipBuffer;
    }
    g_toolTipBuffer = 0;
    g_toolTip.m_surface = 0;
}

inline void Clamp(long& p_value)
{
    if (p_value < 0) {
        p_value = 0;
    }
}

// FUNCTION: RCRACERS 0x00403050
void __fastcall DrawToolTip(TBHotspot* p_control)
{
    TBFontTextControl text(0);
    TBRect screen;

    if (!g_hoverId) {
        return;
    }
    TBHotspot* hovered = FindButton(g_hoverId, 0);
    if (!hovered || !g_hoverText || g_toolTipWindow) {
        return;
    }

    text.m_font = g_helpFont;
    text.m_text = g_hoverText;
    int width = text.GetWidth(g_hoverText, -1) + 10;
    int height = text.GetHeight(text.m_text, -1) + 8;
    text.m_x = 0;
    text.m_y = -2;
    text.m_width = width;
    text.m_height = height;
    text.m_firstLine = 0;
    text.m_flags = 7;

    POINT point;
    point.x = g_mouseX;
    point.y = g_mouseY;
    HWND parent = ((TBWinBuffer*) hovered->m_surface)->m_window;
    point.x += 10;
    point.y += 20;
    POINT end;
    end.x = point.x + width;
    end.y = point.y + height;
    ClientToScreen(parent, &end);
    screen.m_width = GetSystemMetrics(SM_CXSCREEN);
    screen.m_height = GetSystemMetrics(SM_CYSCREEN);
    if (end.x > screen.m_width) {
        point.x += -20 - width;
    }
    if (end.y > screen.m_height) {
        point.y += -40 - height;
    }
    ClientToScreen(parent, &point);
    Clamp(point.x);
    Clamp(point.y);
    GetActiveWindow();

    WNDCLASSA windowClass;
    windowClass.style = CS_BYTEALIGNCLIENT | CS_DBLCLKS;
    windowClass.lpfnWndProc = ToolTipWindowProc;
    windowClass.cbClsExtra = 0;
    windowClass.cbWndExtra = 0;
    windowClass.hInstance = g_instance;
    windowClass.hIcon = 0;
    windowClass.hCursor = LoadCursorA(0, IDC_ARROW);
    windowClass.hbrBackground = g_tooltipBrush;
    windowClass.lpszMenuName = 0;
    windowClass.lpszClassName = "description";
    RegisterClassA(&windowClass);

    g_toolTipWindow = CreateWindowExA(0, "description", "", WS_POPUP | WS_BORDER | WS_SYSMENU, point.x, point.y,
                                      width, height, g_window, 0, g_instance, 0);
    if (g_toolTipWindow) {
        g_toolTipBuffer = new TBWinBuffer(g_toolTipWindow, 8, 1);
        p_control->m_x = point.x;
        p_control->m_y = point.y;
        p_control->m_width = width;
        p_control->m_height = height;
        p_control->m_surface = g_toolTipBuffer;
        g_toolTipBuffer->SetPalette(((TBBuffer*) g_winBuffer)->m_palette);
        TBBuffer* old = g_toolTipBuffer->Select();
        g_toolTipBuffer->SetMode(0x10);
        {
            PALETTEENTRY color;
            color.peRed = 0xf0;
            color.peGreen = 0xf0;
            color.peBlue = 0xf0;
            color.peFlags = 0;
            g_toolTipBuffer->SetBackColor(
                g_toolTipBuffer->m_palette->FindNearest(&color, 10, 0xeb));
            color.peRed = 0;
            color.peGreen = 0;
            color.peBlue = 0;
            color.peFlags = 0;
            g_toolTipBuffer->SetColor(g_toolTipBuffer->m_palette->FindNearest(&color, 10, 0xeb));
        }
        text.Draw();
        old->Select();
        ShowWindow(g_toolTipWindow, SW_SHOWNOACTIVATE);
    }
}

// SYNTHETIC: RCRACERS 0x004033d0
// TBHotspot::~TBHotspot

// FUNCTION: RCRACERS 0x004033e0
LRESULT CALLBACK ToolTipWindowProc(HWND p_window, UINT p_message, WPARAM p_wParam, LPARAM p_lParam)
{
    switch (p_message) {
    case WM_DESTROY:
    case WM_ACTIVATE:
    case WM_NCACTIVATE:
    case WM_NCLBUTTONDOWN:
    case WM_NCLBUTTONDBLCLK:
    case WM_NCRBUTTONDOWN:
    case WM_NCRBUTTONDBLCLK:
    case WM_NCMBUTTONDOWN:
    case WM_NCMBUTTONDBLCLK:
    case WM_LBUTTONDOWN:
    case WM_LBUTTONDBLCLK:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONDBLCLK:
    case WM_MBUTTONDOWN:
    case WM_MBUTTONDBLCLK:
        return DefWindowProcA(p_window, p_message, p_wParam, p_lParam);
    }
    return LibraryWindowProc(p_window, p_message, p_wParam, p_lParam);
}

// FUNCTION: RCRACERS 0x00403520
DWORD GetHoverTime()
{
    DWORD now = timeGetTime();
    int time = now - g_hoverTime;
    if (time < 0) {
        time = g_hoverTime - now;
    }
    {
        if (0 > time) {
            time = g_hoverTime - now;
        }
        {
            return time;
        }
    }
}

// FUNCTION: RCRACERS 0x00403540
TBHotspot::TBHotspot()
{
    memset(&m_next, 0, 0x38);
}
