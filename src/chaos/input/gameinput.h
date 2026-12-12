#ifndef GAMEINPUT_H
#define GAMEINPUT_H

// Keyboard and joystick state
class GameInput {
public:
    GameInput();
    virtual ~GameInput();
    bool IsKeyDown(unsigned int p_key);
    bool IsButtonDown(unsigned int p_device, unsigned int p_button);
    float GetAxis(unsigned int p_device, unsigned int p_axis);
    unsigned char GetHat(unsigned int p_device);

    char m_unk0x04[0x1ac];
};

// One input assigned to a game control
class Binding {
public:
    float GetAxisValue();
    bool IsDown();

    unsigned char m_device;  // 0x00, joystick number
    unsigned char m_type;    // 0x01, 0 = key, 1 = button, 2 = axis, 3 = hat
    unsigned char m_code;    // 0x02, key, button, axis or hat direction
    unsigned char m_subType; // 0x03, 2 for an analog axis
    float m_scale;           // 0x04, the sign selects the half of the axis
};

extern GameInput g_input;

#endif
