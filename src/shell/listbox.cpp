// the list boxes of the shell
#include "chaos/misc/error.h"
#include "shell/controls.h"
#include "shell/listbox.h"
#include "shell/updates.h"
#include "chaos/input/mouse.h"
#include "chaos/io/tbresource.h"

int __fastcall CompareText(const char* p_a, const char* p_b);              // 0x43c740
struct FontName {
    const char* Get(); // 0x440130
};

struct DirtyList {
    void Add(int p_x, int p_y, int p_width, int p_height, const TBRect* p_clip); // 0x43ef40
};
const char* __fastcall MakeRelativePath(const char* p_from, const char* p_path); // 0x43fe20

// FUNCTION: RCRACERS 0x00407d60
const char* MyStringListBox::GetText(int p_index)
{
    if (m_getText) {
        return m_getText(p_index);
    }

    return GetTableString(m_firstString + p_index);
}

// FUNCTION: RCRACERS 0x00407d90
int MyStringListBox::FindText(const char* p_text)
{
    if (m_findText) {
        return m_findText(p_text);
    }

    if (p_text) {
        for (int i = 0; i < m_count; i++) {
            if (!CompareText(p_text, GetTableString(m_firstString + i))) {
                return i;
            }
        }
    }

    return -1;
}

// cuts p_rect down to the part inside p_clip
inline void ClipTo(TBRect& p_rect, const TBRect* p_clip)
{
    if (p_clip->m_x > p_rect.m_x) {
        p_rect.m_width += p_rect.m_x - p_clip->m_x;
        p_rect.m_x = p_clip->m_x;
    }
    if (p_clip->m_width + p_clip->m_x < p_rect.m_width + p_rect.m_x) {
        p_rect.m_width = p_clip->m_width - p_rect.m_x + p_clip->m_x;
    }
    if (p_clip->m_y > p_rect.m_y) {
        p_rect.m_height += p_rect.m_y - p_clip->m_y;
        p_rect.m_y = p_clip->m_y;
    }
    if (p_clip->m_height + p_clip->m_y < p_rect.m_height + p_rect.m_y) {
        p_rect.m_height = p_clip->m_height - p_rect.m_y + p_clip->m_y;
    }
}

