#include "chaos/input/joystick.h"

#include <dinput.h>
#include <mmsystem.h>
#include <stdio.h>
#include <string.h>

typedef HRESULT(WINAPI* DirectInputCreateFunc)(HINSTANCE, DWORD, LPDIRECTINPUTA*, LPUNKNOWN);

// GLOBAL: RCRACERS 0x010f4ff8
JoystickDevice g_joyDevices[32];

// GLOBAL: RCRACERS 0x010f9578
unsigned char g_useDirectInput;

// GLOBAL: RCRACERS 0x010f957c
HWND g_joyWindow;

// GLOBAL: RCRACERS 0x010f9580
LPDIRECTINPUTA g_directInput;

// GLOBAL: RCRACERS 0x010f9584
HMODULE g_dinputLibrary;

// GLOBAL: RCRACERS 0x010f9588
unsigned int g_joyDeviceCount;

// FUNCTION: RCRACERS 0x00452f00
void JoyOpen(HWND p_window)
{
    g_joyWindow = p_window;
    g_useDirectInput = DiOpen(GetModuleHandleA(NULL));
}

// FUNCTION: RCRACERS 0x00452f20
void JoyClose()
{
    if (g_useDirectInput) {
        DiClose();
        g_useDirectInput = 0;
    }
}

// FUNCTION: RCRACERS 0x00452f40
unsigned int JoyEnum(JoystickCallback p_callback, JoystickInfo* p_joysticks)
{
    if (g_useDirectInput) {
        return DiEnum(p_callback, p_joysticks);
    }

    return MmEnum(p_callback, p_joysticks);
}

// FUNCTION: RCRACERS 0x00452f60
bool JoyGetState(int p_joystick, JoystickState* p_state)
{
    if (g_useDirectInput) {
        return DiGetState(p_joystick, p_state);
    }

    return MmGetState(p_joystick, p_state);
}

// winmm's JOY_RETURN flags to JoystickState::m_flags
// FUNCTION: RCRACERS 0x00452f80
unsigned int ConvertJoyFlags(unsigned int p_flags)
{
    unsigned int flags = 0;

    if (p_flags & JOY_RETURNX) {
        flags = 1;
    }

    if (p_flags & JOY_RETURNY) {
        flags |= 2;
    }

    if (p_flags & JOY_RETURNZ) {
        flags |= 4;
    }

    if (p_flags & JOY_RETURNR) {
        flags |= 8;
    }

    if (p_flags & JOY_RETURNU) {
        flags |= 0x10;
    }

    if (p_flags & JOY_RETURNV) {
        flags |= 0x20;
    }

    if (p_flags & JOY_RETURNPOV) {
        flags |= 0x40;
    }

    return flags;
}

// FUNCTION: RCRACERS 0x00452fc0
bool MmGetCaps(unsigned int p_joystick, JoystickCaps* p_caps)
{
    JOYCAPSA caps;

    if (joyGetDevCapsA(p_joystick, &caps, sizeof(caps)) == JOYERR_NOERROR) {
        p_caps->m_axes = 0;

        if (caps.wNumAxes >= 1) {
            p_caps->m_axes = 1;
        }

        if (caps.wNumAxes >= 2) {
            p_caps->m_axes |= 2;
        }

        // overwritten below
        if (caps.wCaps & JOYCAPS_HASZ) {
            p_caps->m_features |= 4;
        }

        if (caps.wCaps & JOYCAPS_HASR) {
            p_caps->m_features |= 8;
        }

        if (caps.wCaps & JOYCAPS_HASU) {
            p_caps->m_features |= 0x10;
        }

        if (caps.wCaps & JOYCAPS_HASV) {
            p_caps->m_features |= 0x20;
        }

        if (caps.wCaps & JOYCAPS_HASPOV) {
            p_caps->m_features |= 0x40;
        }

        int wheel = 0;
        char path[256];
        HKEY key;
        strcpy(path, "SYSTEM\\CurrentControlSet\\Control\\MediaResources\\Joystick\\");
        strcat(path, caps.szRegKey);
        strcat(path, "\\CurrentJoystickSettings");

        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, path, 0, KEY_READ, &key) == ERROR_SUCCESS) {
            unsigned char value[256];
            char name[256];
            DWORD type;
            DWORD size;
            memset(value, 0, sizeof(value));
            memset(name, 0, sizeof(name));
            sprintf(name, "Joystick%dConfiguration", p_joystick + 1);
            size = sizeof(value);
            RegQueryValueExA(key, name, NULL, &type, value, &size);
            RegCloseKey(key);

            if (value[0] & 0x40) {
                wheel = 1;
            }
        }

        p_caps->m_features = 0;
        p_caps->m_buttons = caps.wNumButtons;

        if (wheel) {
            p_caps->m_features = 2;
            sprintf(p_caps->m_name, "Wheel %d", p_joystick + 1);
        } else {
            sprintf(p_caps->m_name, "Joystick %d", p_joystick + 1);
        }

        p_caps->m_driver[0] = 0;
        return 1;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x004531d0
