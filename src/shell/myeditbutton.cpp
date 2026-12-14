#include <windows.h>
#include <mmsystem.h>

#include "chaos/io/bfile.h"
#include "chaos/misc/error.h"
#include "shell/menulib.h"
#include "shell/myeditbutton.h"
#include "chaos/input/mouse.h"
#include "chaos/io/tbresource.h"

extern int g_pressedKey; // 0x10dbf74

TBIButton* __fastcall FindEditButton(int p_id);                                  // 0x43d4f0
int __fastcall SetCursorShape(HCURSOR p_cursor, int p_priority);                 // 0x4393a0
const char* __fastcall MakeRelativePath(const char* p_base, const char* p_path); // 0x43fe20

struct FontName {
    const char* Get(); // 0x440130, the file of the font
};

// what a window collects of the areas to copy to the screen
struct DirtyList {
    void Add(int p_x, int p_y, int p_width, int p_height, const TBRect* p_clip); // 0x43ef40
};

struct DirtyBuffer {
    char m_unk0x00[0x18];
    DirtyList* m_dirty; // 0x18
    char m_unk0x1c[0x2c];
    unsigned char m_unk0x48; // 0x10 = collects
};

// FUNCTION: RCRACERS 0x00406760
MyEditButton::MyEditButton(TBIPage* p_page, int p_type, TBFile* p_file) : TBIButton(p_page, p_type, p_file)
{
    memset(&m_text, 0, 0x3c);
    m_marginY = 0;
    m_flags |= 0x80000001;
    m_marginX = 3;
    m_backColor = 0xff;
    m_selBackColor = 0xfe;
    m_selTextColor = 0xfc;
    m_cursorColor = 0xfd;
}

// SYNTHETIC: RCRACERS 0x004067e0
// MyEditButton::`scalar deleting destructor'

// FUNCTION: RCRACERS 0x00406800
void MyEditButton::SetFont(int p_type, const char* p_name)
{
    if (p_type == 1) {
        m_font = new TBFontTextControl(0);
        TBFont* font = 0;
        if (m_flags & 0x80000000) {
            font = LoadFont(p_name);
            if (!font) {
                font = LoadFont(GetFileName(p_name));
            }
        }
        if (m_font && font) {
            ((TBFontTextControl*) m_font)->m_font = font;
            m_state |= 0x80000000;
        }
    } else if (p_type == 2) {
        m_font = new TBBitmapTextControl(0);
        TBBitmapFont* font = 0;
        if (m_flags & 0x80000000) {
            font = LoadBitmapFont(p_name, 0);
        }
        if (m_font && font) {
            m_state |= 0x80000000;
            ((TBBitmapTextControl*) m_font)->m_font = font;
        }
    }
}

// FUNCTION: RCRACERS 0x00406960
int MyEditButton::GetFontType()
{
    int type = 0;
    if (m_font) {
        if (dynamic_cast<TBFontTextControl*>(m_font)) {
            type = 1;
        } else {
            type = dynamic_cast<TBBitmapTextControl*>(m_font) ? 2 : type;
        }
    }
    return type;
}

// FUNCTION: RCRACERS 0x004069c0
MyEditButton::~MyEditButton()
{
    if (m_font) {
        if (dynamic_cast<TBFontTextControl*>(m_font)) {
            TBFont* font = ((TBFontTextControl*) m_font)->m_font;
            if (font && (m_state & 0x80000000)) {
                font->Release();
            }
        } else if (dynamic_cast<TBBitmapTextControl*>(m_font)) {
            TBBitmapFont* font = ((TBBitmapTextControl*) m_font)->m_font;
            if (font && (m_state & 0x80000000)) {
                font->Release();
            }
        }
        delete m_font;
    }
}

