#ifndef CONTROLMAP_H
#define CONTROLMAP_H

#include "chaos/input/gameinput.h"
#include "chaos/io/inifile.h"

#include <math.h>

#define CONTROL_COUNT 36
#define CONTROL_GROUPS 7

extern const float g_axisDeadZone;

// a binding in the list of a control, taken from a free list
struct BindingNode : public Binding {
    BindingNode(const Binding& p_binding) : m_next(0)
    {
        m_device = p_binding.m_device;
        m_type = p_binding.m_type;
        m_code = p_binding.m_code;
        m_subType = p_binding.m_subType;
        m_scale = p_binding.m_scale;
    }

    static void operator delete(void* p_node)
    {
        ((BindingNode*) p_node)->m_next = s_free;
        s_free = (BindingNode*) p_node;
    }

    BindingNode* m_next; // 0x08

    static BindingNode* s_free;
};

// one row of the table of all controls, SIZE 0x14
struct ControlInfo {
    const char* m_name;       // 0x00
    int m_group;              // 0x04
    unsigned char m_once;     // 0x08
    int m_deadZone;           // 0x0c, percent
    int m_saturation;         // 0x10, percent
};

// one game control with everything assigned to it, SIZE 0x10
struct Control {
    BindingNode* m_bindings; // 0x00
    int m_id;                // 0x04
    int m_group;             // 0x08, only one control of a group is active, 0 = no group
    unsigned char m_once;    // 0x0c, reported only when it goes down
    unsigned char m_down;    // 0x0d
};

// message 0x65
struct ControlMessage : public Message {
    ControlMessage() { m_id = 0x65; }
    ~ControlMessage() {}

    int m_control; // 0x04
    float m_value; // 0x08
};

// assignment of the inputs to the game controls
class ControlMap {
public:
    ControlMap();

    bool IsActive(const Control* p_control, unsigned int* p_device, int* p_count);
    float ScaleAxis(int p_control, Binding* p_binding);
    float GetControlValue(const Control* p_control);
    float GetValue(int p_control);
    Control* GetControl(int p_control);
    void RemoveDevice(Control* p_control, unsigned int p_device);
    void RemoveBindings(int p_control, unsigned int p_device);
    void Clear();
    void Reset();
    ControlMessage* NextMessage();
    bool AddBinding(const Binding* p_binding, int p_control);
    bool AddKey(unsigned char p_key, int p_control);
    bool AddButton(unsigned char p_device, unsigned char p_button, int p_control);
    bool AddAxis(unsigned char p_device, unsigned char p_axis, int p_direction, int p_control);
    void GetBindingText(int p_control, unsigned int p_device, char* p_text);
    bool Load(const char* p_name);
    bool Save(const char* p_name);

    Control m_controls[CONTROL_COUNT]; // 0x000
    Control* m_next;                   // 0x240, next control to report
    Control* m_current[CONTROL_GROUPS]; // 0x244
    Control* m_last[CONTROL_GROUPS];    // 0x260
    unsigned int m_device;              // 0x27c, the device in use
};

const ControlInfo* GetControlInfo(int p_control);
bool IsFile(const char* p_path);

#endif
