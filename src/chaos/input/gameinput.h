#ifndef GAMEINPUT_H
#define GAMEINPUT_H

#include "chaos/input/joystick.h"
#include "chaos/misc/simbase.h"
#include "math/vector3.h"

struct InputEvent;

// One input assigned to a game control
class Binding {
public:
    float GetAxisValue();
    bool IsDown();
    const char* GetName();
    bool Parse(unsigned int p_device, const char* p_name);
    int Equals(const Binding& p_other) const;

    unsigned char m_device;  // 0x00, 0 = keyboard, 1 = mouse, 2 and up = joystick
    unsigned char m_type;    // 0x01, 0 = key, 1 = button, 2 = axis, 3 = hat
    unsigned char m_code;    // 0x02, key, button, axis or hat direction
    unsigned char m_subType; // 0x03, 2 for an analog axis; in an event 0 = pressed, 1 = released
    float m_scale;           // 0x04, the sign selects the half of the axis; in an event the value
};

// message 0xc9
struct InputEvent : public Message, public Binding {};

// passes input events to the registered objects until one of them takes it
// VTABLE: RCRACERS 0x0046387c
class GameInputConsumers : public SimGroup {
public:
    GameInputConsumers();
    virtual bool OnMessage(const Message& p_message);
};

// values of one device
struct DeviceState {
    float m_axis[6];         // 0x00
    unsigned char m_buttons; // 0x18
    unsigned char m_hat;     // 0x19
};

// Keyboard, mouse and joystick state. Name from the RTTI of the original.
// VTABLE: RCRACERS 0x00463868
class GameInputManager : public SimObject {
public:
    GameInputManager();
    ~GameInputManager();
    virtual bool OnMessage(const Message& p_message);

    void SetForceA(float p_value);
    void SetForceVector(const Vector3& p_force);
    void SetForceB(float p_value);
    void SetForceC(float p_value);
    bool OnUpdate(const Message& p_message);
    bool OnInput(const Message& p_message);
    void Open();
    void Close();
    int GetDeviceCount();
    const char* GetDeviceName(unsigned int p_device);
    unsigned int GetActiveAxes(unsigned int p_device);
    bool IsAxisInMask(const Binding* p_binding, unsigned int p_mask);
    void MoveAxis(Binding* p_binding);
    bool IsKeyDown(unsigned int p_key);
    bool IsButtonDown(unsigned int p_device, unsigned int p_button);
    float GetAxis(unsigned int p_device, unsigned int p_axis);
    unsigned char GetHat(unsigned int p_device);
    void ResetKeyQueue();
    void PressKey(unsigned char p_key);
    void ReleaseKey(unsigned char p_key);
    void SetMouseState(int p_x, int p_y, unsigned int p_buttons);

    DeviceState m_devices[6];       // 0x08
    bool m_keys[0x100];             // 0xb0
    int m_mouse[2];                 // 0x1b0, last mouse position
    unsigned int m_joystickCount;   // 0x1b8
    unsigned char m_lastButtons[4]; // 0x1bc
    JoystickInfo m_joysticks[4];    // 0x1c0
};

extern GameInputManager g_input;
extern GameInputConsumers g_inputListeners;
extern HWND g_window;

#endif
