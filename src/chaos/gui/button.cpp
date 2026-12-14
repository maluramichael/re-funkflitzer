#include "chaos/gui/button.h"
#include "chaos/input/mouse.h"

// the last press went down on the active button
// GLOBAL: RCRACERS 0x010dfa50
unsigned int g_unk0x010dfa50;

// FUNCTION: RCRACERS 0x0044aea0
unsigned int TBIToggleButton::OnInput(unsigned int p_input)
{
    int toggled = 0;

    if ((g_unk0x010dbf50 & 6) && this != g_activeButton && (p_input & 1)) {
        m_state = !m_state;
        toggled = 1;
    }

    unsigned int target = m_firstFrame + (m_state ? m_frameCount - 1 : 0);

    if (m_frame < target) {
        m_frame++;
        m_redraw = 1;
    }
    else if (m_frame > target) {
        m_frame--;
        m_redraw = 1;
    }

    if (m_frame == target) {
        if (g_activeButton == this || toggled) {
            p_input |= 0x200;
            g_activeButton = 0;
        }
    }
    else {
        g_activeButton = this;
    }

    return p_input | 0x100;
}

// FUNCTION: RCRACERS 0x0044af30
TBIPushButton::TBIPushButton(TBIPage* p_page, int p_type, TBFile* p_file) : TBIButton(p_page, p_type, p_file)
{
    if (p_type == 2 || p_type == 6) {
        m_flags |= 1;
    }
}

// FUNCTION: RCRACERS 0x0044af70
unsigned int TBIPushButton::OnInput(unsigned int p_input)
{
    if (p_input & 4) {
        return 0;
    }

    if (g_unk0x010dbf4c) {
        p_input = (p_input & 1) | (g_unk0x010dbf78 == m_surface && Contains(g_unk0x010dbf88, g_unk0x010dbf8c));
    }

    switch (m_type) {
    case 1: {
        if (g_unk0x010dbf50) {
            g_unk0x010dfa50 = 0;
        }
        else if (p_input & 1) {
            if (this == g_activeButton) {
                g_unk0x010dfa50 = 1;
            }
        }
        else if (this == g_activeButton) {
            p_input = p_input ? p_input | 1 : 0;
        }

        unsigned int frame = m_frame;

        if ((p_input & 1) && g_unk0x010dbf50) {
            if (frame < m_frameCount + m_firstFrame - 1) {
                m_frame = frame + 1;
            }
        }
        else {
            m_frame = m_firstFrame;
        }

        if (frame != m_frame) {
            m_redraw = 1;
        }

        g_activeButton = g_unk0x010dbf50 ? this : 0;

        if (g_unk0x010dbf50) {
            return p_input | 0x100;
        }

        if (p_input & 1) {
            return p_input | 0x200;
        }

        break;
    }

    case 2:
        if (p_input & 1) {
            m_frame++;

            if (m_frame >= m_frameCount + m_firstFrame) {
                m_frame = m_firstFrame + 1;
            }

            m_redraw = 1;
            p_input |= 0x100;

            if (g_unk0x010dbf50 & 2) {
                return p_input | 0x200;
            }
        }
        else if (m_frame != m_firstFrame) {
            m_redraw = 1;
            m_frame = m_firstFrame;
            return p_input;
        }

        break;

    case 5:
        if ((p_input & 1) || g_activeButton == this) {
            m_redraw = 1;
            m_frame++;

            if (m_frame >= m_frameCount + m_firstFrame) {
                if (g_unk0x010dbf50 & 8) {
                    m_frame = m_firstFrame + 1;
                    return p_input | 0x300;
                }

                if (!g_unk0x010dbf50) {
                    g_activeButton = 0;
                    m_frame = m_firstFrame;
                    return p_input;
                }

                m_frame--;
                return p_input;
            }

            g_activeButton = this;
            return p_input;
        }

        break;

    case 6: {
        if (g_unk0x010dbf50) {
            g_unk0x010dfa50 = 0;
        }
        else if (p_input) {
            if (this == g_activeButton) {
                g_unk0x010dfa50 = 1;
            }
        }
        else if (this == g_activeButton) {
            p_input = g_unk0x010dfa50;
        }

        unsigned int frame = m_frame;

        if (!(p_input & 1)) {
            m_frame = m_firstFrame;

            if (this == g_activeButton && !g_unk0x010dbf50) {
                g_activeButton = 0;
            }
        }
        else if (this == g_activeButton) {
            if (frame < m_firstFrame + m_frameCount - 1) {
                m_frame = frame + 1;
            }
            else if (!g_unk0x010dbf50) {
                m_frame = m_firstFrame;
                m_redraw = 1;
                g_activeButton = 0;
                p_input |= 0x300;
            }
        }
        else if (!g_unk0x010dbf50) {
            m_frame = (1 < m_frameCount) + m_firstFrame;
        }
        else if (g_unk0x010dbf50 & 2) {
            g_activeButton = this;
        }

        if (frame != m_frame) {
            m_redraw = 1;
        }

        p_input |= g_activeButton == this ? 0x100 : 0;
        break;
    }
    }

    return p_input;
}
