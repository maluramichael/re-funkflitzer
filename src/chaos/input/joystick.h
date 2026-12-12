#ifndef JOYSTICK_H
#define JOYSTICK_H

#include <windows.h>

// DirectInput wrapper, not rebuilt yet

struct JoystickInfo {
    char m_data[0x10c];
};

struct JoystickState {
    unsigned int m_flags;   // 0x00, bit 0 to 5: axis valid, bit 6: hat valid
    int m_axis[6];          // 0x04, -32768 to 32767
    int m_pov;              // 0x1c, hundredths of degrees, 36000 and above: centered
    unsigned int m_buttons; // 0x20
};

typedef BOOL(__stdcall* JoystickCallback)(const void* p_device, void* p_context);

// enumeration callback of the game, not rebuilt yet
BOOL __stdcall OnJoystickFound(const void* p_device, void* p_context);

void JoyOpen(HWND p_window);
void JoyClose();
unsigned int JoyEnum(JoystickCallback p_callback, JoystickInfo* p_joysticks);
bool JoyGetState(int p_joystick, JoystickState* p_state);
void JoySetForceA(int p_joystick, float p_value);
void JoySetForceVector(int p_joystick, float p_x, float p_y, float p_z);
void JoySetForceB(int p_joystick, float p_value);
void JoySetForceC(int p_joystick, float p_value);

#endif
