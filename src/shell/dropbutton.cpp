// DropButton, a button that opens a list with a scroll bar

#include <windows.h>

#include "shell/dropbutton.h"
#include "chaos/input/mouse.h"

// GLOBAL: RCRACERS 0x0046fcfc
int g_lastScrollStep;

// FUNCTION: RCRACERS 0x00403570
DropButton::DropButton(TBIPage* p_page, int p_type, TBFile* p_file)
    : TBIButton(p_page, p_type, p_file), m_hasText(0), m_userData(0)
{
    memset(&m_visibleLines, 0, 0xc4);
    int lineHeight = m_height - 2;

    ((PictureFile*) p_file)->m_frames->GetRect(m_firstFrame, &m_buttonRect);
    ((PictureFile*) p_file)->m_frames->GetRect(m_firstFrame + 1, &m_listRect);
    m_buttonRect.m_x += m_x + m_originX;
    m_buttonRect.m_y += m_y + m_originY;
    m_listRect.m_x += m_x + m_originX;
    m_listRect.m_y += m_y + m_originY;

    int size = (int) (m_buttonRect.m_height * 0.667);
    m_visibleLines = (m_listRect.m_height + lineHeight - 1) / lineHeight - 1;

    m_arrowRect.m_x = m_buttonRect.m_width - size + m_buttonRect.m_x;
    m_thumbRect.m_x = m_barRect.m_x = m_downRect.m_x = m_upRect.m_x = m_arrowRect.m_x;
    m_arrowRect.m_y = m_buttonRect.m_y;
    m_upRect.m_y = m_buttonRect.m_y + m_buttonRect.m_height;
    m_downRect.m_y = m_listRect.m_height - m_buttonRect.m_height + m_listRect.m_y;
    m_barRect.m_y = m_upRect.m_y + m_buttonRect.m_height;
    m_thumbRect.m_y = m_upRect.m_y + m_buttonRect.m_height;
    m_thumbRect.m_width = m_barRect.m_width = m_downRect.m_width = m_upRect.m_width = m_arrowRect.m_width = size;
    m_downRect.m_height = m_upRect.m_height = m_arrowRect.m_height = m_buttonRect.m_height;
    m_barRect.m_height = m_listRect.m_height - 2 * m_buttonRect.m_height - m_buttonRect.m_height / 2;
    m_thumbRect.m_height = m_buttonRect.m_height / 2;

    m_frameColor = 0xe;
    m_backColor = 0;
    m_textColor = 0;
}

// FUNCTION: RCRACERS 0x00403830
void DropButton::SetLine(int p_x, int p_y, int p_toX, int p_toY)
{
    m_line.m_x = p_x;
    m_line.m_width = p_toX;
    m_line.m_y = p_y;
    m_line.m_height = p_toY;
}

// hides the window of a control under the open list, or shows it again
inline void Cover(TBIEditButton* p_control, unsigned char p_open)
{
    ShowWindow(p_control->m_window, p_open ? SW_HIDE : SW_SHOW);
    if (p_open) {
        SetControlFlags(0xc, p_control->m_id, 0);
    } else {
        ClearControlFlags(0xc, p_control->m_id, 0);
    }
}

// FUNCTION: RCRACERS 0x00403860
void DropButton::HideCovered(unsigned char p_open)
{
    for (TBHotspot* control = FindControls(g_controlList, m_unk0x28, 0); control; control = control->m_nextFound) {
        if (control->m_type == 4 && control) {
            if (control->m_x >= m_listRect.m_x && control->m_x <= m_listRect.m_x + m_listRect.m_width &&
                control->m_y >= m_listRect.m_y && control->m_y <= m_listRect.m_y + m_listRect.m_height) {
                Cover((TBIEditButton*) control, p_open);
            } else if (control->m_x + control->m_width - 1 >= m_listRect.m_x &&
                       control->m_x + control->m_width - 1 <= m_listRect.m_x + m_listRect.m_width &&
                       control->m_y >= m_listRect.m_y && control->m_y <= m_listRect.m_y + m_listRect.m_height) {
                Cover((TBIEditButton*) control, p_open);
            } else if (m_listRect.m_x > control->m_x &&
                       m_listRect.m_x + m_listRect.m_width - 1 < control->m_x + control->m_width &&
                       control->m_y >= m_listRect.m_y && control->m_y <= m_listRect.m_y + m_listRect.m_height) {
                Cover((TBIEditButton*) control, p_open);
            }
        }
    }
}

