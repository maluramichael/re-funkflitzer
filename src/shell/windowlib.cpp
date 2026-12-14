// The window part of the library: the frame window and its children, their scroll bars, and the dialogs
// whose content is a TBBuffer. "Toolbox" and the "TBWindow::" messages are names from the original.
// NO-EH
#include <windows.h>
#include <stdio.h>
#include "chaos/gui/editbutton.h"
#include "chaos/graph/surface.h"
#include "chaos/graph/tbbuffer.h"
#include "chaos/misc/memory.h"
#include "shell/app.h"
#include "shell/controls.h"
#include "shell/library.h"
#include "shell/menulib.h"
#include "shell/tooltip.h"
#include "shell/updates.h"
#include "shell/windowlib.h"
#include "util/string.h"

// p_x and p_y of this value center the window
#define CENTERED (-7777)

void __cdecl Trace(const char* p_format, ...);       // 0x4033d0, empty
void __fastcall Unk0x00406530(int p_command);        // 0x406530
void UpdateInput();                                  // 0x438ee0
void __fastcall ScrollView(HWND p_window, int p_flags, int p_x, int p_y);
int __fastcall ResizeView(HWND p_window, UINT p_message, WPARAM p_wParam, LPARAM p_lParam);
int __fastcall GetViewSizeLimits(HWND p_window, UINT p_message, WPARAM p_wParam, MINMAXINFO* p_info);
DLGTEMPLATE* __fastcall BuildDialogTemplate(const char* p_title, unsigned int p_style, int p_x, int p_y, int p_width,
                                            int p_height);
LRESULT __stdcall DialogChildProc(HWND p_window, UINT p_message, WPARAM p_wParam, LPARAM p_lParam);

extern const char* g_acceleratorResource; // 0x46beb4, the library loads it as the menu
extern const char* g_menuResource;        // 0x46beb8, and this as the accelerator table
extern const char* g_iconResource;        // 0x46bebc
extern const char* g_childIconResource;   // 0x46bec0
extern int g_unk0x010dc7b4;               // 0x10dc7b4, show command of the frame window

// GLOBAL: RCRACERS 0x0046bec4
UINT g_windowClassStyle = CS_DBLCLKS | CS_BYTEALIGNCLIENT;

// GLOBAL: RCRACERS 0x0046bec8
int g_firstRegisterClass = 1;

// GLOBAL: RCRACERS 0x010dbee8
HACCEL g_accelerators;

// GLOBAL: RCRACERS 0x010dbeec
int g_viewHeight;

// GLOBAL: RCRACERS 0x010dbef4
int g_viewWidth;

// GLOBAL: RCRACERS 0x010dbf00
const char* g_windowClassName;

// GLOBAL: RCRACERS 0x010dbf04
unsigned int g_nextDialogIdle;

// GLOBAL: RCRACERS 0x010dbf0c
HWND g_activeDialog;

extern HCURSOR g_pointerImage; // 0x10dbf10

// GLOBAL: RCRACERS 0x010dbf14
int g_resizingView;

extern int g_lastPage; // 0x010dd314, shared

// FUNCTION: RCRACERS 0x00436d70
int __fastcall IsAlreadyRunning(const char* p_name)
{
    int result = 0;
    if (!p_name) {
        p_name = "Toolbox";
    } else {
        g_windowClassName = p_name;
    }
    HANDLE mutex = CreateMutexA(0, 0, p_name);
    if (WaitForSingleObject(mutex, 10000) == WAIT_TIMEOUT) {
        result = 1;
    } else {
        HWND window = FindWindowA(p_name, 0);
        if (window) {
            HWND popup = GetLastActivePopup(window);
            BringWindowToTop(window);
            if (IsIconic(popup)) {
                ShowWindow(popup, SW_RESTORE);
            } else {
                SetForegroundWindow(popup);
            }
            result = 1;
        }
    }
    ReleaseMutex(mutex);
    return result;
}

