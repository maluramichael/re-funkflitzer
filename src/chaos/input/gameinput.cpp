#include "chaos/input/gameinput.h"

#include "chaos/common.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

// one letter per joystick axis, as in the binding names
#define AXIS_LETTERS "xyzruv"

#define SOURCE_FILE "c:\\rcracing\\Dev\\chaos\\input\\gameInput.cpp"

// GLOBAL: RCRACERS 0x0046da04
char g_forceEnabled = 1;

// GLOBAL: RCRACERS 0x0046da08
const char* g_deviceNames[6] = {"Keyboard", "Mouse", "Joystick1", "Joystick2", "Joystick3", "Joystick4"};

// GLOBAL: RCRACERS 0x0046da20
const char* g_hatNames[5] = {"center", "up", "right", "down", "left"};

// GLOBAL: RCRACERS 0x0046da34
const char* g_keyNames[256] = {
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "Backspace", "Tab", NULL, NULL, "Clear", "Enter", NULL, NULL,
    "Shift", "Control", NULL, "Pause", "CapsLock", NULL, NULL, NULL, NULL, NULL, NULL, "Escape", NULL, NULL, NULL,
    NULL, "Space", "PgUp", "PgDn", "End", "Home", "Left", "Up", "Right", "Down", NULL, NULL, NULL, NULL, "Insert",
    "Delete", NULL, "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", NULL, NULL, NULL, NULL, NULL, NULL, NULL,
    "A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K", "L", "M", "N", "O", "P", "Q", "R", "S", "T", "U", "V",
    "W", "X", "Y", "Z", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
    "Numpad*", "Numpad+", "Separator", "Numpad-", NULL, "Numpad/", "F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8",
    "F9", "F10", "F11", "F12", "F13", "F14", "F15", "F16", "F17", "F18", "F19", "F20", "F21", "F22", "F23", "F24",
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "NumLock", "Scroll", NULL, NULL, NULL, NULL, NULL, NULL, NULL,
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, ";", "=", ",", "-",
    ".", "/", "`", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "[", "\\", "]", "'", NULL, NULL, NULL, NULL, NULL,
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL};

// GLOBAL: RCRACERS 0x010f4520
int g_keyQueue[64];

// GLOBAL: RCRACERS 0x010f4c10
int g_currentKey;

// GLOBAL: RCRACERS 0x010f4c14
char g_bindingName[0x2c];

// GLOBAL: RCRACERS 0x010f4c6c
unsigned int g_keyTail;

// GLOBAL: RCRACERS 0x010f4c70
unsigned int g_keyHead;

// GLOBAL: RCRACERS 0x010f4c74
char g_inputOpen;

// SYNTHETIC: RCRACERS 0x0044cb60
// $E4

// SYNTHETIC: RCRACERS 0x0044cb70
// $E1

// SYNTHETIC: RCRACERS 0x0044cb80
// $E3

// SYNTHETIC: RCRACERS 0x0044cb90
// $E2

// SYNTHETIC: RCRACERS 0x0044cba0
// $E7

// SYNTHETIC: RCRACERS 0x0044cbb0
// $E6

// GLOBAL: RCRACERS 0x010f4620
GameInputManager g_input;

// GLOBAL: RCRACERS 0x010f4c40
GameInputConsumers g_inputListeners;

// GLOBAL: RCRACERS 0x010f4c78
unsigned int g_mouseButtons;

// GLOBAL: RCRACERS 0x0046382c
extern const float g_axisDeadZone = 0.1f;

// FUNCTION: RCRACERS 0x0044cbc0
int Binding::Equals(const Binding& p_other) const
{
    return p_other.m_device == m_device && p_other.m_type == m_type && p_other.m_code == m_code &&
           p_other.m_subType == m_subType && p_other.m_scale == m_scale;
}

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

// stores the value limited to -1 .. 1 in the device and in the event
inline void StoreClamped(float* p_axis, float* p_result, float p_value)
{
    *p_axis = p_value;
    *p_axis = p_value >= 1.0f ? 1.0f : (p_value <= -1.0f ? -1.0f : p_value);
    *p_result = *p_axis;
}