// FUNCTION: RCRACERS 0x00403990
void DropButton::DrawList(unsigned char p_open, unsigned char p_bar)
{
    int oldColor = m_surface->SetColor(m_frameColor);
    m_surface->SetMode(8);
    m_surface->DrawRect(&m_buttonRect);
    m_surface->SetColor(0xe);
    m_surface->DrawRect(&m_arrowRect);
    m_surface->SetColor(m_backColor);
    m_surface->ClearMode(8);
    m_surface->DrawRect(&m_buttonRect);
    m_surface->DrawRect(&m_arrowRect);

    // the arrow of the button, pointing down
    unsigned int third = m_arrowRect.m_width / 3;
    int half = 0;
    if ((int) third >= 2) {
        half = third >> 1;
    }
    int top = (m_arrowRect.m_height - half) / 2;
    int quarter = m_arrowRect.m_width / 4;
    int i;
    for (i = 0; i < half + 1; i++) {
        int x = m_arrowRect.m_x + quarter + i;
        DrawLineInBuffer(x, m_arrowRect.m_y + top + i, x - 2 * i + third, m_arrowRect.m_y + top + i);
    }

    if (!p_open) {
        m_surface->SetColor(0xc);
        DRAW_TOP_LEFT(m_arrowRect);
        m_surface->SetColor(0xd);
        DRAW_BOTTOM_RIGHT(m_arrowRect);
    } else {
        m_surface->SetColor(0xd);
        DRAW_TOP_LEFT(m_arrowRect);
        m_surface->SetColor(0xc);
        DRAW_BOTTOM_RIGHT(m_arrowRect);
        m_surface->SetMode(8);
        m_surface->SetColor(m_frameColor);
        m_surface->DrawRect(&m_listRect);

        if (p_bar) {
            TBRect part;
            m_surface->SetColor(m_backColor);
            part.m_x = m_barRect.m_x;
            part.m_y = m_barRect.m_y;
            part.m_width = m_barRect.m_width;
            part.m_height = m_barRect.m_height + m_thumbRect.m_height;
            m_surface->DrawRect(&part);
            m_surface->SetColor(0xe);
            m_surface->DrawRect(&m_upRect);
            m_surface->DrawRect(&m_downRect);
            part.m_x = m_thumbRect.m_x;
            part.m_height = m_thumbRect.m_height;
            part.m_width = m_thumbRect.m_width;
            part.m_y = m_thumbOffset + m_thumbRect.m_y;
            m_surface->DrawRect(&part);
            m_surface->ClearMode(8);
            m_surface->SetColor(m_backColor);

            for (i = 0; i < half + 1; i++) {
                int x = m_downRect.m_x + quarter + i;
                int y = m_downRect.m_y + top + i;
                DrawLineInBuffer(x, y, x - 2 * i + third, y);
            }
            for (i = half; i >= 0; i--) {
                int x = m_upRect.m_x + quarter + i;
                DrawLineInBuffer(x, m_upRect.m_y - i + top + half, x - 2 * i + third, m_upRect.m_y - i + top + half);
            }

            m_surface->SetColor(0xc);
            DrawLineInBuffer(part.m_x, part.m_y, part.m_x + part.m_width - 1, part.m_y);
            DrawLineInBuffer(part.m_x, part.m_y, part.m_x, part.m_y + part.m_height - 1);
            m_surface->SetColor(0xd);
            DrawLineInBuffer(part.m_x + part.m_width - 1, part.m_y, part.m_x + part.m_width - 1, part.m_y + part.m_height - 1);
            DrawLineInBuffer(part.m_x, part.m_y + part.m_height - 1, part.m_x + part.m_width - 1, part.m_y + part.m_height - 1);

            m_surface->SetColor((m_scrollStep == -1) + 0xc);
            DRAW_TOP_LEFT(m_upRect);
            m_surface->SetColor((m_scrollStep != -1) + 0xc);
            DRAW_BOTTOM_RIGHT(m_upRect);
            m_surface->SetColor(m_scrollStep == 1 ? 0xd : 0xc);
            DRAW_TOP_LEFT(m_downRect);
            m_surface->SetColor((m_scrollStep != 1) + 0xc);
            DRAW_BOTTOM_RIGHT(m_downRect);
        }

        m_surface->ClearMode(8);
        m_surface->SetColor(m_backColor);
        m_surface->DrawRect(&m_listRect);
    }
    m_surface->SetColor(oldColor);
}

// a list longer than the open box needs the scroll bar
inline bool NeedsScrollBar(const int& p_count, const int& p_visible)
{
    return p_count && p_count > p_visible;
}