// FUNCTION: RCRACERS 0x00436e10
HWND CreateFrameWindow(const char* p_title, WNDPROC p_proc, DWORD p_style, int p_x, int p_y, int p_width,
                       int p_height)
{
    if (g_window) {
        Trace("TBWindow::CreateParent: Only one parent window can be created!");
        return 0;
    }
    if (!p_proc) {
        p_proc = LibraryFrameProc;
    }
    p_style &= 0xf9ffefff;
    if (!p_style) {
        p_style = 0x10ff0000;
    }
    if (p_style & WS_MAXIMIZE) {
        g_unk0x010dc7b4 = SW_SHOWMAXIMIZED;
    }
    if (p_style & WS_MINIMIZE) {
        g_unk0x010dc7b4 = SW_MINIMIZE;
    }
    p_style |= WS_CLIPSIBLINGS | WS_CLIPCHILDREN | 0x1000;
    int frameWidth = 0;
    int frameHeight = 0;
    p_width = p_width ? p_width : GetSystemMetrics(SM_CXSCREEN);
    p_height = p_height ? p_height : GetSystemMetrics(SM_CYSCREEN);
    if ((p_style & WS_CAPTION) == WS_CAPTION) {
        int border = GetSystemMetrics(SM_CYBORDER);
        frameHeight = GetSystemMetrics(SM_CYCAPTION) - border;
        if (p_y != CENTERED) {
            p_y -= frameHeight;
        }
    }
    if (p_style & WS_THICKFRAME) {
        int frame = GetSystemMetrics(SM_CXFRAME);
        frameWidth = frame * 2;
        if (p_x != CENTERED) {
            p_x -= frame;
        }
        frame = GetSystemMetrics(SM_CYFRAME);
        frameHeight += frame * 2;
        if (p_y != CENTERED) {
            p_y -= frame;
        }
    } else if (p_style & WS_BORDER) {
        int frame = GetSystemMetrics(SM_CXBORDER);
        frameWidth = frame * 2;
        if (p_x != CENTERED) {
            p_x -= frame;
        }
        frame = GetSystemMetrics(SM_CYBORDER);
        frameHeight += frame * 2;
        if (p_y != CENTERED) {
            p_y -= frame;
        }
    }
    if (g_acceleratorResource) {
        HMENU menu = LoadMenuA(g_instance, g_acceleratorResource);
        if (menu) {
            DestroyMenu(menu);
            int height = GetSystemMetrics(SM_CYMENU) + GetSystemMetrics(SM_CYBORDER);
            frameHeight += height;
            if (p_y != CENTERED) {
                p_y -= height;
            }
        }
    }
    frameHeight += p_height;
    int width = p_width + frameWidth;
    if (p_x == CENTERED) {
        p_x = (GetSystemMetrics(SM_CXSCREEN) - width) / 2;
    }
    if (p_y == CENTERED) {
        p_y = (GetSystemMetrics(SM_CYSCREEN) - frameHeight) / 2;
    }
    char className[40];
    if (g_windowClassName) {
        CopyString(className, g_windowClassName);
        g_windowClassName = 0;
    } else {
        sprintf(className, "Sierra%p", p_proc);
    }
    WNDCLASSA windowClass;
    windowClass.style = g_windowClassStyle;
    windowClass.lpfnWndProc = p_proc;
    windowClass.cbClsExtra = 0;
    windowClass.cbWndExtra = 0;
    windowClass.hInstance = g_instance;
    windowClass.hIcon = LoadIconA(g_instance, g_iconResource);
    windowClass.hCursor = g_pointerImage ? g_pointerImage : LoadCursorA(0, IDC_ARROW);
    windowClass.hbrBackground = g_tooltipBrush;
    windowClass.lpszMenuName = g_acceleratorResource;
    windowClass.lpszClassName = className;
    if (!RegisterClassA(&windowClass) && g_firstRegisterClass) {
        return 0;
    }
    g_firstRegisterClass = 0;
    g_window = CreateWindowExA(0, className, p_title ? p_title : "", p_style, p_x, p_y, width, frameHeight, 0, 0, g_instance, 0);
    if (!g_window) {
        return 0;
    }
    if (g_menuResource) {
        g_accelerators = LoadAcceleratorsA(g_instance, g_menuResource);
    }
    SetScrollRange(g_window, SB_HORZ, 0, 0, 0);
    SetScrollRange(g_window, SB_VERT, 0, 0, 0);
    ShowWindow(g_window, g_unk0x010dc7b4);
    return g_window;
}

