#ifndef JOYSTICK_H
#define JOYSTICK_H

#include <windows.h>

// joysticks through DirectInput (with force feedback) or, without it, through winmm

struct IDirectInputDevice2A;
struct IDirectInputEffect;

// what GameInputManager keeps of a joystick, SIZE 0x10c
struct JoystickInfo {
    char m_name[260];         // 0x00
    unsigned int m_buttons;   // 0x104
    unsigned int m_axisCount; // 0x108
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

// enumeration callback of the game, p_context points to four JoystickInfo
int __stdcall OnJoystickFound(int p_index, const JoystickCaps* p_caps, void* p_context);

void JoyOpen(HWND p_window);
void JoyClose();
unsigned int JoyEnum(JoystickCallback p_callback, JoystickInfo* p_joysticks);
bool JoyGetState(int p_joystick, JoystickState* p_state);
void JoySetSpring(int p_joystick, float p_value);
void JoySetForceVector(int p_joystick, float p_x, float p_y, float p_z);
void JoySetForceB(int p_joystick, float p_value);
void JoySetDamper(int p_joystick, float p_value);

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
void DiReleaseDevices();
IDirectInputDevice2A* DiCreateDevice(const GUID& p_guid);
unsigned int DiEnumNone();
bool DiReadState(JoystickDevice* p_device, JoystickState* p_state);
bool DiSetupDevice(JoystickDevice* p_device);

// force feedback: spring, directed force, a second directed effect (only its gain
// changes) and damper for the device in use
void DiReleaseEffects(IDirectInputDevice2A* p_device);
void DiCreateEffects(JoystickDevice* p_device);
IDirectInputEffect* DiCreateSpring(IDirectInputDevice2A* p_device);
void DiSetSpring(IDirectInputEffect* p_effect, float p_value);
IDirectInputEffect* DiCreateVectorEffect(IDirectInputDevice2A* p_device);
void DiSetVectorEffect(IDirectInputEffect* p_effect, float p_x, float p_y);
IDirectInputEffect* DiCreateEffectB(IDirectInputDevice2A* p_device);
void DiSetEffectB(IDirectInputEffect* p_effect, float p_value);
IDirectInputEffect* DiCreateDamper(IDirectInputDevice2A* p_device);
void DiSetDamper(IDirectInputEffect* p_effect, float p_value);

// effect helpers (effects.cpp)
long FfSetGain(IDirectInputEffect* p_effect, long p_gain);
long FfSetDirected(IDirectInputEffect* p_effect, long p_magnitude, unsigned long p_direction);
long FfCreateCustomForce(IDirectInputDevice2A* p_device, IDirectInputEffect** p_effect, long p_magnitude,
                         long p_direction);
long FfCreateDirected(IDirectInputDevice2A* p_device, IDirectInputEffect** p_effect, const GUID& p_guid,
                      long p_duration, long p_gain, long p_direction, long p_button);
long FfCreateSpring(IDirectInputDevice2A* p_device, IDirectInputEffect** p_effect, long p_duration,
                    long p_coefficientX, long p_offsetX, long p_coefficientY, long p_offsetY, long p_button);
long FfCreateDamper(IDirectInputDevice2A* p_device, IDirectInputEffect** p_effect, long p_duration,
                    long p_coefficientX, long p_offsetX, long p_coefficientY, long p_offsetY, long p_button);
long FfCreateCondition(IDirectInputDevice2A* p_device, IDirectInputEffect** p_effect, int p_type, long p_duration,
                       long p_coefficientX, long p_offsetX, long p_coefficientY, long p_offsetY, long p_button);
long FfCreateConstant(IDirectInputDevice2A* p_device, IDirectInputEffect** p_effect, long p_duration,
                      long p_direction, long p_magnitude, long p_attackTime, long p_attackLevel, long p_fadeTime,
                      long p_fadeLevel, long p_button);

extern JoystickDevice g_joyDevices[32];
extern unsigned int g_joyDeviceCount;

#endif
