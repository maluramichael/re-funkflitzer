// the scroll bar of the shell
#include "chaos/misc/error.h"
#include "shell/listbox.h"
#include "shell/scrollbar.h"
#include "chaos/input/mouse.h"

TBIButton* __fastcall FindEditButton(int p_id);                   // 0x43d4f0
void __fastcall EraseControl(int p_id);                           // 0x43d7d0
int __fastcall RedrawControls(int p_redraw, int p_id, int p_page);     // 0x432fc0

// the pictures of the page file; a macro, the original reads the arguments of a call first
#define FRAMES (((PictureFile*) m_file)->m_frames)

// FUNCTION: RCRACERS 0x00408730
MyScrollBar::MyScrollBar(TBIPage* p_page, int p_type, TBFile* p_file) : TBIButton(p_page, p_type, p_file)
{
    memset(&m_target, 0, 20 * sizeof(int));
    m_pressed = -1;
    m_measuredFrame = -1;
    m_repeatDelay = 125;
    m_travel = 1;
    m_max = 1;
    m_step = 1;
    m_flags |= 1;
}

// SYNTHETIC: RCRACERS 0x004087a0
// TBIButton::`scalar deleting destructor'

// SYNTHETIC: RCRACERS 0x004087c0
// TBIButton::~TBIButton