// FUNCTION: RCRACERS 0x00437150
HWND CreateViewWindow(const char* p_title, WNDPROC p_proc, DWORD p_style, int p_x, int p_y, int p_width,
                      int p_height)
{
    if (!g_window) {
        Trace("TBWindow::CreateChild:  A parent window must be created first!");
        return 0;
    }
    if (!p_proc) {
        p_proc = LibraryWindowProc;
    }
    DWORD popup = p_style & WS_POPUP;
    p_style &= 0x39ffefff;
    if (!p_style) {
        p_style = 0x10c80000;
    }
    p_style |= WS_CLIPSIBLINGS | WS_CLIPCHILDREN | 0x1000;
    if (popup) {
        p_style |= WS_POPUP;
    } else {
        p_style |= WS_CHILD;
    }
    RECT rect;
    GetClientRect(g_window, &rect);
    if (popup) {
        ClientToScreen(g_window, (POINT*) &rect);
    }
    if (p_x == CENTERED) {
        p_x = (rect.right - p_width) / 2 + rect.left;
    }
    if (p_y == CENTERED) {
        p_y = (rect.bottom - p_height) / 2 + rect.top;
    }
    rect.left = p_x;
    rect.right = p_x + p_width;
    rect.top = p_y;
    rect.bottom = p_y + p_height;
    AdjustWindowRect(&rect, p_style, 0);
    p_x = rect.left;
    p_y = rect.top;
    p_width = rect.right - rect.left;
    p_height = rect.bottom - rect.top;
    char className[40];
    sprintf(className, "Sierra%p", p_proc);
    WNDCLASSA windowClass;
    windowClass.style = g_windowClassStyle;
    windowClass.lpfnWndProc = p_proc;
    windowClass.cbClsExtra = 0;
    windowClass.cbWndExtra = 0;
    windowClass.hInstance = g_instance;
    windowClass.hIcon = g_childIconResource ? LoadIconA(g_instance, g_childIconResource) : 0;
    windowClass.hCursor = g_pointerImage ? g_pointerImage : LoadCursorA(0, IDC_ARROW);
    windowClass.hbrBackground = g_tooltipBrush;
    windowClass.lpszMenuName = 0;
    windowClass.lpszClassName = className;
    RegisterClassA(&windowClass);
    HWND window = CreateWindowExA(0, className, p_title ? p_title : "", p_style, p_x, p_y, p_width, p_height, g_window, 0,
                                  g_instance, 0);
    if (!window) {
        return 0;
    }
    SetScrollRange(window, SB_HORZ, 0, 0, 0);
    SetScrollRange(window, SB_VERT, 0, 0, 0);
    SendMessageA(window, WM_NCACTIVATE, 1, 0);
    BringWindowToTop(window);
    if (p_style & WS_VISIBLE) {
        ShowWindow(window, SW_SHOWNORMAL);
    }
    return window;
}

// FUNCTION: RCRACERS 0x00437390
int __fastcall RunDialog(Dialog* p_dialog, DLGPROC p_proc, int p_template, int p_x, int p_y)
{
    if (p_dialog && p_dialog->m_content) {
        if (!p_proc) {
            p_proc = (DLGPROC) LibraryDialogProc;
        }
        int width = ((TBBuffer*) p_dialog->m_content)->m_width;
        int height = ((TBBuffer*) p_dialog->m_content)->m_height;
        if (p_x == CENTERED) {
            p_x = (GetSystemMetrics(SM_CXSCREEN) - width) / 2;
        }
        if (p_y == CENTERED) {
            p_y = (GetSystemMetrics(SM_CYSCREEN) - height) / 2;
        }
        DLGTEMPLATE* dialogTemplate = BuildDialogTemplate("", p_template, p_x, p_y, width, height);
        if (dialogTemplate) {
            SetPointer(0, -1);
            HWND parent = (HWND) g_unk0x010dbee4;
            Dialog* previous = g_dialog;
            g_dialog = p_dialog;
            if (!parent) {
                parent = g_window;
            }
            int result = DialogBoxIndirectParamA(g_instance, dialogTemplate, parent, p_proc, 0);
            g_unk0x010dbee4 = parent != g_window ? (int) parent : 0;
            g_dialog = previous;
            FreeMemory(dialogTemplate);
            return result;
        }
    }
    return 0;
}

// takes the buffers off a window that goes away
inline void DetachBuffers(HWND p_window)
{
    TBWinBuffer* buffer = FindWinBuffer(p_window);
    while (buffer) {
        buffer->SetWindow(0);
        buffer = FindWinBuffer(p_window);
    }
}

// FUNCTION: RCRACERS 0x00437490
void DestroyControl(HWND p_window)
{
    if (p_window) {
        DestroyWindow(p_window);
    }
    DetachBuffers(p_window);
}

inline void PaintBuffers(HWND p_window)
{
    PAINTSTRUCT paint;
    HDC dc = BeginPaint(p_window, &paint);
    TBBuffer* buffer = (TBBuffer*) g_winBuffer;
    if (buffer) {
        do {
            buffer->Paint(p_window, dc);
            buffer = buffer->m_next;
        } while (buffer != (TBBuffer*) g_winBuffer && buffer);
    }
    EndPaint(p_window, &paint);
}

inline void InvalidateTree(HWND p_window)
{
    InvalidateRect(p_window, 0, 0);
    for (HWND child = GetWindow(p_window, GW_CHILD); child; child = GetWindow(child, GW_HWNDNEXT)) {
        InvalidateRect(child, 0, 0);
    }
}

