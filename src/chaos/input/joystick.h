#ifndef JOYSTICK_H
#define JOYSTICK_H

#include <windows.h>

// joysticks through DirectInput (with force feedback) or, without it, through winmm

struct IDirectInputDevice2A;

// what GameInputManager keeps of a joystick
struct JoystickInfo {
    char m_data[0x10c];
};

struct JoystickState {
    unsigned int m_flags;   // 0x00, bit 0 to 5: axis valid, bit 6: hat valid
    int m_axis[6];          // 0x04, -32768 to 32767
    int m_pov;              // 0x1c, hundredths of degrees, 36000 and above: centered
    unsigned int m_buttons; // 0x20
};

// what the driver knows about a joystick, SIZE 0x214
struct JoystickCaps {
    unsigned int m_axes;     // 0x00, bit 0: x, bit 1: y
    unsigned int m_buttons;  // 0x04
    unsigned int m_features; // 0x08
    char m_name[260];        // 0x0c
    char m_driver[260];      // 0x110
};

// a joystick opened through DirectInput, SIZE 0x22c
struct JoystickDevice {
    GUID m_guid;                    // 0x00
    IDirectInputDevice2A* m_device; // 0x10
    JoystickCaps m_caps;            // 0x14
    unsigned char m_acquired;       // 0x228
};

// returns 0 to end the enumeration
typedef int(__stdcall* JoystickCallback)(int p_index, const JoystickCaps* p_caps, void* p_context);

// enumeration callback of the game, not rebuilt yet
int __stdcall OnJoystickFound(int p_index, const JoystickCaps* p_caps, void* p_context);

void JoyOpen(HWND p_window);
void JoyClose();
unsigned int JoyEnum(JoystickCallback p_callback, JoystickInfo* p_joysticks);
bool JoyGetState(int p_joystick, JoystickState* p_state);
void JoySetForceA(int p_joystick, float p_value);
void JoySetForceVector(int p_joystick, float p_x, float p_y, float p_z);
void JoySetForceB(int p_joystick, float p_value);
void JoySetForceC(int p_joystick, float p_value);

// the winmm side
bool MmGetCaps(unsigned int p_joystick, JoystickCaps* p_caps);
unsigned int MmEnum(JoystickCallback p_callback, void* p_context);
bool MmGetState(int p_joystick, JoystickState* p_state);

// the DirectInput side
bool DiOpen(HINSTANCE p_instance);
void DiClose();
unsigned int DiEnum(JoystickCallback p_callback, void* p_context);
bool DiGetState(int p_joystick, JoystickState* p_state);
JoystickDevice* DiGetDevice(unsigned int p_index);
void DiReleaseDevice(JoystickDevice* p_device);

extern JoystickDevice g_joyDevices[32];
extern unsigned int g_joyDeviceCount;

#endif