// FUNCTION: RCRACERS 0x004087d0
int __fastcall SetScrollBarRange(int p_id, int p_min, int p_max, int p_pageStep)
{
    TBIButton* button = FindEditButton(p_id);

    if (button && dynamic_cast<MyScrollBar*>(button)) {
        MyScrollBar* bar = (MyScrollBar*) button;
        bar->m_min = p_min;
        if (p_max <= 0) {
            p_max = 1;
        }

        bar->m_max = p_max;
        bar->m_pageStep = p_pageStep;
        return 1;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x00408830
int __fastcall GetScrollBarValue(int p_id)
{
    TBIButton* button = FindEditButton(p_id);

    if (button && dynamic_cast<MyScrollBar*>(button)) {
        return ((MyScrollBar*) button)->m_value;
    }

    return -1;
}

// FUNCTION: RCRACERS 0x00408870
int __fastcall SetScrollBarValue(int p_id, int p_value)
{
    TBIButton* button = FindEditButton(p_id);

    if (button && dynamic_cast<MyScrollBar*>(button)) {
        MyScrollBar* bar = (MyScrollBar*) button;
        bar->m_value = min(max(p_value, bar->m_min), bar->m_max);
        bar->m_redraw = 1;
        bar->Update();
        return 1;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x004088e0
int MyScrollBar::HandlePart(int p_frame, int p_count, TBRect* p_rect, int* p_current)
{
    int result = 0;

    p_rect->m_x += m_originX + m_x;
    p_rect->m_y += m_originY + m_y;

    if (g_mouseX >= p_rect->m_x && g_mouseX <= p_rect->m_width + p_rect->m_x && g_mouseY >= p_rect->m_y &&
        g_mouseY <= p_rect->m_height + p_rect->m_y) {
        result = 1;
    }

    if (g_unk0x010dbf4c) {
        result |= g_unk0x010dbf78 == m_surface && p_rect->Contains(g_unk0x010dbf88, g_unk0x010dbf8c);
    }

    int previous = *p_current;

    if (!(result & 1)) {
        if (!g_unk0x010dbf50) {
            *p_current = p_frame;
        }

        if (p_frame == m_pressed) {
            if (!g_unk0x010dbf50) {
                m_pressed = -1;
                g_activeButton = 0;
            }
            else if (*p_current < p_frame + p_count - 1) {
                (*p_current)++;
            }
        }
    }
    else if (p_frame == m_pressed) {
        int last = p_frame + p_count - 1;

        if (*p_current < last) {
            (*p_current)++;
        }

        if (*p_current == last) {
            result |= 0x200;

            if (!g_unk0x010dbf50) {
                *p_current = p_frame;
                m_redraw = 1;
                m_pressed = -1;
                g_activeButton = 0;
            }
        }
    }
    else if (!g_unk0x010dbf50) {
        *p_current = (p_count > 1) + p_frame;
    }
    else if (g_unk0x010dbf50 & 2) {
        m_pressed = p_frame;
        g_activeButton = this;
        m_pressTime = timeGetTime();
        m_repeatTime = 0;
    }

    if (previous != *p_current) {
        m_redraw = 1;
    }

    return result | (p_frame == m_pressed ? 0x100 : 0);
}

// FUNCTION: RCRACERS 0x00408ab0
unsigned int MyScrollBar::OnInput(unsigned int p_input)
{
    if ((p_input & 4) || !FRAMES) {
        return 0;
    }

    int previous = m_value;
    float thumb = 0.0f;

    if (m_max) {
        float travel = (float) m_travel;
        thumb = m_value * travel / m_max;
        thumb = min(thumb, travel);
        thumb = max(thumb, 0.0f);
    }

    int frame = m_firstFrame;
    TBRect rect;
    FRAMES->GetRect(frame, &rect);

    if ((HandlePart(frame, m_frameCount, &rect, &m_upFrame) & 0x200) && !(m_style & 0x10)) {
        unsigned int repeat = m_repeatTime;

        if (timeGetTime() - m_pressTime > repeat) {
            if (repeat) {
                m_repeatTime = m_repeatDelay + repeat;
            }
            else {
                m_repeatTime = m_repeatDelay < 500 ? 500 : m_repeatDelay;
            }

            m_value -= m_step;
        }
    }

    if (frame != m_pressed) {
        frame = m_firstFrame + m_frameCount + 1;
        FRAMES->GetRect(frame, &rect);

        if ((HandlePart(frame, m_frameCount, &rect, &m_downFrame) & 0x200) && !(m_style & 0x10)) {
            unsigned int repeat = m_repeatTime;

            if (timeGetTime() - m_pressTime > repeat) {
                if (repeat) {
                    m_repeatTime = m_repeatDelay + repeat;
                }
                else {
                    m_repeatTime = m_repeatDelay < 500 ? 500 : m_repeatDelay;
                }

                m_value += m_step;
            }
        }
    }

    if (frame != m_pressed) {
        frame = m_firstFrame + m_frameCount * 2 + 1;
        FRAMES->GetRect(frame, &rect);

        if (m_style & 2) {
            rect.m_x = (int) (rect.m_x + (thumb - m_thumbInset));
        }
        else {
            rect.m_y = (int) (rect.m_y + (thumb - m_thumbInset));
        }

        HandlePart(frame, m_frameCount, &rect, &m_thumbFrame);

        if (frame == m_pressed) {
            if (m_repeatTime) {
                if (m_style & 2) {
                    thumb = (float) (g_mouseX - m_dragOrigin);
                }
                else {
                    thumb = (float) (g_mouseY - m_dragOrigin);
                }

                if (m_max > 0) {
                    float pixels = (float) m_travel / m_max;

                    if (pixels > 0.0f) {
                        m_value = (int) min((pixels * 0.5 + thumb) / pixels, (double) m_max);
                    }
                }
            }
            else {
                m_repeatTime = 1;

                if (m_style & 2) {
                    m_dragOrigin = (int) (g_mouseX - thumb);
                }
                else {
                    m_dragOrigin = (int) (g_mouseY - thumb);
                }
            }
        }
    }

    if (frame != m_pressed) {
        frame = m_firstFrame + m_frameCount;
        FRAMES->GetRect(frame, &rect);

        if (HandlePart(frame, 1, &rect, &m_trackFrame) & 0x200) {
            unsigned int repeat = m_repeatTime;

            if (timeGetTime() - m_pressTime > repeat) {
                if (repeat) {
                    m_repeatTime = m_repeatDelay + repeat;
                }
                else {
                    m_repeatTime = m_repeatDelay < 500 ? 500 : m_repeatDelay;
                }

                TBRect thumbRect;
                FRAMES->GetRect(m_firstFrame + m_frameCount * 2 + 1, &thumbRect);

                int start;
                int end;
                int mouse;

                if (m_style & 2) {
                    start = (int) (rect.m_x + thumb);
                    end = (int) (thumbRect.m_width + (float) rect.m_x + thumb);
                    mouse = g_mouseX;
                }
                else {
                    start = (int) (rect.m_y + thumb);
                    end = (int) (thumbRect.m_height + (float) rect.m_y + thumb);
                    mouse = g_mouseY;
                }

                if (mouse < start) {
                    m_value -= m_pageStep;
                }
                else if (mouse > end) {
                    m_value += m_pageStep;
                }
            }
        }
    }

    m_value = min(max(m_value, m_min), m_max);

    if (previous != m_value) {
        m_redraw = 1;
        p_input |= 0x200;
        Update();
    }

    if (m_pressed > 0) {
        p_input |= 0x100;
    }

    return p_input;
}

// FUNCTION: RCRACERS 0x00408fc0
void MyScrollBar::Draw()
{
    if (!(m_style & 1) || m_measuredFrame != m_firstFrame) {
        m_style |= 1;
        m_measuredFrame = m_firstFrame;
        Measure(0, 0);
    }

    int y = m_y;
    int x = m_x;
    unsigned int frame = m_frame;
    int shown = m_unk0x5c;
    m_frame = m_thumbFrame;
    m_unk0x5c = -1;

    if (m_style & 2) {
        m_x = (int) (m_thumbPosition - m_thumbInset + x);
    }
    else {
        m_y = (int) (m_thumbPosition - m_thumbInset + y);
    }

    EraseControl(m_id);
    m_x = x;
    m_y = y;
    m_thumbPosition = 0.0f;

    if (m_max) {
        float travel = (float) m_travel;
        m_thumbPosition = m_value * travel / m_max;
        m_thumbPosition = min(m_thumbPosition, travel);
        m_thumbPosition = max(m_thumbPosition, 0.0f);
    }

    m_frame = m_trackFrame;
    TBIButton::Draw();

    if (!(m_style & 0x10)) {
        m_frame = m_upFrame;
        TBIButton::Draw();
        m_frame = m_downFrame;
        TBIButton::Draw();
    }

    m_frame = m_thumbFrame;

    if (m_style & 2) {
        m_x += (int) m_thumbPosition - m_thumbInset;
    }
    else {
        m_y += (int) m_thumbPosition - m_thumbInset;
    }

    TBIButton::Draw();
    m_y = y;
    m_x = x;
    m_frame = frame;
    m_unk0x5c = shown;
}

// FUNCTION: RCRACERS 0x00409140
int MyScrollBar::OnRelease(int p_flags)
{
    return TBIButton::OnRelease(p_flags);
}

// FUNCTION: RCRACERS 0x00409150
bool MyScrollBar::Save(TBFile* p_file)
{
    TBIButton::Save(p_file);
    WriteInt(p_file, m_target);
    WriteInt(p_file, m_style & ~1);
    WriteInt(p_file, m_repeatDelay);
    WriteInt(p_file, m_step);
    return g_lastError != 4;
}

// the call evaluates its arguments before the frame list, the macro does not
inline void GetFrameRect(TBFile* p_file, int p_frame, TBRect* p_rect)
{
    ((PictureFile*) p_file)->m_frames->GetRect(p_frame, p_rect);
}

// FUNCTION: RCRACERS 0x004091d0
void MyScrollBar::Measure(int p_frame, TBRect* p_rect)
{
    if (!p_frame) {
        p_frame = m_firstFrame;
    }

    if (!p_rect) {
        p_rect = this;
    }

    if (m_file && FRAMES) {
        int count = m_frameCount;

        if (!count) {
            int frame = p_frame + 1;

            for (count = 1; !((TBFrameMarkers*) FRAMES)->GetMarker(frame); frame++) {
                count++;
            }
        }

        TBRect track;
        TBRect down;
        TBRect up;
        TBRect thumb;

        m_upFrame = p_frame;
        m_trackFrame = p_frame + count;
        m_downFrame = p_frame + count + 1;
        m_thumbFrame = p_frame + 1 + count * 2;
        GetFrameRect(m_file, m_trackFrame, &track);
        GetFrameRect(m_file, m_downFrame, &down);
        GetFrameRect(m_file, m_upFrame, &up);
        GetFrameRect(m_file, m_thumbFrame, &thumb);

        int left = min(min(up.m_x, down.m_x), min(track.m_x, thumb.m_x));
        int top = min(min(up.m_y, down.m_y), min(track.m_y, thumb.m_y));
        if (track.m_width > track.m_height) {
            p_rect->m_width = max(max(up.m_width + up.m_x, down.m_width + down.m_x), track.m_width + track.m_x) - left;
            p_rect->m_height = max(max(up.m_height + up.m_y, down.m_height + down.m_y),
                                   max(track.m_height + track.m_y, thumb.m_height + thumb.m_y)) -
                               top;

            if (up.m_y == p_rect->m_y && top < up.m_y) {
                p_rect->m_y += top - up.m_y;
            }

            m_style |= 2;
            m_thumbInset = thumb.m_x - track.m_x;
            m_travel = max(1, track.m_width - thumb.m_width);
        }
        else {
            p_rect->m_width = max(max(up.m_width + up.m_x, down.m_width + down.m_x),
                                  max(track.m_width + track.m_x, thumb.m_width + thumb.m_x)) -
                              left;
            p_rect->m_height =
                max(max(up.m_height + up.m_y, down.m_height + down.m_y), track.m_height + track.m_y) - top;

            if (up.m_x == p_rect->m_x && left < up.m_x) {
                p_rect->m_x += left - up.m_x;
            }

            m_style &= ~2;
            m_thumbInset = thumb.m_y - track.m_y;
            m_travel = max(1, track.m_height - thumb.m_height);
        }
    }
}

// FUNCTION: RCRACERS 0x00409570
int __fastcall SetScrollBarTarget(int p_id, int p_target)
{
    TBIButton* button = FindEditButton(p_id);

    if (button && dynamic_cast<MyScrollBar*>(button)) {
        MyScrollBar* bar = (MyScrollBar*) button;
        bar->m_target = p_target;
        bar->m_redraw = 1;
        bar->Update();
        return 1;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x004095c0
void MyScrollBar::Update()
{
    if (m_target) {
        RedrawControls(1, m_target, 0);
    }

    OnInput(0);
    m_redraw = 1;
}