// FUNCTION: RCRACERS 0x004374c0
LRESULT __stdcall LibraryFrameProc(HWND p_window, UINT p_message, WPARAM p_wParam, LPARAM p_lParam)
{
    switch (p_message) {
    case WM_DESTROY: {
        DetachBuffers(p_window);
        if (p_window == g_window) {
            PostQuitMessage(0);
            g_window = 0;
            return 0;
        }
        if (g_activeDialog == p_window) {
            g_activeDialog = 0;
        }
        HWND next = GetWindow(p_window, GW_HWNDNEXT);
        if (g_window && next) {
            BringWindowToTop(next);
            TBWinBuffer* buffer = FindWinBuffer(next);
            if (buffer) {
                buffer->UpdatePalette(0);
            }
        }
        break;
    }
    case WM_PAINT:
        PaintBuffers(p_window);
        break;
    case WM_NCHITTEST: {
        LRESULT hit = DefWindowProcA(p_window, p_message, p_wParam, p_lParam);
        if (!(GetWindowLongA(p_window, GWL_STYLE) & 0x80000) && hit == HTCLOSE) {
            hit = 0;
        }
        return hit;
    }
    case WM_GETMINMAXINFO:
        if (GetViewSizeLimits(p_window, p_message, p_wParam, (MINMAXINFO*) p_lParam)) {
            return 0;
        }
        break;
    case WM_SIZE:
        if (ResizeView(p_window, p_message, p_wParam, p_lParam)) {
            return 0;
        }
        break;
    case WM_SETCURSOR:
        if (g_unk0x010dbee4) {
            LibraryDialogProc((HWND) g_unk0x010dbee4, p_message, p_wParam, p_lParam);
        } else {
            HandleKeyMessage(p_window, p_message, p_wParam, p_lParam);
        }
        break;
    case WM_ACTIVATEAPP: {
        for (HWND child = GetWindow(p_window, GW_CHILD); child; child = GetWindow(child, GW_HWNDNEXT)) {
            SendMessageA(child, WM_ACTIVATE, p_wParam, p_lParam);
        }
        if (p_wParam) {
            PauseSound(-1, 0);
        } else {
            StopSoundStreams();
            StopDeviceSound(-1);
            PauseSound(-1, 1);
        }
        break;
    }
    case WM_COMMAND:
        HandleEditMessage(p_window, p_message, p_wParam, p_lParam);
        Unk0x00406530(p_wParam);
        break;
    case WM_SYSCOMMAND:
        if (p_wParam == SC_MAXIMIZE) {
            TBWinBuffer* buffer = FindWinBuffer(p_window);
            RECT rect;
            GetClientRect(p_window, &rect);
            if (buffer && !(buffer->m_mode & 0x40) && rect.right >= buffer->m_width && rect.bottom >= buffer->m_height) {
                return 0;
            }
        }
        break;
    case WM_VSCROLL: {
        RECT rect;
        GetClientRect(p_window, &rect);
        switch (LOWORD(p_wParam)) {
        case SB_TOP:
            ScrollView(p_window, 8, 0, 0);
            break;
        case SB_BOTTOM:
            ScrollView(p_window, 8, 0, 0xbde31);
            break;
        case SB_LINEUP:
            ScrollView(p_window, 2, 0, -16);
            break;
        case SB_LINEDOWN:
            ScrollView(p_window, 2, 0, 16);
            break;
        case SB_PAGEUP:
            ScrollView(p_window, 2, 0, -rect.bottom);
            break;
        case SB_PAGEDOWN:
            ScrollView(p_window, 2, 0, rect.bottom);
            break;
        case SB_THUMBPOSITION:
        case SB_THUMBTRACK:
            ScrollView(p_window, 8, 0, HIWORD(p_wParam));
            break;
        }
        return 0;
    }
    case WM_HSCROLL: {
        RECT rect;
        GetClientRect(p_window, &rect);
        switch (LOWORD(p_wParam)) {
        case SB_TOP:
            ScrollView(p_window, 4, 0, 0);
            break;
        case SB_BOTTOM:
            ScrollView(p_window, 4, 0xbde31, 0);
            break;
        case SB_LINEUP:
            ScrollView(p_window, 1, -16, 0);
            break;
        case SB_LINEDOWN:
            ScrollView(p_window, 1, 16, 0);
            break;
        // the original takes the height for the horizontal page too
        case SB_PAGEUP:
            ScrollView(p_window, 1, -rect.bottom, 0);
            break;
        case SB_PAGEDOWN:
            ScrollView(p_window, 1, rect.bottom, 0);
            break;
        case SB_THUMBPOSITION:
        case SB_THUMBTRACK:
            ScrollView(p_window, 4, HIWORD(p_wParam), 0);
            break;
        }
        return 0;
    }
    case WM_ENTERIDLE:
        if (!p_wParam && (HWND) p_lParam != p_window) {
            PostMessageA((HWND) p_lParam, p_message, p_wParam, p_lParam);
        }
        break;
    case WM_CTLCOLOREDIT: {
        LRESULT brush = HandleEditMessage(p_window, p_message, p_wParam, p_lParam);
        if (brush) {
            return brush;
        }
        break;
    }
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
    case WM_MBUTTONDBLCLK: {
        BringWindowToTop(p_window);
        TBWinBuffer* buffer = FindWinBuffer(p_window);
        if (buffer) {
            buffer->UpdatePalette(0);
        }
    }
    case WM_NCMOUSEMOVE:
    case WM_NCLBUTTONUP:
    case WM_NCRBUTTONUP:
    case WM_NCMBUTTONUP:
    case WM_KEYDOWN:
    case WM_KEYUP:
    case WM_CHAR:
    case WM_SYSKEYDOWN:
    case WM_SYSKEYUP:
    case WM_SYSCHAR:
    case WM_MOUSEMOVE:
    case WM_LBUTTONUP:
    case WM_RBUTTONUP:
    case WM_MBUTTONUP:
        HandleKeyMessage(p_window, p_message, p_wParam, p_lParam);
        break;
    case WM_PALETTECHANGED:
        if ((HWND) p_wParam == p_window) {
            break;
        }
    case WM_QUERYNEWPALETTE: {
        HDC dc = GetDC(p_window);
        if (g_palette) {
            SelectPalette(dc, g_palette, 0);
        }
        if (RealizePalette(dc)) {
            InvalidateTree(p_window);
        }
        ReleaseDC(p_window, dc);
        return 1;
    }
    case 0x2402:
        if (g_activeDialog) {
            return SendMessageA(g_activeDialog, 0x2402, p_wParam, p_lParam);
        }
        return 0;
    case 0x2401:
        ScrollView(p_window, p_wParam, LOWORD(p_lParam), HIWORD(p_lParam));
        return 0;
    case 0x2400:
        return p_lParam;
    }
    return DefWindowProcA(p_window, p_message, p_wParam, p_lParam);
}