unsigned int MmEnum(JoystickCallback p_callback, void* p_context)
{
    unsigned int found = 0;
    unsigned int count = joyGetNumDevs();

    for (unsigned int i = 0; i < count; i++) {
        JoystickCaps caps;

        if (MmGetCaps(i, &caps)) {
            found++;

            if (p_callback && !p_callback(i, &caps, p_context)) {
                break;
            }
        }
    }

    return found;
}

// FUNCTION: RCRACERS 0x00453230
bool MmGetState(int p_joystick, JoystickState* p_state)
{
    JOYINFOEX info;
    memset(&info, 0, sizeof(info));
    info.dwSize = sizeof(info);
    info.dwFlags = JOY_RETURNALL;

    if (joyGetPosEx(p_joystick, &info) == JOYERR_NOERROR) {
        p_state->m_flags = ConvertJoyFlags(info.dwFlags);
        p_state->m_axis[0] = info.dwXpos - 0x8000;
        p_state->m_axis[1] = info.dwYpos - 0x8000;
        p_state->m_axis[2] = info.dwZpos - 0x8000;
        p_state->m_axis[3] = info.dwRpos - 0x8000;
        p_state->m_axis[4] = info.dwUpos - 0x8000;
        p_state->m_axis[5] = info.dwVpos - 0x8000;
        p_state->m_pov = info.dwPOV;
        p_state->m_buttons = info.dwButtons;
        return 1;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x004532e0
JoystickDevice* DiGetDevice(unsigned int p_index)
{
    if (p_index < g_joyDeviceCount) {
        return &g_joyDevices[p_index];
    }

    return 0;
}

// FUNCTION: RCRACERS 0x00453310
bool DiOpen(HINSTANCE p_instance)
{
    for (int i = 0; i < 32; i++) {
        g_joyDevices[i].m_device = 0;
        g_joyDevices[i].m_acquired = 0;
    }

    g_dinputLibrary = LoadLibraryA("DINPUT.DLL");

    if (g_dinputLibrary) {
        DirectInputCreateFunc create = (DirectInputCreateFunc) GetProcAddress(g_dinputLibrary, "DirectInputCreateA");

        if (create && SUCCEEDED(create(p_instance, 0x500, &g_directInput, NULL))) {
            return 1;
        }
    }

    DiClose();
    return 0;
}

// FUNCTION: RCRACERS 0x00453380
void DiReleaseDevice(JoystickDevice* p_device)
{
    if (p_device->m_device) {
        p_device->m_device->SendForceFeedbackCommand(DISFFC_RESET);

        if (p_device->m_acquired) {
            p_device->m_device->Unacquire();
            p_device->m_acquired = 0;
        }

        p_device->m_device->Release();
        p_device->m_device = 0;
    }

    p_device->m_acquired = 0;
}