// FUNCTION: RCRACERS 0x0044cd20
const char* Binding::GetName()
{
    const char* name = "";

    switch (m_type) {
    case 0:
        if (g_keyNames[m_code]) {
            name = g_keyNames[m_code];
        }

        break;
    case 1:
        if (m_code < 8) {
            sprintf(g_bindingName, "button%d", m_code + 1);
            name = g_bindingName;
        }

        break;
    case 2:
        if (m_code < 6) {
            sprintf(g_bindingName, "%caxis%c", AXIS_LETTERS[m_code], m_scale > 0.0f ? '+' : '-');
            name = g_bindingName;
        }

        break;
    case 3:
        if (m_code < 5) {
            sprintf(g_bindingName, "hat-%s", g_hatNames[m_code]);
            name = g_bindingName;
        }

        break;
    }

    return name;
}

// FUNCTION: RCRACERS 0x0044ce10
bool Binding::Parse(unsigned int p_device, const char* p_name)
{
    m_device = p_device;

    if (m_device == 0) {
        for (int key = 0; key < 256; key++) {
            if (g_keyNames[key] && _strcmpi(p_name, g_keyNames[key]) == 0) {
                m_type = 0;
                m_code = key;
                m_subType = 0;
                m_scale = 1.0f;
                return 1;
            }
        }
    }
    else if (_strnicmp(p_name, "button", 6) == 0) {
        p_name += 6;

        if (*p_name >= '1' && *p_name <= '8') {
            m_type = 1;
            m_code = *p_name - '1';
            m_subType = 0;
            m_scale = 1.0f;
            return 1;
        }
    }
    else if (_strnicmp(p_name, "hat-", 4) == 0) {
        p_name += 4;

        for (unsigned char direction = 0; direction < 5; direction++) {
            if (_strcmpi(p_name, g_hatNames[direction]) == 0) {
                m_type = 3;
                m_code = direction;
                m_subType = 2;
                m_scale = direction ? 1.0f : 0.0f;
                return 1;
            }
        }
    }
    else {
        const char* letter = strchr(AXIS_LETTERS, *p_name++);

        if (letter) {
            m_code = letter - AXIS_LETTERS;

            if (_strnicmp(p_name, "axis", 4) == 0) {
                p_name += 4;

                if (*p_name == '+' || *p_name == '-') {
                    m_type = 2;
                    m_subType = 2;
                    m_scale = *p_name == '+' ? 1.0f : -1.0f;
                    return 1;
                }
            }
        }
    }

    return 0;
}

// FUNCTION: RCRACERS 0x0044cfc0
GameInputManager::GameInputManager()
{
    for (int i = 0; i < 6; i++) {
        m_devices[i].m_buttons = 0;
        memset(m_devices[i].m_axis, 0, sizeof(m_devices[i].m_axis));
        m_devices[i].m_hat = 0;
    }

    int* mouse = m_mouse; // through the pointer VC6 orders the stores like the original
    mouse[0] = 0;
    mouse[1] = 0;
    m_joystickCount = 0;
    memset(m_joysticks, 0, sizeof(m_joysticks));
    memset(m_lastButtons, 0, sizeof(m_lastButtons));
    memset(m_keys, 0, sizeof(m_keys));
}

// FUNCTION: RCRACERS 0x0044d030
GameInputManager::~GameInputManager()
{
}

// FUNCTION: RCRACERS 0x0044d040
void GameInputManager::SetForceA(float p_value)
{
    if (g_inputOpen) {
        for (unsigned int i = 0; i < m_joystickCount; i++) {
            if (g_forceEnabled) {
                JoySetSpring(i, p_value);
            }
            else {
                JoySetSpring(i, 0.0f);
            }
        }
    }
}

// FUNCTION: RCRACERS 0x0044d090
void GameInputManager::SetForceVector(const Vector3& p_force)
{
    if (g_inputOpen) {
        for (unsigned int i = 0; i < m_joystickCount; i++) {
            if (g_forceEnabled) {
                JoySetForceVector(i, p_force.x, p_force.y, p_force.z);
            }
            else {
                JoySetForceVector(i, 0.0f, 0.0f, 0.0f);
            }
        }
    }
}

// FUNCTION: RCRACERS 0x0044d0f0
void GameInputManager::SetForceB(float p_value)
{
    if (g_inputOpen) {
        for (unsigned int i = 0; i < m_joystickCount; i++) {
            if (g_forceEnabled) {
                JoySetForceB(i, p_value);
            }
            else {
                JoySetForceB(i, 0.0f);
            }
        }
    }
}