// FUNCTION: RCRACERS 0x00437eb0
LRESULT __stdcall LibraryWindowProc(HWND p_window, UINT p_message, WPARAM p_wParam, LPARAM p_lParam)
{
    if (p_message != WM_ACTIVATE) {
        return LibraryFrameProc(p_window, p_message, p_wParam, p_lParam);
    }
    SendMessageA(p_window, WM_NCACTIVATE, p_wParam == 1, 0);
    return DefWindowProcA(p_window, WM_ACTIVATE, p_wParam, p_lParam);
}

// InvalidateTree for the main window: the handle is read again after every call
inline void InvalidateMain(const HWND& p_window)
{
    InvalidateRect(p_window, 0, 0);
    for (HWND child = GetWindow(p_window, GW_CHILD); child; child = GetWindow(child, GW_HWNDNEXT)) {
        InvalidateRect(child, 0, 0);
    }
}

// FUNCTION: RCRACERS 0x00437f10
LRESULT __stdcall LibraryDialogProc(HWND p_window, UINT p_message, WPARAM p_wParam, LPARAM p_lParam)
{
    POINT point;
    int result = 1;
    switch (p_message) {
    case WM_DESTROY: {
        DetachBuffers(p_window);
        if (g_activeDialog == p_window) {
            g_activeDialog = 0;
        }
        HWND next = GetTopWindow(GetParent(p_window));
        if (next) {
            BringWindowToTop(next);
            for (; next; next = GetWindow(next, GW_HWNDNEXT)) {
                TBWinBuffer* buffer = FindWinBuffer(next);
                if (buffer && buffer->m_palette) {
                    buffer->UpdatePalette(0);
                    break;
                }
            }
        }
        break;
    }
    case WM_CLOSE:
        if (GetWindowLongA(p_window, GWL_STYLE) & 0x80000) {
            EndDialog(p_window, p_wParam);
        }
        break;
    case WM_ACTIVATE:
        g_activeDialog = p_window;
        break;
    case WM_ERASEBKGND:
        if (g_dialog) {
            return 1;
        }
        break;
    case WM_PAINT:
        PaintBuffers(p_window);
        result = 0;
        break;
    case WM_SETCURSOR: {
        HandleKeyMessage(p_window, p_message, p_wParam, p_lParam);
        GetCursorPos(&point);
        ScreenToClient(p_window, &point);
        UINT mouseMessage = HIWORD(p_lParam);
        if (mouseMessage == WM_MOUSEMOVE || (short) LOWORD(p_lParam) < 1) {
            HandleKeyMessage(p_window, mouseMessage, 0, MAKELONG(point.x, point.y));
        }
        result = 0;
        break;
    }
    case WM_GETDLGCODE:
        return DLGC_WANTALLKEYS;
    case WM_SYSKEYDOWN:
        if (!(p_lParam & 0x20000000) && p_wParam == VK_RETURN) {
            SendMessageA(p_window, 0x2400, 1, 0);
            return 1;
        }
        if (!(p_lParam & 0x20000000) && p_wParam == VK_ESCAPE) {
            SendMessageA(p_window, 0x2400, 2, 0);
            return 1;
        }
    case WM_SYSKEYUP:
    case WM_SYSCHAR:
        HandleKeyMessage(p_window, p_message, p_wParam, p_lParam);
        return 0;
    case WM_INITDIALOG: {
        SetFocus(p_window);
        LONG proc = GetWindowLongA(p_window, GWL_WNDPROC);
        ATOM atom = AddAtomA("ToolboxDefaultDialogProc");
        if (SetPropA(p_window, (LPCSTR) atom, (HANDLE) proc)) {
            SetWindowLongA(p_window, GWL_WNDPROC, (LONG) DialogChildProc);
        }
        HWND child = GetWindow(p_window, GW_CHILD);
        if (!child) {
            child = CreateWindowExA(0, "STATIC", "", WS_CHILD, 0, 0, 1, 1, p_window, 0, g_instance, 0);
            if (SetPropA(child, (LPCSTR) atom, (HANDLE) GetWindowLongA(child, GWL_WNDPROC))) {
                SetWindowLongA(child, GWL_WNDPROC, (LONG) DialogChildProc);
            }
            SetPropA(p_window, (LPCSTR) AddAtomA("StubWnd"), child);
            PostMessageA(p_window, WM_ACTIVATE, 0, 0);
        }
        if (g_dialog) {
            TBWinBuffer* buffer = (TBWinBuffer*) g_dialog->m_content;
            if (buffer && buffer->m_type == 2) {
                buffer->SetMode(0x10);
                buffer->SetWindow(p_window);
                buffer->SetBackColor(0);
                RECT rect;
                GetClientRect(p_window, &rect);
                int width = buffer->m_width - rect.right + rect.left;
                int height = buffer->m_height - rect.bottom + rect.top;
                GetWindowRect(p_window, &rect);
                rect.left -= width / 2;
                rect.top -= height / 2;
                rect.right += width - width / 2;
                rect.bottom += height - height / 2;
                MoveWindow(p_window, rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top,
                           1);
            }
        }
        g_unk0x010dbee4 = (int) p_window;
        return 1;
    }
    case WM_ENTERIDLE:
        if (p_wParam) {
            break;
        }
        if ((HWND) p_lParam != p_window) {
            PostMessageA((HWND) p_lParam, p_message, 0, p_lParam);
            break;
        }
        if (timeGetTime() >= g_nextDialogIdle) {
            g_nextDialogIdle = timeGetTime() + 50;
            UpdateInput();
            SendMessageA(p_window, 0x2403, 0, 0);
        }
        break;
    case WM_COMMAND:
    case WM_CTLCOLOREDIT:
        result = HandleEditMessage(p_window, p_message, p_wParam, p_lParam);
        break;
    case WM_NCMOUSEMOVE:
    case WM_NCLBUTTONDOWN:
    case WM_NCLBUTTONUP:
    case WM_NCLBUTTONDBLCLK:
    case WM_NCRBUTTONDOWN:
    case WM_NCRBUTTONUP:
    case WM_NCRBUTTONDBLCLK:
    case WM_NCMBUTTONDOWN:
    case WM_NCMBUTTONUP:
    case WM_NCMBUTTONDBLCLK:
    case WM_KEYDOWN:
    case WM_KEYUP:
    case WM_CHAR:
    case WM_MOUSEMOVE:
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
    case WM_LBUTTONDBLCLK:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP:
    case WM_RBUTTONDBLCLK:
    case WM_MBUTTONDOWN:
    case WM_MBUTTONUP:
    case WM_MBUTTONDBLCLK:
        HandleKeyMessage(p_window, p_message, p_wParam, p_lParam);
        result = 0;
        break;
    case WM_PALETTECHANGED:
        if ((HWND) p_wParam == p_window) {
            break;
        }
    case WM_QUERYNEWPALETTE: {
        HDC dc = GetDC(p_window);
        if (g_palette) {
            SelectPalette(dc, g_palette, 0);
        }
        if (RealizePalette(dc)) {
            InvalidateTree(p_window);
            InvalidateMain(g_window);
        }
        ReleaseDC(p_window, dc);
        break;
    }
    case 0x2400:
        EndDialog(p_window, p_wParam);
        return p_lParam;
    case 0x2403: {
        TBWinBuffer* buffer = FindWinBuffer(p_window);
        if (buffer) {
            UpdateDialogs(g_dialog ? g_dialog->m_page : g_lastPage);
            if (IsWindowVisible(p_window)) {
                PressControl(0, 0);
                if (buffer->m_updates) {
                    ((PendingUpdates*) buffer->m_updates)->Show(buffer);
                    ((UpdateList*) buffer->m_updates)->Clear();
                }
            }
        }
        break;
    }
    default:
        result = 0;
        break;
    }
    return result;
}