// FUNCTION: RCRACERS 0x00406a80
void MyEditButton::Draw()
{
    TBIButton::Draw();
    // declared this early, the additions with the margin take their operands in the order of the original
    int& marginY = m_marginY;
    if (!(m_flags & 4)) {
        unsigned int mode = m_surface->SetMode(8);
        int color = m_surface->SetColor(m_backColor);
        if (m_backColor >= 0) {
            m_surface->DrawRect(this);
        }

        if (m_text && m_font) {
            m_font->m_flags = 0;
            if (m_editFlags & 4) {
                m_font->m_flags |= 1;
                if (m_editFlags & 0x80) {
                    m_font->m_flags |= 2;
                }
            }
            if (m_editFlags & 6) {
                if (m_editFlags & 8) {
                    m_font->m_flags |= 8;
                }
                if (m_editFlags & 0x20) {
                    m_font->m_flags |= 0x10;
                }
                if (m_editFlags & 0x10) {
                    m_font->m_flags |= 0x20;
                }
                if (m_editFlags & 0x40) {
                    m_font->m_flags |= 4;
                }
                m_font->m_x = m_x;
                m_font->m_y = m_y;
                m_font->m_width = m_width;
                m_font->m_height = m_height;
                m_font->m_text = m_text;
            }

            if (m_editFlags & 1) {
                if (!(m_editFlags & 0x100)) {
                    m_firstChar = 0;
                }
                int last = GetLastVisibleChar();
                if (m_selStart != m_cursor) {
                    int from = m_selStart < m_cursor ? m_selStart : m_cursor;
                    int to = m_selStart > m_cursor ? m_selStart : m_cursor;
                    from = from > m_firstChar ? from : m_firstChar;
                    to = to < last ? to : last;
                    if (m_selBackColor >= 0) {
                        m_surface->SetColor(m_selBackColor);
                        TBRect rect;
                        rect.m_x = GetCharX(from) + m_x;
                        rect.m_y = m_marginY + m_y;
                        rect.m_width = GetCharX(to) + (m_x - rect.m_x);
                        rect.m_height = m_font->GetHeight(m_text, -1);
                        m_surface->DrawRect(&rect);
                    }
                    DrawRange(m_text + m_firstChar, m_text + from, m_x + m_marginX, m_y + marginY, m_textColor);
                    DrawRange(m_text + from, m_text + to, GetCharX(from) + m_x, marginY + m_y,
                              m_selTextColor >= 0 ? m_selTextColor : m_textColor);
                    DrawRange(m_text + to, m_text + last, GetCharX(to) + m_x, m_y + marginY, m_textColor);
                } else {
                    DrawRange(m_text + m_firstChar, m_text + last, m_x + m_marginX, m_y + marginY, m_textColor);
                }

                if (m_state & 0x20000000) {
                    m_surface->SetColor(m_cursorColor >= 0 ? m_cursorColor : m_textColor);
                    ((MyTextControl*) m_font)
                        ->DrawString("|", m_x - ((MyTextControl*) m_font)->GetCharWidth('|') / 2 + GetCharX(m_cursor),
                                     m_y + marginY, -1);
                }
            } else {
                m_surface->SetColor(m_textColor);
                m_font->Draw();
                DirtyBuffer* buffer = (DirtyBuffer*) m_surface;
                if (buffer->m_dirty && (buffer->m_unk0x48 & 0x10)) {
                    TBRect* rect = this;
                    buffer->m_dirty->Add(rect->m_x, rect->m_y, rect->m_width, rect->m_height, 0);
                }
            }

            m_surface->ClearMode(8);
            m_surface->SetMode(mode);
            m_surface->SetColor(color);
        }
    }
}

// FUNCTION: RCRACERS 0x00406e40
void MyEditButton::DrawRange(const char* p_begin, char* p_end, int p_x, int p_y, int p_color)
{
    m_surface->SetColor(p_color);
    char c = *p_end;
    *p_end = 0;
    ((MyTextControl*) m_font)->DrawString(p_begin, p_x, p_y, -1);
    *p_end = c;
}