// FUNCTION: RCRACERS 0x00407df0
int MyStringListBox::DrawItem(int p_index, int p_state)
{
    TBRect rect;
    TBRect clip;

    if (p_index >= 0 && p_index < m_count) {
        if (p_state & 0x10) {
            if (m_backColor != -1) {
                unsigned int mode = ((TBBuffer*) g_winBuffer)->SetMode(8);
                int color = ((TBBuffer*) g_winBuffer)->SetColor(m_backColor);
                ((TBBuffer*) g_winBuffer)->DrawRect(this);
                ((TBBuffer*) g_winBuffer)->SetColor(color);
                ((TBBuffer*) g_winBuffer)->SetMode(mode);
                return 1;
            }

            ((TBBuffer*) g_winBuffer)->GetClip(&clip);
            ((TBBuffer*) g_winBuffer)->SetClip(this);

            if (!m_frameCount) {
                m_unk0x5c = 0;
            }

            TBIButton::Draw();
        }
        else {
            const char* text = GetText(p_index);

            if (!text || !m_font) {
                return 0;
            }

            GetItemRect(p_index, &rect);
            ((TBBuffer*) g_winBuffer)->GetClip(&clip);

            ClipTo(rect, &clip);

            const TBRect* box = this;

            if (box->m_x > rect.m_x) {
                rect.m_width += rect.m_x - box->m_x;
                rect.m_x = box->m_x;
            }

            if (box->m_width + box->m_x < rect.m_width + rect.m_x) {
                rect.m_width = box->m_width - rect.m_x + box->m_x;
            }

            if (box->m_y > rect.m_y) {
                rect.m_height += rect.m_y - box->m_y;
                rect.m_y = box->m_y;
            }

            if (box->m_height + box->m_y < rect.m_height + rect.m_y) {
                rect.m_height = box->m_height - rect.m_y + box->m_y;
            }

            if (rect.m_width <= 0 || rect.m_height <= 0) {
                return 1;
            }

            ((TBBuffer*) g_winBuffer)->SetClip(&rect);

            int previous;
            if ((p_state & 8) && m_backColor >= 0) {
                previous = ((TBBuffer*) g_winBuffer)->SetColor(m_backColor);
            }
            else if ((p_state & 1) && m_hoverColor >= 0) {
                previous = ((TBBuffer*) g_winBuffer)->SetColor(m_hoverColor);
            }
            else if ((p_state & 2) && m_selectedColor >= 0) {
                previous = ((TBBuffer*) g_winBuffer)->SetColor(m_selectedColor);
            }
            else if ((p_state & 4) && m_bothColor >= 0) {
                previous = ((TBBuffer*) g_winBuffer)->SetColor(m_bothColor);
            }
            else {
                previous = ((TBBuffer*) g_winBuffer)->SetColor(m_textColor);
            }

            if (p_state & 8) {
                if (m_backColor != -1) {
                    ((TBBuffer*) g_winBuffer)->DrawRect(&rect);
                }
                else {
                    TBIButton::Draw();
                }
            }
            else {
                m_font->DrawAt(text, rect.m_x, rect.m_y, -1);

                if (g_winBuffer->m_updates) {
                    ((DirtyList*) g_winBuffer->m_updates)->Add(rect.m_x, rect.m_y, rect.m_width, rect.m_height, 0);
                }
            }

            ((TBBuffer*) g_winBuffer)->SetColor(previous);
        }

        ((TBBuffer*) g_winBuffer)->SetClip(&clip);
        return 1;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x00408150
int MyStringListBox::GetItemRect(int p_index, TBRect* p_rect)
{
    if (m_font && p_index >= m_top && p_index < m_count) {
        const char* text = GetText(p_index);

        if (text) {
            int height = m_font->GetHeight(text, -1);
            p_rect->m_height = height;
            p_rect->m_width = m_width;
            p_rect->m_x = m_x;
            p_rect->m_y = (p_index - m_top) * height + m_y;
            return 1;
        }
    }

    return 0;
}

// FUNCTION: RCRACERS 0x004081c0
MyListBox::MyListBox(TBIPage* p_page, int p_type, TBFile* p_file) : TBIButton(p_page, p_type, p_file)
{
    memset(&m_count, 0, 10 * sizeof(int));
    m_drawnSelected = -10;
    m_hover = m_drawnHover = m_drawnTop = -1;
    m_selected = -10;
    m_flags |= 1;
}

// FUNCTION: RCRACERS 0x00408230
int MyListBox::Select(int p_index)
{
    m_selected = p_index;
    m_drawnRedraw = ++m_redraw;

    if (p_index >= 0 && p_index < m_count) {
        if (p_index < m_top) {
            m_top = p_index;
        }

        if (p_index >= m_top + m_pageSize) {
            m_top = p_index - m_pageSize + 1;
        }

        if (m_drawnSelected == m_hover) {
            m_drawnHover = -1;
        }

        return 1;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x004082a0
unsigned int MyListBox::OnInput(unsigned int p_input)
{
    TBRect rect;

    m_hover = -1;

    if ((p_input & 1) && (g_unk0x010dbf50 & 6)) {
        p_input |= 0x300;
    }

    if (p_input & 1) {
        for (int i = m_top; i < m_top + m_shown; i++) {
            GetItemRect(i, &rect);

            if (g_mouseX >= rect.m_x && g_mouseX <= rect.m_width + rect.m_x && g_mouseY >= rect.m_y &&
                g_mouseY <= rect.m_height + rect.m_y) {
                if (g_unk0x010dbf50 & 6) {
                    m_selected = i;
                }

                m_hover = i;
                break;
            }
        }
    }

    if (m_drawnSelected != m_selected || m_drawnHover != m_hover) {
        m_drawnRedraw = ++m_redraw;
    }

    return p_input;
}

// FUNCTION: RCRACERS 0x004083b0
void MyListBox::Draw()
{
    TBRect rect;

    if (!(m_flags & 4) && m_surface && m_file) {
        if (m_top == m_drawnTop && m_redraw != m_drawnRedraw) {
            if (m_drawnHover != m_hover) {
                DrawItem(m_drawnHover, 8);
                if (m_drawnHover != m_selected) {
                    DrawItem(m_drawnHover, 0);
                }
                else {
                    DrawItem(m_drawnHover, 2);
                }

                DrawItem(m_hover, 8);

                if (m_hover == m_selected) {
                    DrawItem(m_hover, 4);
                }
                else {
                    DrawItem(m_hover, 1);
                }

                m_drawnHover = m_hover;
            }

            if (m_drawnSelected != m_selected) {
                DrawItem(m_drawnSelected, 8);
                DrawItem(m_drawnSelected, 0);
                DrawItem(m_selected, 8);
                if (m_hover == m_selected) {
                    DrawItem(m_selected, 4);
                }
                else {
                    DrawItem(m_selected, 2);
                }

                m_drawnSelected = m_selected;
            }
        }
        else {
            if (m_redraw != m_drawnRedraw) {
                m_drawnTop = m_top;
            }

            m_drawnRedraw = m_redraw;
            DrawItem(0, 0x10);

            int height = 0;
            int i = m_top;

            for (m_shown = 0; i < m_count && height < m_height; m_shown++, i++) {
                GetItemRect(i, &rect);

                if (i == m_selected) {
                    if (i == m_hover) {
                        DrawItem(i, 4);
                    }
                    else {
                        DrawItem(i, 2);
                    }
                }
                else if (i == m_hover) {
                    DrawItem(i, 1);
                }
                else {
                    DrawItem(i, 0);
                }

                height += rect.m_height;
            }

            m_drawnSelected = m_selected;
            m_drawnHover = m_hover;
        }
    }
}

// FUNCTION: RCRACERS 0x004085d0
bool MyStringListBox::Save(TBFile* p_file)
{
    int state = m_state;
    m_state = 0;
    TBIButton::Save(p_file);
    m_state = state;

    WriteInt(p_file, m_textColor);
    WriteInt(p_file, m_selectedColor);
    WriteInt(p_file, m_hoverColor);
    WriteInt(p_file, m_bothColor);
    WriteInt(p_file, m_backColor);
    WriteInt(p_file, m_firstString);

    const char* path = "";
    TBText* table = FindStringTable(m_firstString);

    if (table) {
        path = ((TBResource*) table)->GetPath();
    }

    const char* relative = MakeRelativePath(0, path);
    p_file->WriteString(relative, 0x104);

    int type = GetFontType();
    path = "";

    if (m_font) {
        if (type == 1) {
            TBFont* font = ((TBFontTextControl*) (TBTextControl*) m_font)->m_font;

            if (font) {
                path = ((TBResource*) font)->GetPath();
            }
        }
        else if (type == 2) {
            void* font = ((TBFontTextControl*) (TBTextControl*) m_font)->m_font;

            if (font) {
                path = ((TBResource*) font)->GetPath();
            }
        }
    }

    WriteInt(p_file, type);
    relative = MakeRelativePath(0, path);
    p_file->WriteString(relative, 0x104);
    return g_lastError != 4;
}