// p_flags: 1 and 2 move by p_x and p_y, 4 and 8 go to them, 0x10 keeps the ranges of the scroll bars
// FUNCTION: RCRACERS 0x004386d0
void __fastcall ScrollView(HWND p_window, int p_flags, int p_x, int p_y)
{
    int maxX;
    TBWinBuffer* buffer = FindWinBuffer(p_window);
    if (buffer) {
        int originX = buffer->m_originX;
        int originY = buffer->m_originY;
        int maxY;
        RECT client;
        RECT rect;
        if (p_flags & 0x10) {
            int minimum;
            GetScrollRange(p_window, SB_HORZ, &minimum, &maxX);
            GetScrollRange(p_window, SB_VERT, &minimum, &maxY);
        } else {
            GetClientRect(p_window, &client);
            maxX = buffer->m_width - client.right;
            maxY = buffer->m_height - client.bottom;
        }
        if (p_flags & 4) {
            p_x -= originX;
        } else if (!(p_flags & 1)) {
            p_x = 0;
        }
        if (p_flags & 8) {
            p_y -= originY;
        } else if (!(p_flags & 2)) {
            p_y = 0;
        }
        SetScrollRange(p_window, SB_HORZ, 0, maxX < 0 ? 0 : maxX, 0);
        originX += p_x;
        if (originX > maxX) {
            p_x += maxX - originX;
            originX = maxX;
        }
        if (originX < 0) {
            p_x -= originX;
            originX = 0;
        }
        SetScrollRange(p_window, SB_VERT, 0, maxY < 0 ? 0 : maxY, 0);
        originY += p_y;
        if (originY > maxY) {
            p_y += maxY - originY;
            originY = maxY;
        }
        if (originY < 0) {
            p_y -= originY;
            originY = 0;
        }
        buffer->SetOrigin(originX, originY);
        SetScrollPos(p_window, SB_HORZ, originX, p_x != 0);
        SetScrollPos(p_window, SB_VERT, originY, p_y != 0);
        if (p_x || p_y) {
            for (HWND child = GetWindow(p_window, GW_CHILD); child; child = GetWindow(child, GW_HWNDNEXT)) {
                GetWindowRect(child, &rect);
                ScreenToClient(p_window, (POINT*) &rect.left);
                ScreenToClient(p_window, (POINT*) &rect.right);
                MoveWindow(child, rect.left - p_x, rect.top - p_y, rect.right - rect.left, rect.bottom - rect.top, 1);
            }
            InvalidateRect(p_window, 0, 0);
            UpdateWindow(p_window);
        }
    }
}

