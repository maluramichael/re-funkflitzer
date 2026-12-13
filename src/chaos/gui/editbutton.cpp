// the edit field of the pages and its property page for the page editor
// NO-EH
#include <windows.h>
#include <commdlg.h>
#include <ctype.h>
#include <prsht.h>
#include <stdio.h>
#include <string.h>

#include "chaos/graph/tbbuffer.h"
#include "chaos/gui/editbutton.h"
#include "chaos/input/gameinput.h"
#include "chaos/io/bfile.h"
#include "chaos/misc/error.h"
#include "util/string.h"

// check boxes of the property page and the style bit each one switches
struct StyleCheckBox {
    int m_control;
    unsigned int m_style;
};

// GLOBAL: RCRACERS 0x0046d7b8
StyleCheckBox g_editStyles[8] = {
    {0x2779, ES_PASSWORD}, {0x277a, ES_RIGHT},  {0x277b, ES_CENTER},     {0x277c, ES_MULTILINE},
    {0x277d, ES_UPPERCASE},       {0x277e, ES_LOWERCASE}, {0x277f, ES_READONLY}, {0x2780, WS_BORDER},
};

// GLOBAL: RCRACERS 0x010dbf08
HBRUSH g_editBrush;

// GLOBAL: RCRACERS 0x010df204
PALETTEENTRY g_editBrushColor;

// the field whose property page is open
// GLOBAL: RCRACERS 0x010dedf8
TBIEditButton* g_editedButton;

// GLOBAL: RCRACERS 0x010dedfc
char g_editChanged;

LRESULT CALLBACK EditControlProc(HWND p_window, UINT p_message, WPARAM p_wParam, LPARAM p_lParam);
BOOL CALLBACK EditPropertiesProc(HWND p_dialog, UINT p_message, WPARAM p_wParam, LPARAM p_lParam);

// bytes of a 16 bit colour, 1-5-5-5
static inline void SplitColor16(PALETTEENTRY& p_entry, unsigned short p_color)
{
    p_entry.peRed = (unsigned char) (p_color >> 10) << 3;
    p_entry.peGreen = (unsigned char) (p_color >> 5) << 3;
    p_entry.peBlue = p_color << 3;
    p_entry.peFlags = 0;
}

// colour number p_color of a page as red, green and blue
static inline PALETTEENTRY PageColor(TBBuffer* p_page, int p_color)
{
    if (p_page->m_palette) {
        return ((PALETTEENTRY*) p_page->m_palette->m_colors)[p_color];
    }

    PALETTEENTRY entry;
    SplitColor16(entry, p_color);
    return entry;
}

// FUNCTION: RCRACERS 0x00448260
TBIEditButton::TBIEditButton(TBIPage* p_page, int p_type, TBFile* p_file) : TBIButton(p_page, p_type, p_file)
{
    memset(&m_window, 0, 6 * sizeof(int));

    if (p_file) {
        if (g_fileVersion < 2000) {
            p_file->Seek(0x12, 1);
            return;
        }

        int value;

        if (g_fileVersion < 2003) {
            p_file->Read(&value, 2);
            m_style = (short) value;
        }
        else {
            p_file->Read(&value, 4);
            m_style = value;
        }

        p_file->Read(&value, 4);
        m_textColor = value;
        p_file->Read(&value, 4);
        m_state = 0;
        m_backColor = value;
    }
}

// SYNTHETIC: RCRACERS 0x00448330
// TBIEditButton::`scalar deleting destructor'

// FUNCTION: RCRACERS 0x00448350
TBIEditButton::~TBIEditButton()
{
    DestroyControl(m_window);
}