// FUNCTION: RCRACERS 0x00406e80
int MyEditButton::GetCharX(int p_index)
{
    char c = m_text[p_index];
    m_text[p_index] = 0;
    int width = ((TBFontTextControl*) m_font)->m_font->GetWidth(m_text + m_firstChar, -1, 1);
    m_text[p_index] = c;
    return m_marginX + width;
}

// FUNCTION: RCRACERS 0x00406ed0
int MyEditButton::GetLastVisibleChar()
{
    int i = m_firstChar;
    while (m_text[i] && GetCharX(i + 1) <= m_width - m_marginX) {
        i++;
    }
    return i;
}

// FUNCTION: RCRACERS 0x00406f10
int MyEditButton::GetCharAt(int p_x)
{
    int left = GetCharX(m_firstChar);
    int i = m_firstChar;
    while (m_text[i]) {
        int right = GetCharX(i + 1);
        if ((right + left) / 2 >= p_x) {
            break;
        }
        if (right > m_width - m_marginX) {
            return i;
        }
        i++;
        left = right;
    }
    return i;
}

// FUNCTION: RCRACERS 0x00406f70
void MyEditButton::ScrollToCursor()
{
    if (m_editFlags & 0x100) {
        if (m_cursor < m_firstChar) {
            m_firstChar = m_cursor;
        }
        while (m_cursor > GetLastVisibleChar() && m_text[m_firstChar]) {
            m_firstChar++;
        }
    } else {
        while (m_cursor > GetLastVisibleChar()) {
            m_cursor--;
        }
    }
}

// FUNCTION: RCRACERS 0x00407670
unsigned int MyEditButton::OnInput(unsigned int p_input)
{
    if (!m_text || !(m_editFlags & 1)) {
        return 0;
    }

    if (p_input & 2) {
        if (g_activeButton == this) {
            p_input |= 0x200;
            g_activeButton = 0;
        }
        m_redraw = 1;
        m_state &= ~0x20000000;
        m_cursor = m_selStart;
    } else if ((g_unk0x010dbf50 & 6) || (p_input & 4)) {
        if (!(p_input & 5)) {
            return OnInput(2);
        }
        g_activeButton = this;
        m_redraw = 1;
        p_input |= 0x200;
        if (p_input & 4) {
            m_selStart = 0;
            m_cursor = GetLastVisibleChar();
        }
    }

    if (g_activeButton == this) {
        if (g_unk0x010dbf50 & 4) {
            // selects the word under the pointer
            int hit = GetCharAt(g_mouseX - m_x);
            m_cursor = 0;
            m_selStart = 0;
            for (int i = 0; m_text[i]; i++) {
                if (m_text[i] > ' ') {
                    if (i > hit && m_cursor) {
                        break;
                    }
                    m_selStart = i;
                    int j = i + 1;
                    while (m_text[j]) {
                        if (m_text[j] <= ' ' && m_text[j + 1] > ' ') {
                            break;
                        }
                        j++;
                    }
                    m_cursor = j + 1;
                    if (j >= hit) {
                        break;
                    }
                }
            }
            m_redraw = 1;
            m_blinkStart = timeGetTime();
            m_state |= 0x40000000;
        }

        if ((m_state & 0x40000000) && (g_unk0x010dbf50 & 1)) {
            g_unk0x010dbf50 = 0;
        } else {
            m_state &= ~0x40000000;
        }

        if (g_unk0x010dbf50 & 2) {
            if (g_unk0x010dbf50 & 1) {
                m_blinkStart = timeGetTime();
                m_selStart = GetCharAt(g_mouseX - m_x);
            }
        }
        if (g_unk0x010dbf50 & 1) {
            m_cursor = GetCharAt(g_mouseX - m_x);
            m_redraw = 1;
        }

        if (g_unk0x010dbf64 || g_pressedKey) {
            OnKey(g_unk0x010dbf64, g_pressedKey);
        }

        if ((timeGetTime() - m_blinkStart) % 1000 < 500) {
            if (!(m_state & 0x20000000)) {
                m_state |= 0x20000000;
                m_redraw = 1;
            }
        } else if (m_state & 0x20000000) {
            m_state &= ~0x20000000;
            m_redraw = 1;
        }

        p_input |= 0x100;
        TBIButton::OnInput(0);
    }

    if ((p_input & 1) && !m_unk0x2c) {
        SetCursorShape(LoadCursorA(0, IDC_IBEAM), m_unk0x28);
    }

    return p_input;
}