// FUNCTION: RCRACERS 0x004388c0
int __fastcall ResizeView(HWND p_window, UINT p_message, WPARAM p_wParam, LPARAM p_lParam)
{
    if (p_message != WM_SIZE) {
        return 0;
    }
    if (p_wParam != SIZE_MAXIMIZED && p_wParam != SIZE_RESTORED) {
        return 0;
    }
    TBWinBuffer* buffer = FindWinBuffer(p_window);
    if (!buffer) {
        return 0;
    }
    RECT rect;
    if (buffer->m_mode & 0x40) {
        buffer->Show(&TBRect(0, 0, buffer->m_width, buffer->m_height));
        return 0;
    }
    g_viewWidth = LOWORD(p_lParam);
    g_viewHeight = HIWORD(p_lParam);
    if (g_resizingView) {
        SetScrollRange(p_window, SB_HORZ, 0, buffer->m_width - g_viewWidth, 0);
        SetScrollRange(p_window, SB_VERT, 0, buffer->m_height - g_viewHeight, 0);
        return 1;
    }
    int scrollBar = GetSystemMetrics(SM_CXVSCROLL);
    int minimum;
    int maximum;
    GetScrollRange(p_window, SB_VERT, &minimum, &maximum);
    if (maximum && g_viewWidth + scrollBar >= buffer->m_width) {
        g_viewWidth = buffer->m_width;
    }
    g_resizingView++;
    SetScrollRange(p_window, SB_HORZ, 0, buffer->m_width - g_viewWidth, 0);
    g_resizingView--;
    scrollBar = GetSystemMetrics(SM_CYHSCROLL);
    GetScrollRange(p_window, SB_HORZ, &minimum, &maximum);
    if (maximum && g_viewHeight + scrollBar >= buffer->m_height) {
        g_viewHeight = buffer->m_height;
    }
    g_resizingView++;
    SetScrollRange(p_window, SB_VERT, 0, buffer->m_height - g_viewHeight, 0);
    ScrollView(p_window, 0x1c, buffer->m_originX, buffer->m_originY);
    g_resizingView--;
    if (p_wParam == SIZE_MAXIMIZED && IsChild(g_window, p_window)) {
        WINDOWPLACEMENT placement;
        if (GetWindowPlacement(p_window, &placement)) {
            GetWindowRect(p_window, &rect);
            placement.showCmd = SW_SHOWNORMAL;
            placement.rcNormalPosition.right = placement.rcNormalPosition.left + rect.right - rect.left;
            placement.rcNormalPosition.bottom = placement.rcNormalPosition.top + rect.bottom - rect.top;
            SetWindowPlacement(p_window, &placement);
        }
    }
    return 1;
}

