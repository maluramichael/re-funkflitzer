#include "chaos/misc/frameclock.h"

#include <windows.h>

// SYNTHETIC: RCRACERS 0x004503d0
// $E2

// SYNTHETIC: RCRACERS 0x004503e0
// $E1

// GLOBAL: RCRACERS 0x010f4ec8
FrameClock g_raceClock;

// FUNCTION: RCRACERS 0x004503f0
FrameClock::FrameClock()
{
    m_fixed = 0;
    Reset();
}

// FUNCTION: RCRACERS 0x00450400
void FrameClock::Reset()
{
    m_frames = 0;
    m_now = 0;
    m_steps = 0;
    m_next = 0;
    m_flags = 0;
}

// FUNCTION: RCRACERS 0x00450420
bool FrameClock::Tick()
{
    if (m_fixed) {
        m_frames++;
        return m_frames % 60;
    }

    m_now = timeGetTime();

    if (m_next <= m_now) {
        if (m_steps < 6) {
            m_flags = 3;
            m_frames++;
            m_steps++;
            m_next += 16;

            for (int i = 2; i < 16; i++) {
                if (m_frames % i == 0) {
                    m_flags |= 1 << i;
                }
            }

            return 1;
        }

        if (m_next < m_now) {
            m_next = m_now;
            return 0;
        }
    }

    if (m_next > m_now + 16) {
        m_next = m_now + 16;
    }

    return 0;
}
