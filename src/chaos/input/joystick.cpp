#include "chaos/input/joystick.h"

#include <dinput.h>
#include <math.h>
#include <mmsystem.h>
#include <stdio.h>
#include <string.h>

typedef HRESULT(WINAPI* DirectInputCreateFunc)(HINSTANCE, DWORD, LPDIRECTINPUTA*, LPUNKNOWN);

// what DiEnum hands to DirectInput's enumeration
struct DiEnumContext {
    JoystickCallback m_callback;
    void* m_context;
    unsigned int m_count;
};

// GLOBAL: RCRACERS 0x00463a40
extern const GUID g_directedForceGuid = {
    0xe84cd1a3, 0x81fa, 0x11d0, {0x94, 0xab, 0x00, 0x80, 0xc7, 0x4c, 0x7e, 0x95}};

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

// GLOBAL: RCRACERS 0x010f9590
IDirectInputEffect* g_springEffect;

// GLOBAL: RCRACERS 0x010f9594
IDirectInputEffect* g_vectorEffect;

// GLOBAL: RCRACERS 0x010f9598
IDirectInputEffect* g_effectB;

// GLOBAL: RCRACERS 0x010f959c
IDirectInputEffect* g_damperEffect;

inline long ClampForce(long p_force)
{
    if (p_force < 0) {
        p_force = 0;
    } else if (p_force > DI_FFNOMINALMAX) {
        p_force = DI_FFNOMINALMAX;
    }

    return p_force;
}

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

// FUNCTION: RCRACERS 0x004533d0
void DiReleaseDevices()
{
    for (unsigned int i = 0; i < g_joyDeviceCount; i++) {
        DiReleaseDevice(&g_joyDevices[i]);
        g_joyDevices[i].m_guid = GUID_NULL;
    }

    g_joyDeviceCount = 0;
}

// FUNCTION: RCRACERS 0x00453440
void DiClose()
{
    DiReleaseEffects(0);
    DiReleaseDevices();

    if (g_directInput) {
        g_directInput->Release();
        g_directInput = 0;
    }

    if (g_dinputLibrary) {
        FreeLibrary(g_dinputLibrary);
        g_dinputLibrary = 0;
    }
}

// FUNCTION: RCRACERS 0x00453480
IDirectInputDevice2A* DiCreateDevice(const GUID& p_guid)
{
    if (g_directInput) {
        LPDIRECTINPUTDEVICEA device = 0;

        if (g_directInput->CreateDevice(p_guid, &device, NULL) == DI_OK) {
            IDirectInputDevice2A* device2 = 0;

            if (device->QueryInterface(IID_IDirectInputDevice2A, (void**) &device2) == S_OK) {
                device->Release();
                return device2;
            }

            device->Release();
        }
    }

    return 0;
}

// FUNCTION: RCRACERS 0x004534f0
void DiCopyInstance(JoystickCaps* p_caps, LPCDIDEVICEINSTANCEA p_instance)
{
    strncpy(p_caps->m_name, p_instance->tszInstanceName, sizeof(p_caps->m_name));
    strncpy(p_caps->m_driver, p_instance->tszProductName, sizeof(p_caps->m_driver));

    if (GET_DIDEVICE_SUBTYPE(p_instance->dwDevType) == DIDEVTYPEJOYSTICK_WHEEL) {
        p_caps->m_features |= 2;
    }
}

// FUNCTION: RCRACERS 0x00453540
void DiCopyCaps(JoystickCaps* p_caps, const DIDEVCAPS* p_devCaps)
{
    if (p_devCaps->dwFlags & DIDC_FORCEFEEDBACK) {
        p_caps->m_features |= 1;
        p_caps->m_axes |= 0x10000000;

        if (!(p_caps->m_features & 2)) {
            p_caps->m_axes |= 0x20000000;
        }
    }

    p_caps->m_buttons = p_devCaps->dwButtons;

    for (unsigned int i = 0; i < (p_devCaps->dwAxes < 6 ? p_devCaps->dwAxes : 6); i++) {
        p_caps->m_axes |= 1 << i;
    }

    if (GET_DIDEVICE_SUBTYPE(p_devCaps->dwDevType) == DIDEVTYPEJOYSTICK_RUDDER) {
        p_caps->m_axes |= 8;

        if (p_devCaps->dwAxes < 4) {
            p_caps->m_axes &= ~4;
        }
    }

    if (p_devCaps->dwPOVs > 0) {
        p_caps->m_axes |= 0x40;
    }
}