// a window is not made larger than its buffer
// FUNCTION: RCRACERS 0x00438b00
int __fastcall GetViewSizeLimits(HWND p_window, UINT p_message, WPARAM p_wParam, MINMAXINFO* p_info)
{
    if (p_window && p_message == WM_GETMINMAXINFO && p_info) {
        TBWinBuffer* buffer = FindWinBuffer(p_window);
        if (buffer && !(buffer->m_mode & 0x40)) {
            int bufferWidth = buffer->m_width;
            int bufferHeight = buffer->m_height;
            int width = bufferWidth + GetSystemMetrics(SM_CXFRAME) * 2;
            int height = bufferHeight + GetSystemMetrics(SM_CYFRAME) * 2;
            if (GetWindowLongA(p_window, GWL_STYLE) & WS_CAPTION) {
                height += GetSystemMetrics(SM_CYCAPTION);
            }
            if (!GetParent(p_window) && GetMenu(p_window)) {
                height += GetSystemMetrics(SM_CYMENU) + GetSystemMetrics(SM_CYBORDER);
            }
            p_info->ptMaxTrackSize.x = width;
            p_info->ptMaxTrackSize.y = height - 1;
            if (IsChild(g_window, p_window)) {
                WINDOWPLACEMENT placement;
                if (GetWindowPlacement(p_window, &placement)) {
                    p_info->ptMaxPosition.x = placement.rcNormalPosition.left;
                    p_info->ptMaxPosition.y = placement.rcNormalPosition.top;
                }
            }
            return 1;
        }
    }
    return 0;
}

// a dialog without controls, position and size come in pixels
// FUNCTION: RCRACERS 0x00438bf0
DLGTEMPLATE* __fastcall BuildDialogTemplate(const char* p_title, unsigned int p_style, int p_x, int p_y, int p_width,
                                            int p_height)
{
    WORD* result = (WORD*) AllocMemory(0x200, 1);
    if (!result) {
        return 0;
    }
    p_style |= WS_POPUP | WS_VISIBLE | WS_CLIPCHILDREN | DS_ABSALIGN;
    DWORD units = GetDialogBaseUnits();
    WORD* out = result;
    // the horizontal values are turned into dialog units in place, before the template is written
    int& width = p_width;
    width = (width * 4 + LOWORD(units) - 1) / LOWORD(units);
    int& left = p_x;
    left = left * 4 / LOWORD(units);
    *out++ = LOWORD(p_style);
    *out++ = HIWORD(p_style);
    *out++ = 0; // extended style
    *out++ = 0;
    *out++ = 0; // controls
    *out++ = left;
    *out++ = p_y * 8 / HIWORD(units);
    *out++ = width;
    *out++ = (p_height * 8 + HIWORD(units) - 1) / HIWORD(units);
    *out++ = 0; // menu
    *out++ = 0; // class
    if (p_title) {
        while (*p_title) {
            *out++ = *p_title++;
        }
    }
    *out = 0;
    return (DLGTEMPLATE*) result;
}

// window procedure of a dialog and of its stub child
// FUNCTION: RCRACERS 0x00438cf0
LRESULT __stdcall DialogChildProc(HWND p_window, UINT p_message, WPARAM p_wParam, LPARAM p_lParam)
{
    switch (p_message) {
    case WM_ACTIVATEAPP:
        LibraryFrameProc(p_window, WM_ACTIVATEAPP, p_wParam, p_lParam);
        break;
    case WM_SETFOCUS:
        if (!p_wParam) {
            return 0;
        }
        break;
    case WM_ACTIVATE: {
        ATOM stub = FindAtomA("StubWnd");
        HWND child = (HWND) GetPropA(p_window, (LPCSTR) stub);
        if (child) {
            SetFocus(child);
        }
        break;
    }
    case WM_GETDLGCODE:
        return DLGC_WANTALLKEYS | DLGC_WANTCHARS;
    case WM_KEYDOWN:
    case WM_KEYUP:
    case WM_CHAR:
    case WM_SYSKEYDOWN:
    case WM_SYSKEYUP:
    case WM_SYSCHAR:
        HandleKeyMessage(p_window, p_message, p_wParam, p_lParam);
        return 0;
    }
    ATOM atom = FindAtomA("ToolboxDefaultDialogProc");
    return CallWindowProcA((WNDPROC) GetPropA(p_window, (LPCSTR) atom), p_window, p_message, p_wParam, p_lParam);
}