// FUNCTION: RCRACERS 0x00448370
void TBIEditButton::CreateControl()
{
    RECT rect;

    if (!m_window && m_surface) {
        HWND parent = g_window;

        if (m_surface->GetWindow()) {
            parent = m_surface->GetWindow();
        }

        unsigned int style = m_style & 0x2ffeffff | (WS_CHILD | WS_VISIBLE | WS_TABSTOP);
        int x = m_x - m_surface->m_originX;
        int y = m_y - m_surface->m_originY;
        int width = m_width;
        int height = m_height;
        m_window = CreateWindowExA(0, "Edit", m_text, style, x, y, width, height, parent, (HMENU) m_id,
                                   g_instance, 0);
        if (m_window) {
            long proc = GetWindowLongA(m_window, GWL_WNDPROC);

            ATOM atom = AddAtomA("ToolboxDefaultEditProc");

            if (SetPropA(m_window, (LPCSTR) atom, (HANDLE) proc)) {
                SetWindowLongA(m_window, GWL_WNDPROC, (long) EditControlProc);
            }

            SendMessageA(m_window, EM_GETRECT, 0, (LPARAM) &rect);
            int border = (rect.top - rect.bottom + m_height) / 2;
            GetWindowRect(m_window, &rect);
            ScreenToClient(parent, (POINT*) &rect.left);
            ScreenToClient(parent, (POINT*) &rect.right);
            rect.bottom -= border;
            rect.top += border;
            MoveWindow(m_window, rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top, TRUE);
            EnableWindow(m_window, !(style & ES_READONLY));

            if (m_text) {
                SendMessageA(m_window, EM_SETLIMITTEXT, m_maxLength - 1, 0);
                SendMessageA(m_window, WM_SETTEXT, 0, (LPARAM) m_text);
            }
        }
    }
}

// FUNCTION: RCRACERS 0x00448510
void TBIEditButton::Draw()
{
    if (!m_window && !m_state) {
        CreateControl();
        m_state = 1;
    }

    TBIButton::Draw();

    if (m_window) {
        if (m_flags & 4) {
            ShowWindow(m_window, SW_HIDE);
            return;
        }

        ShowWindow(m_window, SW_SHOWNORMAL);
        unsigned int transparent = m_surface->SetMode(8);
        int color = m_surface->SetColor(m_backColor);
        m_surface->DrawRect(this);
        m_surface->SetColor(color);

        if (!transparent) {
            m_surface->ClearMode(8);
        }
    }
}

// FUNCTION: RCRACERS 0x004485b0
unsigned int TBIEditButton::OnInput(unsigned int p_input)
{
    if (p_input == 8) {
        DestroyControl(m_window);
        m_window = 0;
        return 0;
    }

    if (!m_window && !m_state) {
        CreateControl();
        m_state = 1;
    }

    if (!g_unk0x010dee00) {
        SetPointer(0, m_unk0x28);

        if (p_input & 2) {
            if (g_activeButton == this) {
                if (m_surface && ((TBWinBuffer*) m_surface)->m_window) {
                    if (g_unk0x010dbee4) {
                        EnableWindow(m_window, FALSE);
                        EnableWindow(m_window, TRUE);
                    }
                    else {
                        SetFocus(g_window);
                    }
                }
                else {
                    SetFocus(g_window);
                }

                p_input |= 0x200;
            }

            m_redraw = 1;
            g_activeButton = 0;
        }
        else if ((g_unk0x010dbf50 & 6) || (p_input & 4)) {
            if (!(p_input & 5)) {
                return OnInput(2);
            }

            HWND window = m_window;

            if (GetFocus() != window) {
                SetFocus(window);
                SendMessageA(m_window, EM_SETSEL, 0, -1);
            }

            g_activeButton = this;
            m_redraw = 1;
        }

        if (g_activeButton == this) {
            p_input |= 0x100;
        }
    }

    return p_input;
}

// FUNCTION: RCRACERS 0x004486e0
bool TBIEditButton::Save(TBFile* p_file)
{
    int created = m_state;
    m_state = 0;
    TBIButton::Save(p_file);
    m_state = created;
    int value = m_style;
    p_file->Write(&value, 4);
    value = m_textColor;
    p_file->Write(&value, 4);
    value = m_backColor;
    p_file->Write(&value, 4);
    return g_lastError != 4;
}