// FUNCTION: RCRACERS 0x004535d0
BOOL CALLBACK DiEnumCallback(LPCDIDEVICEINSTANCEA p_instance, LPVOID p_context)
{
    DiEnumContext* context = (DiEnumContext*) p_context;
    BOOL result = DIENUM_CONTINUE;

    if (GET_DIDEVICE_TYPE(p_instance->dwDevType) == DIDEVTYPE_JOYSTICK) {
        JoystickDevice* device = &g_joyDevices[g_joyDeviceCount++];
        device->m_guid = p_instance->guidInstance;

        IDirectInputDevice2A* input = DiCreateDevice(device->m_guid);
        device->m_device = input;

        memset(&device->m_caps, 0, sizeof(device->m_caps));
        DiCopyInstance(&device->m_caps, p_instance);

        DIDEVCAPS caps;
        caps.dwSize = sizeof(caps);

        if (input && input->GetCapabilities(&caps) == DI_OK) {
            DiCopyCaps(&device->m_caps, &caps);
        }

        if (context->m_callback) {
            result = context->m_callback(context->m_count, &device->m_caps, context->m_context);
        }

        context->m_count++;
    }

    return result;
}

// FUNCTION: RCRACERS 0x004536b0
unsigned int DiEnum(JoystickCallback p_callback, void* p_context)
{
    if (g_directInput) {
        DiReleaseDevices();

        DiEnumContext context;
        context.m_callback = p_callback;
        context.m_context = p_context;
        context.m_count = 0;

        if (SUCCEEDED(
                g_directInput->EnumDevices(DIDEVTYPE_JOYSTICK, DiEnumCallback, &context, DIEDFL_ATTACHEDONLY))) {
            return context.m_count;
        }
    }

    return 0;
}

// FUNCTION: RCRACERS 0x00453710
unsigned int DiEnumNone()
{
    return DiEnum(0, 0);
}

// FUNCTION: RCRACERS 0x00453720
void DiConvertState(const JoystickCaps* p_caps, JoystickState* p_state, const DIJOYSTATE* p_joy)
{
    memset(p_state, 0, sizeof(*p_state));
    p_state->m_flags = p_caps->m_axes;
    p_state->m_axis[0] = p_joy->lX - 0x8000;
    p_state->m_axis[1] = p_joy->lY - 0x8000;
    p_state->m_axis[2] = p_joy->lZ - 0x8000;
    p_state->m_axis[3] = p_joy->lRz - 0x8000;
    p_state->m_axis[4] = p_joy->rglSlider[0] - 0x8000;
    p_state->m_axis[5] = p_joy->rglSlider[1] - 0x8000;
    p_state->m_pov = p_joy->rgdwPOV[0];
    p_state->m_buttons = 0;

    for (unsigned int i = 0; i < p_caps->m_buttons; i++) {
        if (p_joy->rgbButtons[i]) {
            p_state->m_buttons |= 1 << i;
        }
    }
}

// FUNCTION: RCRACERS 0x004537c0
bool DiReadState(JoystickDevice* p_device, JoystickState* p_state)
{
    IDirectInputDevice2A* device = p_device->m_device;
    HRESULT result = device->Poll();

    if (result == DIERR_INPUTLOST || result == DIERR_NOTACQUIRED) {
        if (SUCCEEDED(device->Acquire()) && (p_device->m_caps.m_features & 1)) {
            DiCreateEffects(p_device);
        }
    } else if (SUCCEEDED(result)) {
        DIJOYSTATE joy;
        result = device->GetDeviceState(sizeof(joy), &joy);

        if (result == DIERR_INPUTLOST || result == DIERR_NOTACQUIRED) {
            device->Acquire();

            if (SUCCEEDED(result) && (p_device->m_caps.m_features & 1)) {
                DiCreateEffects(p_device);
                return 0;
            }
        } else if (result == DI_OK) {
            DiConvertState(&p_device->m_caps, p_state, &joy);
            return 1;
        }
    }

    return 0;
}

// FUNCTION: RCRACERS 0x00453870
bool DiSetupDevice(JoystickDevice* p_device)
{
    IDirectInputDevice2A* device = p_device->m_device;
    device->SetDataFormat(&c_dfDIJoystick);
    device->SetCooperativeLevel(g_joyWindow, DISCL_EXCLUSIVE | DISCL_FOREGROUND);

    DIPROPDWORD autoCenter;
    autoCenter.diph.dwSize = sizeof(autoCenter);
    autoCenter.diph.dwHeaderSize = sizeof(autoCenter.diph);
    autoCenter.diph.dwObj = 0;
    autoCenter.diph.dwHow = DIPH_DEVICE;
    autoCenter.dwData = DIPROPAUTOCENTER_OFF;
    device->SetProperty(DIPROP_AUTOCENTER, &autoCenter.diph);

    if (FAILED(device->Acquire())) {
        return 0;
    }

    if (p_device->m_caps.m_features & 1) {
        DiCreateEffects(p_device);
    }

    return 1;
}