// FUNCTION: RCRACERS 0x0044d140
void GameInputManager::SetForceC(float p_value)
{
    if (g_inputOpen) {
        for (unsigned int i = 0; i < m_joystickCount; i++) {
            if (g_forceEnabled) {
                JoySetDamper(i, p_value);
            }
            else {
                JoySetDamper(i, 0.0f);
            }
        }
    }
}

// FUNCTION: RCRACERS 0x0044d190
void SetForceA(float p_value)
{
    g_input.SetForceA(p_value);
}

// FUNCTION: RCRACERS 0x0044d1b0
void SetForceVector(const Vector3& p_force)
{
    g_input.SetForceVector(p_force);
}

// FUNCTION: RCRACERS 0x0044d1c0
void SetForceB(float p_value)
{
    g_input.SetForceB(p_value);
}

// FUNCTION: RCRACERS 0x0044d1e0
void SetForceC(float p_value)
{
    g_input.SetForceC(p_value);
}

// FUNCTION: RCRACERS 0x0044d200
bool GameInputManager::OnUpdate(const Message& p_message)
{
    if (g_keyTail != g_keyHead) {
        g_currentKey = g_keyQueue[g_keyTail];
        g_keyTail = (g_keyTail + 1) & 0x3f;
    }
    else {
        g_currentKey = 0;
    }

    if (!g_inputOpen) {
        return 0;
    }

    for (unsigned int i = 0; i < m_joystickCount; i++) {
        JoystickState state;

        if (JoyGetState(i, &state)) {
            InputEvent event;
            event.m_id = 0xc9;
            event.m_device = i + 2;
            event.m_type = 2;
            event.m_subType = 2;

            for (int axis = 0; axis < 6; axis++) {
                if (state.m_flags & (1 << axis)) {
                    event.m_scale = state.m_axis[axis] * (1.0f / 32768);
                    event.m_code = axis;
                    OnMessage(event);
                }
            }

            if (state.m_flags & 0x40) {
                event.m_type = 3;

                if (state.m_pov < 36000) {
                    int direction = (int)(state.m_pov * (1.0f / 9000) + 0.5f);

                    if (direction < 0) {
                        direction = 0;
                    }
                    else if (direction >= 4) {
                        direction = 1;
                    }

                    event.m_code = direction + 1;
                    event.m_scale = 1.0f;
                }
                else {
                    event.m_code = 0;
                    event.m_scale = 0.0f;
                }

                OnMessage(event);
            }

            event.m_type = 1;

            for (int button = 0; button < 8; button++) {
                unsigned int mask = 1 << button;
                unsigned int down = state.m_buttons & mask;

                if (down != (m_lastButtons[i] & mask)) {
                    event.m_code = button;

                    if (down) {
                        event.m_subType = 0;
                        event.m_scale = 1.0f;
                    }
                    else {
                        event.m_subType = 1;
                        event.m_scale = 0.0f;
                    }

                    OnMessage(event);
                }
            }

            m_lastButtons[i] = state.m_buttons;
        }
    }

    return 0;
}

// FUNCTION: RCRACERS 0x0044d3d0
bool GameInputManager::OnInput(const Message& p_message)
{
    InputEvent event = (const InputEvent&)p_message;
    bool pressed = event.m_subType == 0;

    switch (event.m_type) {
    case 0:
        switch (event.m_code) {
        case VK_DECIMAL:
            event.m_code = VK_DELETE;
            break;
        case VK_NUMPAD0:
            event.m_code = VK_INSERT;
            break;
        case VK_NUMPAD1:
            event.m_code = VK_END;
            break;
        case VK_NUMPAD2:
            event.m_code = VK_DOWN;
            break;
        case VK_NUMPAD3:
            event.m_code = VK_NEXT;
            break;
        case VK_NUMPAD4:
            event.m_code = VK_LEFT;
            break;
        case VK_NUMPAD5:
            event.m_code = VK_CLEAR;
            break;
        case VK_NUMPAD6:
            event.m_code = VK_RIGHT;
            break;
        case VK_NUMPAD7:
            event.m_code = VK_HOME;
            break;
        case VK_NUMPAD8:
            event.m_code = VK_UP;
            break;
        case VK_NUMPAD9:
            event.m_code = VK_PRIOR;
            break;
        }

        m_keys[event.m_code] = pressed;

        if (pressed) {
            g_keyQueue[g_keyHead] = event.m_code;
            g_keyHead = (g_keyHead + 1) & 0x3f;

            if (g_keyHead == g_keyTail) {
                g_keyTail = (g_keyTail + 1) & 0x3f;
            }
        }

        break;
    case 1:
        if (event.m_device < 6 && event.m_code < 8) {
            if (pressed) {
                m_devices[event.m_device].m_buttons |= 1 << event.m_code;
            }
            else {
                m_devices[event.m_device].m_buttons &= ~(1 << event.m_code);
            }
        }

        break;
    case 2:
        MoveAxis(&event);
        break;
    case 3:
        if (event.m_device < 6 && event.m_subType == 2 && event.m_code < 5) {
            m_devices[event.m_device].m_hat = event.m_code;
        }

        break;
    }

    g_inputListeners.OnMessage(event);
    return 1;
}

