// TBIButton: a control with pictures out of the page file
// NO-EH (the original has no unwind tables here)
#define TBHOTSPOT_INLINE // see chaos/gui/button.h
#include "chaos/graph/surface.h"
#include "chaos/graph/tbanim.h"
#include "chaos/graph/tbbuffer.h"
#include "chaos/misc/error.h"
#include "shell/controls.h"

extern TBHotspot* g_lastControl; // chaos/gui/controllist.cpp

TBIButton* __fastcall FindEditButton(int p_id);                // 0x43d4f0
void __fastcall EraseControl(int p_id);                        // 0x43d7d0
bool __fastcall GetControlRect(int p_id, TBRect* p_rect);      // 0x43d970

inline void WriteWord(TBFile& p_file, unsigned short p_value)
{
    p_file.Write(&p_value, 2);
}

inline void WriteDword(TBFile& p_file, unsigned int p_value)
{
    p_file.Write(&p_value, 4);
}

// FUNCTION: RCRACERS 0x0043d2b0
TBIButton::TBIButton(TBIPage* p_page, int p_type, TBFile* p_file)
{
    memset(&m_file, 0, 0x24);
    m_type = p_type;
    m_redraw = 1;
    m_unk0x2c = 0;
    m_unk0x5c = -1;

    // named before m_firstFrame: the original adds the offset to the first frame, not the other way round
    unsigned int& frameCount = m_frameCount;
    if (p_file) {
        unsigned int value;
        p_file->Read(&value, 2);
        m_id = (unsigned short) value;
        if (g_fileVersion >= 2001) {
            p_file->Read(&value, 4);
            m_flags = value;
        }
        p_file->Read(&value, 2);
        m_unk0x2c = (short) value;
        p_file->Read(&value, 2);
        m_x = (short) value;
        p_file->Read(&value, 2);
        m_y = (short) value;
        p_file->Read(&value, 2);
        m_width = (unsigned short) value;
        p_file->Read(&value, 2);
        m_height = (unsigned short) value;
        if (g_fileVersion >= 2002) {
            p_file->Read(&value, 2);
            m_unk0x38 = (unsigned short) value;
        }
        if (!m_unk0x2c) {
            m_unk0x2c = 0;
        }
        if (g_fileVersion >= 1103 && g_fileVersion < 2000) {
            p_file->Seek(2, 1);
        }

        TBAnim* anim = (TBAnim*) ((PictureFile*) p_page)->m_frames;
        p_file->Read(&value, 2);
        m_unk0x50 = (unsigned short) value;
        m_firstFrame = anim ? anim->GetSequenceStart(m_unk0x50) : 0;
        m_frameCount = anim ? anim->GetSequenceLength(m_unk0x50) : 0;

        if (g_fileVersion >= 1102) {
            p_file->Read(&value, 2);
            m_originX = (short) value;
            p_file->Read(&value, 2);
            m_originY = (short) value;
        }
        else {
            m_originX = -m_x;
            m_originY = -m_y;
        }
        if (g_fileVersion >= 2000) {
            p_file->Read(&value, 2);
            m_state = (short) value;
        }

        m_frame = m_firstFrame + (m_state ? frameCount - 1 : 0);
    }
}