// FUNCTION: RCRACERS 0x00404150
void DropButton::Draw()
{
    if (!(m_flags & 4)) {
        TBRect area = *static_cast<TBRect*>(this);

        int range = m_count;
        m_needsBar = NeedsScrollBar(range, m_visibleLines);
        if (!m_needsBar) {
            if (m_top > 0) {
                m_top = 0;
            }
        } else {
            range -= m_visibleLines;
            if (m_top > range) {
                m_top = range;
            }
            m_thumbOffset = m_barRect.m_height * m_top / range;
        }

        if (g_activeButton != this) {
            HideCovered(0);
            DrawList(0, 0);
        } else {
            HideCovered(1);
            DrawList(1, m_needsBar);
        }

        area.m_width -= area.m_height;
        if (m_hasText) {
            TBFontTextControl text(m_font);
            text.m_text = m_text;
            text.m_x = area.m_x + 1;
            text.m_y = area.m_y + 1;
            text.m_width = area.m_width - 2;
            text.m_height = area.m_height - 2;
            text.m_flags = 4;
            m_surface->SetColor(m_textColor);
            m_surface->DrawControl(&text);
        } else if (m_drawItem) {
            m_drawItem(m_surface, &area, m_selected, 0, m_userData);
        }

        if (g_activeButton == this) {
            area.m_x += 1;
            area.m_y += area.m_height;
            area.m_width += area.m_height - 2;
            area.m_height -= 2;
            if (m_needsBar) {
                area.m_width -= area.m_height;
            }
            if (m_drawItem) {
                for (int i = m_top; i < m_top + m_visibleLines && i < m_count; i++) {
                    m_drawItem(m_surface, &area, i, i == m_selected, m_userData);
                    area.m_y += area.m_height;
                }
            }
        }
    }
}

// ends the repeating of a held part of the scroll bar; every branch of OnInput does it itself,
// only the branch that starts the repeating skips it
inline void StopRepeat(int& p_step, DWORD& p_time, int& p_redraw)
{
    if (p_step) {
        p_step = 0;
        p_time = 0;
        p_redraw = 1;
    }
}