// FUNCTION: RCRACERS 0x0044d5e0
void GameInputManager::Open()
{
    if (!GetSystemMetrics(SM_MOUSEPRESENT)) {
        Assert(SOURCE_FILE, 836, "Mouse required", 1);
    }

    ResetKeyQueue();

    if (!g_inputOpen) {
        g_forceEnabled = 1;
        g_inputOpen = 1;
        JoyOpen(g_window);
        m_joystickCount = JoyEnum(OnJoystickFound, m_joysticks);

        if (m_joystickCount > 4) {
            m_joystickCount = 4;
        }
    }
}

// keeps the first four joysticks
// FUNCTION: RCRACERS 0x0044d660
int __stdcall OnJoystickFound(int p_index, const JoystickCaps* p_caps, void* p_context)
{
    if ((unsigned int) p_index < 4) {
        JoystickInfo* joystick = &((JoystickInfo*) p_context)[p_index];
        memcpy(joystick->m_name, p_caps->m_name, sizeof(joystick->m_name));
        joystick->m_buttons = p_caps->m_buttons;
        joystick->m_axisCount = 0;

        for (unsigned int axis = 0; axis < 6; axis++) {
            if (p_caps->m_axes & (1 << axis)) {
                joystick->m_axisCount++;
            }
        }
    }

    return 1;
}

// FUNCTION: RCRACERS 0x0044d6d0
void GameInputManager::Close()
{
    if (g_inputOpen) {
        m_joystickCount = 0;
        JoyClose();
        g_forceEnabled = 0;
        g_inputOpen = 0;
    }
}

// FUNCTION: RCRACERS 0x0044d700
bool GameInputManager::OnMessage(const Message& p_message)
{
    switch (p_message.m_id) {
    case 0x1001:
        return OnUpdate(p_message);
    case 0xc9:
        return OnInput(p_message);
    }

    return 0;
}

// FUNCTION: RCRACERS 0x0044d730
int GameInputManager::GetDeviceCount()
{
    return m_joystickCount + 2;
}

// FUNCTION: RCRACERS 0x0044d740
const char* GameInputManager::GetDeviceName(unsigned int p_device)
{
    if (p_device < 6) {
        return g_deviceNames[p_device];
    }

    return "Unknown";
}

// FUNCTION: RCRACERS 0x0044d760
unsigned int GameInputManager::GetActiveAxes(unsigned int p_device)
{
    unsigned int mask = 0;

    for (unsigned int axis = 0; axis < 6; axis++) {
        if (fabs(m_devices[p_device].m_axis[axis]) > g_axisDeadZone) {
            mask |= 1 << axis;
        }
    }

    return mask;
}

// FUNCTION: RCRACERS 0x0044d7b0
bool GameInputManager::IsAxisInMask(const Binding* p_binding, unsigned int p_mask)
{
    bool result = 0;

    if (p_binding->m_type == 2 && p_binding->m_subType == 2) {
        result = ((1 << p_binding->m_code) & p_mask) == (1 << p_binding->m_code);
    }

    return result;
}

// FUNCTION: RCRACERS 0x0044d7e0
void GameInputManager::MoveAxis(Binding* p_binding)
{
    if (p_binding->m_subType == 2 && p_binding->m_type == 2 && p_binding->m_code < 6 && p_binding->m_device < 6) {
        float* axis = &m_devices[p_binding->m_device].m_axis[p_binding->m_code];
        float old = *axis;
        *axis = p_binding->m_scale;

        // the mouse reports positions: turn them into an offset from the window center and a slow change
        if (p_binding->m_device == 1 && p_binding->m_code < 2) {
            float delta = p_binding->m_scale - m_mouse[p_binding->m_code];
            m_mouse[p_binding->m_code] = (int)p_binding->m_scale;

            RECT rect;

            if (g_window && GetClientRect(g_window, &rect)) {
                int center[2];
                center[0] = (rect.left + rect.right) / 2;
                center[1] = (rect.top + rect.bottom) / 2;
                float middle = (float)center[p_binding->m_code];
                float size = (float)(center[p_binding->m_code] - 10);
                StoreClamped(axis, &p_binding->m_scale, (p_binding->m_scale - middle) / size);
            }

            StoreClamped(axis, &p_binding->m_scale, delta * 0.01f + old);
        }
    }
}