// FUNCTION: RCRACERS 0x0043d4f0
TBIButton* __fastcall FindEditButton(int p_id)
{
    TBIButton* button = FindButton(p_id, 0);
    if (button && (button->m_flags & 0x100)) {
        return button;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x0043d510
void TBIButton::Draw()
{
    if (!(m_flags & 4) && m_surface && m_file && ((PictureFile*) m_file)->m_frames) {
        if ((m_flags & 0x40) && m_unk0x5c != -1) {
            EraseControl(m_id);
            m_unk0x5c = -1;
        }

        int mode = (m_flags & 8) ? m_surface->SetMode(4) : m_surface->ClearMode(4);

        int frame = m_frame;
        if (frame || m_unk0x50) {
            TBAnim* anim = (TBAnim*) ((PictureFile*) m_file)->m_frames;
            int y = m_originY + m_y;
            int x = m_originX + m_x;
            TBBuffer* surface = m_surface;
            if (anim) {
                TBBuffer* previous = surface->Select();
                anim->Draw(frame, x, y, 0);
                previous->Select();
            }
            m_unk0x5c = m_frame;
        }

        m_surface->ClearMode(4);
        m_surface->SetMode(mode);
    }
}

// FUNCTION: RCRACERS 0x0043d600
unsigned int TBIButton::OnInput(unsigned int p_input)
{
    if ((p_input & 1) && (g_unk0x010dbf50 & 6)) {
        p_input |= 0x300;
    }

    if (m_frameCount > 1) {
        if (++m_frame >= m_firstFrame + m_frameCount) {
            m_frame = m_firstFrame;
        }
        m_redraw++;
    }

    return p_input;
}

// FUNCTION: RCRACERS 0x0043d640
int TBIButton::OnRelease(int p_flags)
{
    if (m_surface && m_surface->GetWindow()) {
        return SendMessageA(m_surface->GetWindow(), 0x2400, m_id, p_flags);
    }
    if (g_window) {
        return SendMessageA(g_window, 0x2400, m_id, p_flags);
    }

    return p_flags;
}

// FUNCTION: RCRACERS 0x0043d6a0
bool TBIButton::Save(TBFile* p_file)
{
    WriteWord(*p_file, m_id);
    WriteDword(*p_file, m_flags);
    WriteWord(*p_file, m_unk0x2c);
    WriteWord(*p_file, m_x);
    WriteWord(*p_file, m_y);
    WriteWord(*p_file, m_width);
    WriteWord(*p_file, m_height);
    WriteWord(*p_file, m_unk0x38);
    WriteWord(*p_file, m_unk0x50);
    WriteWord(*p_file, m_originX);
    WriteWord(*p_file, m_originY);
    WriteWord(*p_file, m_state);
    return g_lastError != 4;
}

inline int Right(const TBRect& p_rect)
{
    return p_rect.m_x + p_rect.m_width;
}

inline int Bottom(const TBRect& p_rect)
{
    return p_rect.m_y + p_rect.m_height;
}

// FUNCTION: RCRACERS 0x0043d7d0
void __fastcall EraseControl(int p_id)
{
    TBRect rect;
    TBRect clip;
    TBIButton* button = FindEditButton(p_id);
    if (button && button->m_surface) {
        // the area of the frame on the screen
        int frame = button->m_frame;
        if (button->m_unk0x5c != -1) {
            button->m_frame = button->m_unk0x5c;
        }
        GetControlRect(p_id, &rect);
        button->m_frame = frame;

        button->m_surface->GetClip(&clip);
        if (clip.m_x > rect.m_x) {
            rect.m_width += rect.m_x - clip.m_x;
            rect.m_x = clip.m_x;
        }
        if (Right(clip) < Right(rect)) {
            rect.m_width = Right(clip) - rect.m_x;
        }
        if (clip.m_y > rect.m_y) {
            rect.m_height += rect.m_y - clip.m_y;
            rect.m_y = clip.m_y;
        }
        if (Bottom(clip) < Bottom(rect)) {
            rect.m_height = Bottom(clip) - rect.m_y;
        }

        if (rect.m_width > 0 && rect.m_height > 0) {
            button->m_surface->SetClip(&rect);
            TBBuffer* previous = button->m_surface->Select();

            // everything below the control is drawn again
            for (TBHotspot* control = g_lastControl; control && control != button; control = control->m_previous) {
                if (control->m_unk0x28 == button->m_unk0x28 && control->m_surface == button->m_surface &&
                    control->m_x < rect.m_width + rect.m_x && control->m_width + control->m_x >= rect.m_x &&
                    control->m_y < rect.m_height + rect.m_y && control->m_height + control->m_y >= rect.m_y) {
                    if (control->m_draw) {
                        control->m_draw(control);
                    }
                    else {
                        control->Draw();
                    }
                }
            }

            button->m_surface->SetClip(&clip);
            previous->Select();
        }
    }
}

// FUNCTION: RCRACERS 0x0043d970
bool __fastcall GetControlRect(int p_id, TBRect* p_rect)
{
    TBIButton* button = FindEditButton(p_id);
    if (!button) {
        return false;
    }

    *p_rect = *button;
    if (!button->m_file) {
        return false;
    }

    if (button->m_unk0x50 && ((PictureFile*) button->m_file)->m_frames) {
        p_rect->m_x = p_rect->m_y = p_rect->m_width = p_rect->m_height = 0;
        ((PictureFile*) button->m_file)->m_frames->GetRect(button->m_frame, p_rect);
        p_rect->m_x += button->m_originX + button->m_x;
        p_rect->m_y += button->m_originY + button->m_y;
    }

    return true;
}

// FUNCTION: RCRACERS 0x0043da00
void TBIButton::Move(int p_dx, int p_dy, unsigned char p_keepOrigin)
{
    m_x += p_dx;
    m_y += p_dy;
    if (!p_keepOrigin) {
        m_originX -= p_dx;
        m_originY -= p_dy;
    }
}

// FUNCTION: RCRACERS 0x0043da40
void TBIButton::Resize(int p_dx, int p_dy, unsigned char p_keepOrigin)
{
    m_width += p_dx;
    m_height += p_dy;
}

// FUNCTION: RCRACERS 0x0043da60
void TBIButton::Measure(int p_frame, TBRect* p_rect)
{
    if (!p_frame) {
        p_frame = m_firstFrame;
    }
    if (!p_rect) {
        p_rect = this;
    }
    if (m_file && ((PictureFile*) m_file)->m_frames) {
        ((PictureFile*) m_file)->m_frames->GetRect(p_frame, p_rect);
    }
}

// FUNCTION: RCRACERS 0x0043daa0
int __fastcall SetButtonFrame(int p_id, int p_frame)
{
    int previous = 0;
    TBIButton* button = FindEditButton(p_id);
    if (button && button->m_file && ((PictureFile*) button->m_file)->m_frames) {
        previous = button->m_frame - button->m_firstFrame;
        int frame = button->m_firstFrame + p_frame;
        if (button->m_frame != frame) {
            button->m_frame = frame;
            button->m_redraw = 1;
        }
    }

    return previous;
}