// FUNCTION: RCRACERS 0x004538f0
bool DiGetState(int p_joystick, JoystickState* p_state)
{
    JoystickDevice* device = DiGetDevice(p_joystick);

    if (device) {
        if (!device->m_device) {
            if (IsEqualGUID(device->m_guid, GUID_NULL)) {
                DiEnumNone();
            }

            device->m_device = DiCreateDevice(device->m_guid);

            if (!device->m_device) {
                return 0;
            }
        }

        if (!device->m_acquired) {
            if (!DiSetupDevice(device)) {
                DiReleaseDevice(device);
                return 0;
            }

            device->m_acquired = 1;
        }

        return DiReadState(device, p_state);
    }

    return 0;
}

// FUNCTION: RCRACERS 0x00453970
void DiReleaseEffects(IDirectInputDevice2A* p_device)
{
    if (g_springEffect) {
        g_springEffect->Stop();
        g_springEffect->Release();
        g_springEffect = 0;
    }

    if (g_vectorEffect) {
        g_vectorEffect->Stop();
        g_vectorEffect->Release();
        g_vectorEffect = 0;
    }

    if (g_effectB) {
        g_effectB->Stop();
        g_effectB->Release();
        g_effectB = 0;
    }

    if (g_damperEffect) {
        g_damperEffect->Stop();
        g_damperEffect->Release();
        g_damperEffect = 0;
    }
}

// FUNCTION: RCRACERS 0x00453a00
void DiCreateEffects(JoystickDevice* p_device)
{
    IDirectInputDevice2A* device = p_device->m_device;
    DiReleaseEffects(device);
    device->SendForceFeedbackCommand(DISFFC_SETACTUATORSON);
    g_springEffect = DiCreateSpring(device);
    g_vectorEffect = DiCreateVectorEffect(device);
    g_effectB = DiCreateEffectB(device);
    g_damperEffect = DiCreateDamper(device);
}

// FUNCTION: RCRACERS 0x00453a50
IDirectInputEffect* DiCreateSpring(IDirectInputDevice2A* p_device)
{
    IDirectInputEffect* effect = 0;

    if (FfCreateSpring(p_device, &effect, -1, 0, 0, 0, 0, -1) == S_FALSE) {
        effect->Release();
        return 0;
    }

    if (effect) {
        DiSetSpring(effect, 0.0f);
        effect->Start(1, 0);
    }

    return effect;
}

// FUNCTION: RCRACERS 0x00453ab0
void DiSetSpring(IDirectInputEffect* p_effect, float p_value)
{
    long force = ClampForce((long) (p_value * 10000.0));

    DICONDITION conditions[2];
    conditions[0].lOffset = 0;
    conditions[0].lPositiveCoefficient = force;
    conditions[0].lNegativeCoefficient = force;
    conditions[0].dwPositiveSaturation = DI_FFNOMINALMAX;
    conditions[0].dwNegativeSaturation = DI_FFNOMINALMAX;
    conditions[0].lDeadBand = 0;
    conditions[1].lOffset = 0;
    conditions[1].lPositiveCoefficient = force;
    conditions[1].lNegativeCoefficient = force;
    conditions[1].dwPositiveSaturation = DI_FFNOMINALMAX;
    conditions[1].dwNegativeSaturation = DI_FFNOMINALMAX;
    conditions[1].lDeadBand = 0;

    DIEFFECT effect;
    effect.dwSize = sizeof(effect);
    effect.dwFlags = 0;
    effect.dwDuration = 0;
    effect.dwSamplePeriod = 0;
    effect.dwGain = 0;
    effect.dwTriggerButton = DIEB_NOTRIGGER;
    effect.dwTriggerRepeatInterval = 0;
    effect.cAxes = 0;
    effect.rgdwAxes = 0;
    effect.rglDirection = 0;
    effect.lpEnvelope = 0;
    effect.cbTypeSpecificParams = sizeof(conditions);
    effect.lpvTypeSpecificParams = conditions;
    p_effect->SetParameters(&effect, DIEP_TYPESPECIFICPARAMS);
}

// FUNCTION: RCRACERS 0x00453b70
IDirectInputEffect* DiCreateVectorEffect(IDirectInputDevice2A* p_device)
{
    IDirectInputEffect* effect = 0;
    long result = FfCreateCustomForce(p_device, &effect, 0, 0);

    if (result == S_FALSE || !effect) {
        result = FfCreateConstant(p_device, &effect, -1, 0, 0, 0, 10000, 0, 10000, -1);
    }

    if (result == S_FALSE) {
        effect->Release();
        effect = 0;
    } else if (effect) {
        DiSetVectorEffect(effect, 0.0f, 0.0f);
        effect->Start(1, 0);
    }

    return effect;
}