// FUNCTION: RCRACERS 0x0044d970
bool GameInputManager::IsKeyDown(unsigned int p_key)
{
    if (p_key < 0x100) {
        return m_keys[p_key];
    }

    return 0;
}

// FUNCTION: RCRACERS 0x0044d990
void GameInputManager::ResetKeyQueue()
{
    g_keyTail = 0;
    g_keyHead = 0;
    g_currentKey = 0;
}

// FUNCTION: RCRACERS 0x0044d9b0
void GameInputManager::PressKey(unsigned char p_key)
{
    InputEvent event;
    event.m_id = 0xc9;
    event.m_device = 0;
    event.m_type = 0;
    event.m_code = p_key;
    event.m_subType = 0;
    event.m_scale = 1.0f;
    g_input.OnMessage(event);
}

// FUNCTION: RCRACERS 0x0044d9f0
void GameInputManager::ReleaseKey(unsigned char p_key)
{
    InputEvent event;
    event.m_id = 0xc9;
    event.m_device = 0;
    event.m_type = 0;
    event.m_code = p_key;
    event.m_subType = 1;
    event.m_scale = 0.0f;
    g_input.OnMessage(event);
}

// FUNCTION: RCRACERS 0x0044da30
void GameInputManager::SetMouseState(int p_x, int p_y, unsigned int p_buttons)
{
    InputEvent move;
    move.m_id = 0xc9;
    move.m_device = 1;
    move.m_type = 2;
    move.m_subType = 2;
    move.m_code = 0;
    move.m_scale = (float)p_x;
    g_input.OnMessage(move);
    move.m_code = 1;
    move.m_scale = (float)p_y;
    g_input.OnMessage(move);

    if (g_mouseButtons != p_buttons) {
        if ((g_mouseButtons ^ p_buttons) & 1) {
            InputEvent event;
            unsigned char pressed = p_buttons & 1;
            event.m_id = 0xc9;
            event.m_device = 1;
            event.m_type = 1;
            event.m_code = 0;
            event.m_subType = !pressed;
            event.m_scale = pressed ? 1.0f : 0.0f;
            g_input.OnMessage(event);
        }

        if ((g_mouseButtons ^ p_buttons) & 2) {
            InputEvent event;
            unsigned char pressed = (p_buttons >> 1) & 1;
            event.m_id = 0xc9;
            event.m_device = 1;
            event.m_type = 1;
            event.m_code = 1;
            event.m_subType = !pressed;
            event.m_scale = pressed ? 1.0f : 0.0f;
            g_input.OnMessage(event);
        }

        g_mouseButtons = p_buttons;
    }
}

// FUNCTION: RCRACERS 0x0044db50
bool GameInputManager::IsButtonDown(unsigned int p_device, unsigned int p_button)
{
    if (p_device < 6 && p_button < 8) {
        unsigned int mask = 1 << p_button;
        return (m_devices[p_device].m_buttons & mask) == mask;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x0044db90
float GameInputManager::GetAxis(unsigned int p_device, unsigned int p_axis)
{
    if (p_device < 6 && p_axis < 6) {
        return m_devices[p_device].m_axis[p_axis];
    }

    return 0.0f;
}

// FUNCTION: RCRACERS 0x0044dbc0
unsigned char GameInputManager::GetHat(unsigned int p_device)
{
    if (p_device < 6) {
        return m_devices[p_device].m_hat;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x0044dbe0
GameInputConsumers::GameInputConsumers()
{
    m_unk0x04 = 0xca;
}

// FUNCTION: RCRACERS 0x0044dc00
bool GameInputConsumers::OnMessage(const Message& p_message)
{
    if (p_message.m_id == 0xc9) {
        for (SimObject** object = m_objects; object != m_objects + m_count; object++) {
            if ((*object)->OnMessage(p_message)) {
                return 1;
            }
        }
    }

    return 0;
}