// FUNCTION: RCRACERS 0x004078e0
bool MyEditButton::Save(TBFile* p_file)
{
    int state = m_state;
    m_state = 0;
    TBIButton::Save(p_file);
    m_state = state;
    int value = m_editFlags;
    p_file->Write(&value, 4);
    value = m_textColor;
    p_file->Write(&value, 4);
    value = m_backColor;
    p_file->Write(&value, 4);
    value = m_selTextColor;
    p_file->Write(&value, 4);
    value = m_selBackColor;
    p_file->Write(&value, 4);
    value = m_cursorColor;
    p_file->Write(&value, 4);
    value = m_maxLength;
    p_file->Write(&value, 4);

    int type = GetFontType();
    const char* name = "";
    if (m_font) {
        if (type == 1) {
            TBFont* font = ((TBFontTextControl*) m_font)->m_font;
            if (font) {
                name = ((TBResource*) font)->GetPath();
            }
        } else if (type == 2) {
            TBBitmapFont* font = ((TBBitmapTextControl*) m_font)->m_font;
            if (font) {
                name = ((TBResource*) font)->GetPath();
            }
        }
    }
    value = type;
    p_file->Write(&value, 4);
    const char* path = MakeRelativePath(0, name);
    p_file->WriteString(path, 0x104);
    p_file->WriteString(m_text, m_maxLength);
    return g_lastError != 4;
}

// FUNCTION: RCRACERS 0x00407a30
void __fastcall SetEditText(int p_id, char* p_text, int p_maxLength)
{
    TBIButton* button = FindEditButton(p_id);
    if (button) {
        MyEditButton* edit = dynamic_cast<MyEditButton*>(button);
        if (edit) {
            ((MyEditButton*) button)->m_text = p_text;
            ((MyEditButton*) button)->m_maxLength = p_maxLength;
            button->m_redraw = 1;
        }
    }
}

// FUNCTION: RCRACERS 0x00407a80
void __fastcall SetEditColors(int p_id, int p_textColor, int p_backColor, int p_selTextColor, int p_selBackColor,
                              int p_cursorColor)
{
    TBIButton* button = FindEditButton(p_id);
    if (button) {
        MyEditButton* edit = dynamic_cast<MyEditButton*>(button);
        if (edit) {
            ((MyEditButton*) button)->m_selTextColor = p_selTextColor;
            ((MyEditButton*) button)->m_textColor = p_textColor;
            ((MyEditButton*) button)->m_selBackColor = p_selBackColor;
            ((MyEditButton*) button)->m_backColor = p_backColor;
            ((MyEditButton*) button)->m_cursorColor = p_cursorColor;
            button->m_redraw = 1;
        }
    }
}

// FUNCTION: RCRACERS 0x00407af0
int __fastcall SetEditFlags(int p_id, int p_flags)
{
    TBIButton* button = FindEditButton(p_id);
    if (button) {
        MyEditButton* edit = dynamic_cast<MyEditButton*>(button);
        if (edit) {
            int old = ((MyEditButton*) button)->m_editFlags;
            ((MyEditButton*) button)->m_editFlags = p_flags;
            return old;
        }
    }
    return 0;
}

// FUNCTION: RCRACERS 0x00407b30
void __fastcall SetEditMargins(int p_id, int p_marginX, int p_marginY)
{
    TBIButton* button = FindEditButton(p_id);
    if (button) {
        MyEditButton* edit = dynamic_cast<MyEditButton*>(button);
        if (edit) {
            ((MyEditButton*) button)->m_marginX = p_marginX;
            ((MyEditButton*) button)->m_marginY = p_marginY;
        }
    }
}
