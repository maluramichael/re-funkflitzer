#include "chaos/input/gameinput.h"

#include <math.h>

// SYNTHETIC: RCRACERS 0x0044cb70
// $E1

// SYNTHETIC: RCRACERS 0x0044cb80
// $E3

// SYNTHETIC: RCRACERS 0x0044cb90
// $E2

// GLOBAL: RCRACERS 0x010f4620
GameInput g_input;

// GLOBAL: RCRACERS 0x0046382c
extern const float g_axisDeadZone = 0.1f;

// FUNCTION: RCRACERS 0x0044cc10
float Binding::GetAxisValue()
{
    float value = 0.0f;
    int negative = m_type == 2 && m_subType == 2 && (value = g_input.GetAxis(m_device, m_code), value < 0.0f);

    if (negative != (m_scale < 0.0f)) {
        value = 0.0f;
    }

    return value;
}

// FUNCTION: RCRACERS 0x0044cc80
bool Binding::IsDown()
{
    bool down = 0;

    switch (m_type) {
    case 0:
        down = g_input.IsKeyDown(m_code);
        break;
    case 1:
        if (g_input.IsButtonDown(m_device, m_code)) {
            down = 1;
        }

        break;
    case 2:
        if (fabs(GetAxisValue()) > g_axisDeadZone) {
            down = 1;
        }

        break;
    case 3:
        down = g_input.GetHat(m_device) == m_code;
        break;
    }

    return down;
}
