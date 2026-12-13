// the radio button of the shell
#include "shell/radiobutton.h"
#include "chaos/input/mouse.h"

// FUNCTION: RCRACERS 0x00409e20
RadioButton::RadioButton(TBIPage* p_page, int p_type, TBFile* p_file) : TBIToggleButton(p_page, p_type, p_file)
{
    m_flags |= 1;
}

// FUNCTION: RCRACERS 0x00409e50
unsigned int RadioButton::OnInput(unsigned int p_input)
{
    if (p_input & 4) {
        return 0;
    }

    if (g_unk0x010dbf4c) {
        p_input = (p_input & 1) |
                  (g_unk0x010dbf78 == m_surface && Contains(g_unk0x010dbf88, g_unk0x010dbf8c));
    }

    unsigned int frame = m_frame;

    if (this == g_activeButton) {
        if (frame < m_firstFrame + m_frameCount - 1) {
            m_frame++;
        }
        else {
            m_redraw = 1;
            g_activeButton = 0;
        }
    }
    else if (!(p_input & 1)) {
        m_frame = m_firstFrame + (m_state ? m_frameCount - 1 : 0);
    }
    else if (!g_unk0x010dbf50 && !m_state) {
        m_frame = (m_frameCount > 1) + m_firstFrame;
    }
    else if ((g_unk0x010dbf50 & 2) && !m_state) {
        m_state = 1;
        g_activeButton = this;
        p_input |= 0x300;
    }

    if (frame != m_frame) {
        m_redraw = 1;
    }

    return p_input | (g_activeButton == this ? 0x100 : 0);
}