// FUNCTION: RCRACERS 0x00448760
LRESULT CALLBACK HandleEditMessage(HWND p_window, UINT p_message, WPARAM p_wParam, LPARAM p_lParam)
{
    switch (p_message) {
    case WM_CTLCOLOREDIT: {
        int id = GetDlgCtrlID((HWND) p_lParam);

        if (id) {
            TBIEditButton* button = (TBIEditButton*) FindButton(id, 0);

            if (button && button->m_type == 4 && button->m_surface && (button->m_textColor || button->m_backColor)) {
                HDC dc = (HDC) p_wParam;
                SelectPalette(dc, g_palette, FALSE);
                PALETTEENTRY color = PageColor(button->m_surface, button->m_backColor);

                if (!g_editBrush || color.peRed != g_editBrushColor.peRed
                    || color.peGreen != g_editBrushColor.peGreen || color.peBlue != g_editBrushColor.peBlue) {
                    if (g_editBrush) {
                        DeleteObject(g_editBrush);
                    }

                    g_editBrush = CreateSolidBrush(PALETTERGB(color.peRed, color.peGreen, color.peBlue));
                    g_editBrushColor = color;
                }

                SetBkColor(dc, PALETTERGB(color.peRed, color.peGreen, color.peBlue));

                color = PageColor(button->m_surface, button->m_textColor);

                SetTextColor(dc, PALETTERGB(color.peRed, color.peGreen, color.peBlue));
                return (LRESULT) g_editBrush;
            }
        }

        break;
    }

    case WM_COMMAND:
        switch (HIWORD(p_wParam)) {
        case EN_SETFOCUS: {
            int id = LOWORD(p_wParam);
            TBIButton* button = FindButton(id, 0);

            if (id && button && button->m_type == 4) {
                if (button->m_onClick) {
                    button->m_onClick(button, 4);
                }
                else {
                    button->OnInput(4);
                }
            }

            break;
        }

        case 0:
        case 1:
            if (g_activeButton && g_activeButton->m_type == 4
                && (LOWORD(p_wParam) == IDOK || LOWORD(p_wParam) == IDCANCEL)) {
                if (g_activeButton->m_onClick) {
                    g_activeButton->m_onClick(g_activeButton, 2);
                }
                else {
                    g_activeButton->OnInput(2);
                }

                if (g_activeButton) {
                    if (g_activeButton->m_onRelease) {
                        g_activeButton->m_onRelease(g_activeButton->m_id, 2);
                    }
                    else {
                        g_activeButton->OnRelease(2);
                    }
                }

                SendMessageA(p_window, WM_USER + 0x2000, LOWORD(p_wParam), 0);
            }

            break;

        case EN_KILLFOCUS: {
            int id = LOWORD(p_wParam);
            TBIButton* button = FindButton(id, 0);

            if (id && button && button == g_activeButton) {
                g_activeButton = 0;

                if (button->m_onRelease) {
                    button->m_onRelease(button->m_id, 0);
                }
                else {
                    button->OnRelease(0);
                }
            }

            if (g_editBrush) {
                DeleteObject(g_editBrush);
            }

            g_editBrush = 0;
            break;
        }

        case EN_CHANGE: {
            int id = LOWORD(p_wParam);
            TBIEditButton* button = (TBIEditButton*) FindButton(id, 0);

            if (id && button && button->m_type == 4 && button->m_window) {
                if (button->m_text) {
                    GetWindowTextA(button->m_window, button->m_text, button->m_maxLength);
                }

                if (button->m_flags & 0x80000000) {
                    if (button->m_onRelease) {
                        button->m_onRelease(button->m_id, 0);
                    }
                    else {
                        button->OnRelease(0);
                    }
                }
            }

            break;
        }
        }

        break;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x00448b60
void __fastcall SetEditColors(int p_id, int p_textColor, int p_backColor)
{
    TBIEditButton* button = (TBIEditButton*) FindButton(p_id, 0);

    if (button && (button->m_flags & 0x100) && button->m_type == 4) {
        button->m_textColor = p_textColor;
        button->m_backColor = p_backColor;

        if (button->m_window) {
            InvalidateRect(button->m_window, 0, FALSE);
        }

        button->m_redraw = 1;
    }
}

// FUNCTION: RCRACERS 0x00448bb0
void TBIEditButton::Move(int p_dx, int p_dy, unsigned char p_keepOrigin)
{
    m_x += p_dx;
    m_y += p_dy;

    if (!p_keepOrigin) {
        m_originX -= p_dx;
        m_originY -= p_dy;
    }

    if (m_window) {
        MoveWindow(m_window, m_x, m_y, m_width, m_height, TRUE);
    }
}

// FUNCTION: RCRACERS 0x00448c10
void TBIEditButton::Resize(int p_dx, int p_dy, unsigned char p_keepOrigin)
{
    m_width += p_dx;
    m_height += p_dy;

    if (m_window) {
        MoveWindow(m_window, m_x, m_y, m_width, m_height, TRUE);
    }
}

// FUNCTION: RCRACERS 0x00448c50
void TBIEditButton::Enable(unsigned char p_enable)
{
    if (!m_window && !m_state) {
        CreateControl();
        m_state = 1;
    }

    if (m_window) {
        EnableWindow(m_window, p_enable);
    }
}

// FUNCTION: RCRACERS 0x00448c90
int TBIEditButton::GetPropertyPage(PROPSHEETPAGEA* p_page)
{
    p_page->pszTemplate = "TBIEditButton";
    p_page->pfnDlgProc = EditPropertiesProc;
    p_page->pszIcon = "TBIEditButton";
    p_page->lParam = (LPARAM) this;
    return 1;
}

// FUNCTION: RCRACERS 0x00448cc0
int __fastcall ParseNumber(const char* p_text)
{
    int value = 0;

    if (!p_text) {
        return 0;
    }

    if (p_text[0] != '0' || tolower(p_text[1]) != 'x') {
        return StringToInt(p_text);
    }

    for (p_text += 2; *p_text; p_text++) {
        char digit = *p_text;
        value *= 16;

        if (digit >= '0' && digit <= '9') {
            value += digit - '0';
        }
        else if (digit >= 'a' && digit <= 'f') {
            value += digit - 'a' + 10;
        }
        else if (digit >= 'A' && digit <= 'F') {
            value += digit - 'A' + 10;
        }
        else {
            break;
        }
    }

    return value;
}

// FUNCTION: RCRACERS 0x00448d40
BOOL CALLBACK EditPropertiesProc(HWND p_dialog, UINT p_message, WPARAM p_wParam, LPARAM p_lParam)
{
    bool changed;

    switch (p_message) {
    case WM_NOTIFY:
        SetWindowLongA(p_dialog, DWL_MSGRESULT, 0);

        if (((NMHDR*) p_lParam)->code == PSN_APPLY && g_editChanged) {
            char text[0x40];
            GetDlgItemTextA(p_dialog, 0x2774, text, sizeof(text));
            int textColor = ParseNumber(text);
            GetDlgItemTextA(p_dialog, 0x2775, text, sizeof(text));
            SetEditColors(g_editedButton->m_id, textColor, ParseNumber(text));
            GetDlgItemTextA(p_dialog, 0x2778, text, sizeof(text));
            int style = ParseNumber(text);

            if (style != g_editedButton->m_style) {
                g_editedButton->m_style = style;
                DestroyWindow(g_editedButton->m_window);
                g_editedButton->m_window = 0;
                g_editedButton->CreateControl();
                g_editedButton->Enable(0);
            }

            g_editedButton->m_flags |= 2;
        }

        break;

    case WM_DESTROY: {
        TBWinBuffer* textPreview = FindWinBuffer(GetDlgItem(p_dialog, 0x2776));

        if (textPreview) {
            delete textPreview;
        }

        TBWinBuffer* backPreview = FindWinBuffer(GetDlgItem(p_dialog, 0x2777));

        if (backPreview) {
            delete backPreview;
        }

        break;
    }

    case WM_INITDIALOG: {
        g_editedButton = (TBIEditButton*) ((PROPSHEETPAGEA*) p_lParam)->lParam;
        SetDlgItemInt(p_dialog, 0x2774, g_editedButton->m_textColor, FALSE);
        SetDlgItemInt(p_dialog, 0x2775, g_editedButton->m_backColor, FALSE);
        TBWinBuffer* window = FindWinBuffer(g_window);
        int bits = window->m_bytesPerPixel << 3;

        TBWinBuffer* textPreview = new TBWinBuffer(GetDlgItem(p_dialog, 0x2776), bits, 1);

        if (window->m_palette) {
            textPreview->SetPalette(window->m_palette);
        }

        textPreview->SetMode(8);
        textPreview->SetColor(g_editedButton->m_textColor);
        TBRect textRect(0, 0, textPreview->m_width, textPreview->m_height);
        textPreview->DrawRect(&textRect);

        TBWinBuffer* backPreview = new TBWinBuffer(GetDlgItem(p_dialog, 0x2777), bits, 1);

        if (window->m_palette) {
            backPreview->SetPalette(window->m_palette);
        }

        backPreview->SetMode(8);
        backPreview->SetColor(g_editedButton->m_backColor);
        TBRect backRect(0, 0, backPreview->m_width, backPreview->m_height);
        backPreview->DrawRect(&backRect);

        char style[0x40];
        sprintf(style, "0x%08x", g_editedButton->m_style);
        SetDlgItemTextA(p_dialog, 0x2778, style);

        for (int i = 0; i < 8; i++) {
            CheckDlgButton(p_dialog, g_editStyles[i].m_control,
                           (g_editedButton->m_style & g_editStyles[i].m_style) != 0);
        }

        g_editChanged = 0;
        break;
    }

    case WM_LBUTTONDBLCLK: {
        int x = LOWORD(p_lParam);
        int y = HIWORD(p_lParam);
        POINT point;
        point.x = x;
        point.y = y;
        ClientToScreen(p_dialog, &point);
        RECT rect;
        GetClientRect(GetDlgItem(p_dialog, 0x2776), &rect);
        ClientToScreen(GetDlgItem(p_dialog, 0x2776), (POINT*) &rect);

        if (point.x >= rect.left && point.x < rect.right + rect.left && point.y >= rect.top
            && point.y < rect.bottom + rect.top) {
            SendMessageA(p_dialog, WM_COMMAND, 0x2776, 0);
        }

        point.x = x;
        point.y = y;
        ClientToScreen(p_dialog, &point);
        GetClientRect(GetDlgItem(p_dialog, 0x2777), &rect);
        ClientToScreen(GetDlgItem(p_dialog, 0x2777), (POINT*) &rect);

        if (point.x >= rect.left && point.x < rect.right + rect.left && point.y >= rect.top
            && point.y < rect.bottom + rect.top) {
            SendMessageA(p_dialog, WM_COMMAND, 0x2777, 0);
        }

        break;
    }

    case WM_PAINT:
    case WM_CTLCOLORSTATIC:
        PostMessageA(p_dialog, WM_COMMAND, 0x2774, 0);
        PostMessageA(p_dialog, WM_COMMAND, 0x2775, 0);
        break;

    case WM_COMMAND:
        switch (LOWORD(p_wParam)) {
        case 0x2778: {
            char text[0x41];
            GetDlgItemTextA(p_dialog, 0x2778, text, sizeof(text));
            changed = ParseNumber(text) != g_editedButton->m_style;
            break;
        }

        case 0x2774: {
            char text[0x40];
            GetDlgItemTextA(p_dialog, 0x2774, text, sizeof(text));
            int color = ParseNumber(text);
            changed = color != g_editedButton->m_textColor;
            TBWinBuffer* preview = FindWinBuffer(GetDlgItem(p_dialog, 0x2776));

            if (preview) {
                preview->SetColor(color);
                TBRect rect(0, 0, preview->m_width, preview->m_height);
                preview->DrawRect(&rect);
                TBRect shown(0, 0, preview->m_width, preview->m_height);
                preview->Show(&shown);
            }

            break;
        }

        case 0x2775: {
            char text[0x40];
            GetDlgItemTextA(p_dialog, 0x2775, text, sizeof(text));
            int color = ParseNumber(text);
            changed = color != g_editedButton->m_backColor;
            TBWinBuffer* preview = FindWinBuffer(GetDlgItem(p_dialog, 0x2777));

            if (preview) {
                if (!color && !g_editedButton->m_textColor) {
                    color = preview->m_bytesPerPixel != 1 ? 0xffff : 0xff;
                }

                preview->SetColor(color);
                TBRect rect(0, 0, preview->m_width, preview->m_height);
                preview->DrawRect(&rect);
                TBRect shown(0, 0, preview->m_width, preview->m_height);
                preview->Show(&shown);
            }

            break;
        }

        case 0x2776:
        case 0x2777: {
            int control;
            int oldColor;

            if (p_wParam == 0x2776) {
                control = 0x2774;
                oldColor = g_editedButton->m_textColor;
            }
            else {
                control = 0x2775;
                oldColor = g_editedButton->m_backColor;
            }

            char text[0x40];
            GetDlgItemTextA(p_dialog, control, text, sizeof(text));
            int color = ParseNumber(text);
            COLORREF customColors[16];

            for (int i = 0; i < 16; i++) {
                customColors[i] = RGB(255, 255, 255);
            }

            TBWinBuffer* window = FindWinBuffer(g_window);
            PALETTEENTRY entry;

            if (window->m_bytesPerPixel == 2) {
                SplitColor16(entry, color);
            }
            else {
                entry = ((PALETTEENTRY*) window->m_palette->m_colors)[color & 0xff];
            }

            CHOOSECOLORA choose;
            memset(&choose, 0, sizeof(choose));
            choose.rgbResult = 0;
            customColors[0] = RGB(entry.peRed, entry.peGreen, entry.peBlue);
            choose.lStructSize = sizeof(choose);
            choose.hwndOwner = g_window;
            choose.lpCustColors = customColors;

            if (!ChooseColorA(&choose)) {
                return 0;
            }

            entry = *(PALETTEENTRY*) &choose.rgbResult;

            if (window->m_bytesPerPixel == 2) {
                color = ((((entry.peRed & 0xf8) | 0x200) << 5 | (entry.peGreen & 0xf8)) << 2) | (entry.peBlue >> 3);
            }
            else {
                color = window->m_palette->FindNearest(&entry, 0, 0x100);
            }

            changed = color != oldColor;

            if (window->m_bytesPerPixel == 2) {
                sprintf(text, "0x%04x", color);
            }
            else {
                sprintf(text, "%d", color);
            }

            SetDlgItemTextA(p_dialog, control, text);
            break;
        }

        default: {
            int i;

            for (i = 0; i < 8; i++) {
                if (LOWORD(p_wParam) == g_editStyles[i].m_control) {
                    break;
                }
            }

            if (i == 8) {
                return 0;
            }

            char text[0x41];
            GetDlgItemTextA(p_dialog, 0x2778, text, sizeof(text));
            sprintf(text, "0x%08x", ParseNumber(text) ^ g_editStyles[i].m_style);
            SetDlgItemTextA(p_dialog, 0x2778, text);
            changed = 1;
            break;
        }
        }

        if (changed) {
            SendMessageA(GetParent(p_dialog), PSM_CHANGED, (WPARAM) p_dialog, 0);
            g_editChanged = 1;
        }

        break;
    }

    return 0;
}

// the edit control with Return, Escape and Tab left to the game
// FUNCTION: RCRACERS 0x004496a0
LRESULT CALLBACK EditControlProc(HWND p_window, UINT p_message, WPARAM p_wParam, LPARAM p_lParam)
{
    switch (p_message) {
    case WM_KILLFOCUS:
        if (!p_wParam) {
            SetFocus(GetParent(p_window));
        }

        break;

    case WM_GETDLGCODE:
        return DLGC_WANTALLKEYS;

    case WM_KEYDOWN:
    case WM_KEYUP:
    case WM_CHAR:
        HandleKeyMessage(p_window, p_message, p_wParam, p_lParam);

        if (p_wParam == VK_TAB || p_wParam == VK_RETURN || p_wParam == VK_ESCAPE) {
            return 0;
        }

        break;
    }

    ATOM atom = FindAtomA("ToolboxDefaultEditProc");
    return CallWindowProcA((WNDPROC) GetPropA(p_window, (LPCSTR) atom), p_window, p_message, p_wParam, p_lParam);
}