// FUNCTION: RCRACERS 0x00453bf0
void DiSetVectorEffect(IDirectInputEffect* p_effect, float p_x, float p_y)
{
    long direction = 0;

    if (p_x != 0.0f || p_y != 0.0f) {
        double angle = -atan2(p_y, p_x);
        direction = (long) ((angle * 57.29577951308232 + 270.0) * 100.0);

        if (direction < 0) {
            direction += (35999 - direction) / 36000u * 36000;
        }

        if (direction >= 36000) {
            direction -= direction / 36000u * 36000;
        }
    }

    FfSetDirected(p_effect, ClampForce((long) (sqrt(p_x * p_x + p_y * p_y) * 10000.0)), direction);
}

// FUNCTION: RCRACERS 0x00453ce0
IDirectInputEffect* DiCreateEffectB(IDirectInputDevice2A* p_device)
{
    IDirectInputEffect* effect = 0;

    if (FfCreateDirected(p_device, &effect, g_directedForceGuid, -1, 10000, 9000, -1) == S_FALSE) {
        effect->Release();
        return 0;
    }

    if (effect) {
        DiSetEffectB(effect, 0.0f);
        effect->Start(1, 0);
    }

    return effect;
}

// FUNCTION: RCRACERS 0x00453d40
void DiSetEffectB(IDirectInputEffect* p_effect, float p_value)
{
    FfSetGain(p_effect, ClampForce((long) (p_value * 10000.0)));
}

// FUNCTION: RCRACERS 0x00453d80
IDirectInputEffect* DiCreateDamper(IDirectInputDevice2A* p_device)
{
    IDirectInputEffect* effect = 0;

    if (FfCreateDamper(p_device, &effect, -1, 1, 0, 0, 0, -1) == S_FALSE) {
        effect->Release();
        return 0;
    }

    if (effect) {
        DiSetDamper(effect, 0.0f);
        effect->Start(1, 0);
    }

    return effect;
}

// FUNCTION: RCRACERS 0x00453de0
void DiSetDamper(IDirectInputEffect* p_effect, float p_value)
{
    long force = ClampForce((long) (p_value * 10000.0));

    DICONDITION condition;
    condition.lOffset = 0;
    condition.lPositiveCoefficient = force;
    condition.lNegativeCoefficient = force;
    condition.dwPositiveSaturation = DI_FFNOMINALMAX;
    condition.dwNegativeSaturation = DI_FFNOMINALMAX;
    condition.lDeadBand = 0;

    DIEFFECT effect;
    effect.dwSize = sizeof(effect);
    effect.dwFlags = 0;
    effect.dwDuration = 0;
    effect.dwSamplePeriod = 0;
    effect.dwGain = 0;
    effect.dwTriggerButton = DIEB_NOTRIGGER;
    effect.dwTriggerRepeatInterval = 0;
    effect.cAxes = 0;
    effect.rgdwAxes = 0;
    effect.rglDirection = 0;
    effect.lpEnvelope = 0;
    effect.cbTypeSpecificParams = sizeof(condition);
    effect.lpvTypeSpecificParams = &condition;
    p_effect->SetParameters(&effect, DIEP_TYPESPECIFICPARAMS);
}

// FUNCTION: RCRACERS 0x00453e80
void JoySetSpring(int p_joystick, float p_value)
{
    JoystickDevice* device = DiGetDevice(p_joystick);

    if (device && (device->m_caps.m_features & 1) && g_springEffect) {
        DiSetSpring(g_springEffect, p_value);
    }
}

// FUNCTION: RCRACERS 0x00453eb0
void JoySetForceVector(int p_joystick, float p_x, float p_y, float p_z)
{
    JoystickDevice* device = DiGetDevice(p_joystick);

    if (device && (device->m_caps.m_features & 1) && g_vectorEffect) {
        DiSetVectorEffect(g_vectorEffect, p_x, p_y);
    }
}

// FUNCTION: RCRACERS 0x00453ee0
void JoySetForceB(int p_joystick, float p_value)
{
    JoystickDevice* device = DiGetDevice(p_joystick);

    if (device && (device->m_caps.m_features & 1) && g_effectB) {
        DiSetEffectB(g_effectB, p_value);
    }
}

// FUNCTION: RCRACERS 0x00453f10
void JoySetDamper(int p_joystick, float p_value)
{
    JoystickDevice* device = DiGetDevice(p_joystick);

    if (device && (device->m_caps.m_features & 1) && g_damperEffect) {
        DiSetDamper(g_damperEffect, p_value);
    }
}