// FUNCTION: RCRACERS 0x004043b0
unsigned int DropButton::OnInput(unsigned int p_input)
{
    int delta = 0;
    int result = 0x100;
    bool scroll = false;

    if (p_input & 8) {
        if (g_activeButton == this) {
            g_activeButton = 0;
        }
        return 0;
    }

    if ((p_input & 1) && g_activeButton != this) {
        g_activeButton = this;
        m_redraw = 1;
        m_picking = 0;
        StopRepeat(m_scrollStep, m_repeatTime, m_redraw);
    } else {
        int buttons = g_unk0x010dbf50 & 2;
        int mouseY = g_mouseY;
        int mouseX = g_mouseX;
        if (buttons && (mouseX < m_listRect.m_x || mouseX > m_listRect.m_x + m_listRect.m_width || mouseY < m_listRect.m_y ||
                        mouseY > m_listRect.m_y + m_listRect.m_height)) {
            g_unk0x010dbf50 = 0;
            m_picking = 1;
            StopRepeat(m_scrollStep, m_repeatTime, m_redraw);
        } else if (m_dragging) {
            if (g_unk0x010dbf50) {
                int old = m_thumbOffset;
                m_thumbOffset = mouseY - m_dragOffset;
                if (m_thumbOffset <= 0) {
                    m_thumbOffset = 0;
                } else if (m_thumbOffset > m_barRect.m_height) {
                    m_thumbOffset = m_barRect.m_height;
                }
                if (old != m_thumbOffset) {
                    m_redraw = 1;
                    g_unk0x010dbf64 = 0;
                    int max = m_count - m_visibleLines;
                    m_top = m_thumbOffset * max / m_barRect.m_height;
                    if (m_top < 0) {
                        m_top = 0;
                    } else if (m_top > max) {
                        m_top = max;
                    }
                }
            } else {
                m_dragging = 0;
            }
            StopRepeat(m_scrollStep, m_repeatTime, m_redraw);
        } else if (m_needsBar && mouseY > m_height + m_y && mouseX >= m_barRect.m_x &&
                   mouseX < m_barRect.m_x + m_barRect.m_width) {
            if (buttons || (g_unk0x010dbf50 && m_scrollStep)) {
                if (mouseY < m_barRect.m_y) {
                    scroll = true;
                    delta = -1;
                repeat:
                    if (!m_scrollStep) {
                        DWORD until = timeGetTime() + 250;
                        m_scrollStep = delta;
                        m_repeatTime = until;
                    } else if (timeGetTime() > m_repeatTime) {
                        DWORD until = timeGetTime() + 100;
                        m_scrollStep = delta;
                        m_repeatTime = until;
                    } else {
                        delta = 0;
                    }
                    goto keys;
                } else if (mouseY >= m_barRect.m_height + m_thumbRect.m_height + m_barRect.m_y) {
                    scroll = true;
                    delta = 1;
                    goto repeat;
                } else if (mouseY >= m_barRect.m_y + m_thumbOffset &&
                           mouseY < m_thumbRect.m_height + m_barRect.m_y + m_thumbOffset) {
                    m_dragging = 1;
                    m_dragOffset = g_mouseY - m_thumbOffset;
                } else if (mouseY < m_barRect.m_y + m_thumbOffset) {
                    scroll = true;
                    delta = -m_visibleLines;
                } else if (mouseY > m_thumbRect.m_height + m_barRect.m_y + m_thumbOffset) {
                    scroll = true;
                    delta = m_visibleLines;
                }
            }
            StopRepeat(m_scrollStep, m_repeatTime, m_redraw);
        } else if (g_unk0x010dbf50) {
            if (mouseX >= m_listRect.m_x && mouseX < m_listRect.m_x + m_listRect.m_width && mouseY >= m_listRect.m_y &&
                mouseY < m_listRect.m_y + m_listRect.m_height) {
                m_picking = 1;
                m_selected = (g_mouseY - m_listRect.m_y) / (m_height - 2) + m_top;
                if (m_selected >= m_top + m_visibleLines) {
                    m_selected = m_top + m_visibleLines - 1;
                }
                if (m_selected >= m_count) {
                    m_selected = m_count - 1;
                }
                m_redraw = 1;
                g_unk0x010dbf64 = 0;
            } else if (m_picking && mouseX >= m_listRect.m_x && mouseX < m_listRect.m_x + m_listRect.m_width &&
                       mouseY < m_listRect.m_y) {
                delta = -1;
                g_unk0x010dbf64 = 0;
            } else if (m_picking && mouseX >= m_listRect.m_x && mouseX < m_listRect.m_x + m_listRect.m_width &&
                       mouseY >= m_listRect.m_y + m_listRect.m_height) {
                delta = 1;
                g_unk0x010dbf64 = 0;
            }
            StopRepeat(m_scrollStep, m_repeatTime, m_redraw);
        } else {
            StopRepeat(m_scrollStep, m_repeatTime, m_redraw);
        }
    }

keys:
    switch (g_unk0x010dbf64) {
    case VK_UP:
        if (g_activeButton == this) {
            delta = -1;
        }
        break;
    case VK_DOWN:
        if (g_activeButton == this && !g_lastScrollStep) {
            delta = 1;
        }
        break;
    case VK_PRIOR:
        if (g_activeButton == this) {
            if (m_selected > m_top && m_selected < m_visibleLines + m_top) {
                delta = m_top - m_selected;
            } else {
                delta = -m_visibleLines;
            }
        }
        break;
    case VK_NEXT:
        if (g_activeButton == this) {
            if (m_selected >= m_top && m_selected < m_top + m_visibleLines - 1) {
                delta = m_top - m_selected + m_visibleLines - 1;
            } else {
                delta = m_visibleLines;
            }
        }
        break;
    case VK_HOME:
        if (g_activeButton == this) {
            delta = -m_selected;
        }
        break;
    case VK_END:
        if (g_activeButton == this) {
            delta = m_count;
        }
        break;
    case VK_RETURN:
    case VK_ESCAPE:
    case VK_SPACE:
        m_picking = 1;
        break;
    }

    if (delta) {
        if (scroll) {
            m_top += delta;
            if (m_top < 0) {
                m_top = 0;
            } else if (m_top > m_count - m_visibleLines) {
                m_top = m_count - m_visibleLines;
            }
        } else {
            m_selected += delta;
            if (m_selected < 0) {
                m_selected = 0;
            }
            if (m_selected >= m_count) {
                m_selected = m_count - 1;
            }
            if (m_selected < m_top) {
                m_top = m_selected;
            }
            if (m_selected >= m_visibleLines + m_top) {
                m_top = m_selected - m_visibleLines + 1;
            }
            if (m_top > m_count - m_visibleLines) {
                m_top = m_count - m_visibleLines;
            }
            if (m_top < 0 || m_top > m_count) {
                m_top = 0;
            }
        }
        if (m_count - m_visibleLines > 0) {
            m_thumbOffset = m_barRect.m_height * m_top / (m_count - m_visibleLines);
        }
        m_redraw = 1;
    }

    g_lastScrollStep = delta;
    if ((!g_unk0x010dbf50 && m_picking) || (p_input & 2)) {
        g_activeButton = 0;
        for (TBHotspot* control = FindControls(g_controlList, 0, 0); control; control = control->m_nextFound) {
            control->m_redraw = 1;
        }
        result = 0x300;
    }
    return result;
}
