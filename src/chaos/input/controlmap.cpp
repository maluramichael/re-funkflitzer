#include "chaos/input/controlmap.h"

#include <string.h>

// GLOBAL: RCRACERS 0x0046dfa0
ControlInfo g_controlInfo[CONTROL_COUNT] = {
    {"NoAction", 0, 0, 10, 100},
    {"Accelerate", 1, 0, 10, 100},
    {"Brake", 1, 0, 10, 100},
    {"TurnLeft", 2, 0, 10, 100},
    {"TurnRight", 2, 0, 10, 100},
    {"EdgeBoost", 0, 0, 10, 100},
    {"TurnBoost", 0, 0, 10, 100},
    {"PreJump", 0, 0, 10, 100},
    {"Jump", 0, 0, 10, 100},
    {"Fire", 0, 0, 10, 100},
    {"Trick1", 3, 1, 10, 100},
    {"Trick2", 3, 1, 10, 100},
    {"Trick3", 3, 1, 10, 100},
    {"Trick4", 3, 1, 10, 100},
    {"Trick5", 3, 1, 10, 100},
    {"Trick6", 3, 1, 10, 100},
    {"Trick7", 3, 1, 10, 100},
    {"Trick8", 3, 1, 10, 100},
    {"CameraModeInc", 6, 1, 10, 100},
    {"CameraModeDec", 6, 1, 10, 100},
    {"CameraOrbitLeft", 4, 0, 10, 100},
    {"CameraOrbitRight", 4, 0, 10, 100},
    {"CameraCloser", 5, 0, 10, 100},
    {"CameraAway", 5, 0, 10, 100},
    {"CameraRaise", 5, 0, 10, 100},
    {"CameraLower", 5, 0, 10, 100},
    {"CameraZoomIn", 5, 0, 10, 100},
    {"CameraZoomOut", 5, 0, 10, 100},
    {"WirePrevObject", 0, 0, 10, 100},
    {"WireNextObject", 0, 0, 10, 100},
    {"WireFlaggedObjects", 0, 1, 10, 100},
    {"WireTransponders", 0, 1, 10, 100},
    {"WireAllObjects", 0, 1, 10, 100},
    {"ReloadINIConfigs", 0, 1, 10, 100},
    {"SavePointText", 0, 1, 10, 100},
    {"PauseGame", 0, 1, 10, 100},
};

// GLOBAL: RCRACERS 0x010f4ebc
BindingNode* BindingNode::s_free;

// next node of the free list, which grows in blocks of 20
inline BindingNode* TakeNode()
{
    if (!BindingNode::s_free) {
        BindingNode* node = (BindingNode*) ::operator new(20 * sizeof(BindingNode));

        for (int i = 0; i < 20; i++) {
            node->m_next = BindingNode::s_free;
            BindingNode::s_free = node;
            node++;
        }
    }

    BindingNode** next = &BindingNode::s_free->m_next;
    BindingNode* result = BindingNode::s_free;
    BindingNode::s_free = *next;
    return result;
}

// the one message NextMessage hands out; inline, so that the PDB has a name for it
inline ControlMessage* GetMessageBuffer()
{
    static ControlMessage message;
    return &message;
}

// FUNCTION: RCRACERS 0x0044f710
const ControlInfo* GetControlInfo(int p_control)
{
    if (p_control > 0 && p_control < CONTROL_COUNT) {
        return &g_controlInfo[p_control];
    }

    return 0;
}

// FUNCTION: RCRACERS 0x0044f730
void ControlMap::RemoveDevice(Control* p_control, unsigned int p_device)
{
    BindingNode* kept = 0;

    while (p_control->m_bindings) {
        BindingNode* node = p_control->m_bindings;
        p_control->m_bindings = node->m_next;

        if (node->m_device == p_device) {
            delete node;
        }
        else {
            node->m_next = kept;
            kept = node;
        }
    }

    while (kept) {
        BindingNode* node = kept;
        kept = node->m_next;
        node->m_next = p_control->m_bindings;
        p_control->m_bindings = node;
    }
}

// FUNCTION: RCRACERS 0x0044f790
bool ControlMap::IsActive(const Control* p_control, unsigned int* p_device, int* p_count)
{
    if (p_control->m_bindings) {
        for (unsigned int device = 0; device < 6; device++) {
            if (m_device == device) {
                int count = 0;

                for (BindingNode* node = p_control->m_bindings; node; node = node->m_next) {
                    if (node->m_device == device) {
                        if (!node->IsDown()) {
                            count = 0;
                            break;
                        }

                        count++;
                    }
                }

                if (count > 0) {
                    if (p_device) {
                        *p_device = device;
                    }

                    if (p_count) {
                        *p_count = count;
                    }

                    return 1;
                }
            }
        }
    }

    return 0;
}

// FUNCTION: RCRACERS 0x0044f810
float ControlMap::ScaleAxis(int p_control, Binding* p_binding)
{
    float value = p_binding->GetAxisValue();
    const ControlInfo* info = GetControlInfo(p_control);

    if (info) {
        float deadZone = info->m_deadZone * 0.01f;
        float range = info->m_saturation * 0.01f - deadZone;
        float scale = range > 0.01f ? 1.0f / range : 100.0f;

        if (value > 0.0f) {
            if (value < deadZone) {
                return 0.0f;
            }

            return (value - deadZone) * scale;
        }

        if (-deadZone < value) {
            return 0.0f;
        }

        return -((deadZone + value) * scale);
    }

    return value;
}

// FUNCTION: RCRACERS 0x0044f8d0
float ControlMap::GetControlValue(const Control* p_control)
{
    for (unsigned int device = 0; device < 6; device++) {
        if (m_device == device) {
            int count = 0;

            for (BindingNode* node = p_control->m_bindings; node; node = node->m_next) {
                if (node->m_device == device) {
                    if (!node->IsDown()) {
                        count = 0;
                        break;
                    }

                    count++;
                }
            }

            if (count > 0) {
                float value = 1.0f;

                if (!p_control->m_once) {
                    for (BindingNode* node = p_control->m_bindings; node; node = node->m_next) {
                        if (node->m_device == device && node->m_type == 2) {
                            value = ScaleAxis(p_control->m_id, node);
                            break;
                        }
                    }
                }

                return value;
            }
        }
    }

    return 0.0f;
}

// FUNCTION: RCRACERS 0x0044f980
float ControlMap::GetValue(int p_control)
{
    Control* control = GetControl(p_control);

    if (control) {
        return GetControlValue(control);
    }

    return 0.0f;
}

// FUNCTION: RCRACERS 0x0044f9b0
ControlMap::ControlMap()
{
    const ControlInfo* info = g_controlInfo;
    m_device = 0;

    for (int i = 0; i < CONTROL_COUNT; i++, info++) {
        m_controls[i].m_bindings = 0;
        m_controls[i].m_id = i;
        m_controls[i].m_group = info->m_group;
        m_controls[i].m_once = info->m_once;
    }

    Reset();
}

// FUNCTION: RCRACERS 0x0044fa00
Control* ControlMap::GetControl(int p_control)
{
    if (p_control > 0 && p_control < CONTROL_COUNT) {
        return &m_controls[p_control];
    }

    return 0;
}

// FUNCTION: RCRACERS 0x0044fa20
void ControlMap::RemoveBindings(int p_control, unsigned int p_device)
{
    Control* control = GetControl(p_control);

    if (control) {
        RemoveDevice(control, p_device);
    }
}

// FUNCTION: RCRACERS 0x0044fa50
void ControlMap::Clear()
{
    for (int i = 0; i < CONTROL_COUNT; i++) {
        for (int device = 0; device < 6; device++) {
            RemoveDevice(&m_controls[i], device);
        }
    }
}

// FUNCTION: RCRACERS 0x0044fa80
void ControlMap::Reset()
{
    for (int i = 0; i < CONTROL_COUNT; i++) {
        m_controls[i].m_down = 0;
    }

    for (int group = 0; group < CONTROL_GROUPS; group++) {
        m_current[group] = 0;
        m_last[group] = 0;
    }

    m_next = 0;
}

// FUNCTION: RCRACERS 0x0044fac0
ControlMessage* ControlMap::NextMessage()
{
    if (!m_next) {
        memcpy(m_last, m_current, sizeof(m_last));
        memset(m_current, 0, sizeof(m_current));

        int bestDevice[CONTROL_GROUPS];
        int bestCount[CONTROL_GROUPS];
        memset(bestDevice, 0, sizeof(bestDevice));
        memset(bestCount, 0, sizeof(bestCount));

        for (int i = 0; i < CONTROL_COUNT; i++) {
            Control* control = &m_controls[i];

            if (control->m_group) {
                int device;
                int count;

                if (IsActive(control, (unsigned int*) &device, &count) &&
                    (!m_current[control->m_group] || device < bestDevice[control->m_group] ||
                     count > bestCount[control->m_group])) {
                    m_current[control->m_group] = control;
                    bestDevice[control->m_group] = device;
                    bestCount[control->m_group] = count;
                }
            }
        }

        m_next = m_controls;
    }

    for (Control* control = m_next; control < &m_controls[CONTROL_COUNT]; control++) {
        unsigned char down = control->m_group ? control == m_current[control->m_group] : IsActive(control, 0, 0);
        unsigned char report = down;

        if (control->m_once) {
            if (down && control->m_down) {
                report = 0;
            }
        }
        else if (!down) {
            if (control->m_group) {
                if (!m_current[control->m_group] && control == m_last[control->m_group]) {
                    report = 1;
                }
            }
            else if (control->m_down) {
                report = 1;
            }
        }

        control->m_down = down;

        if (report) {
            ControlMessage* message = GetMessageBuffer();
            message->m_control = control->m_id;

            if (down) {
                message->m_value = GetControlValue(control);
            }
            else {
                message->m_value = 0.0f;
            }

            m_next = control + 1;
            return message;
        }
    }

    m_next = 0;
    return 0;
}

// FUNCTION: RCRACERS 0x0044fca0
bool ControlMap::AddBinding(const Binding* p_binding, int p_control)
{
    BindingNode binding(*p_binding);
    Control* control = GetControl(p_control);

    if (!control || binding.m_device >= 6) {
        return 0;
    }

    switch (binding.m_type) {
    case 0:
        if (binding.m_device != 0 || binding.m_subType != 0) {
            return 0;
        }

        break;
    case 1:
        if (binding.m_subType != 0 || binding.m_code >= 8) {
            return 0;
        }

        break;
    case 2:
        if (binding.m_subType != 2 || binding.m_code >= 6) {
            return 0;
        }

        break;
    case 3:
        if (binding.m_subType != 2 || binding.m_code == 0 || binding.m_code >= 5) {
            return 0;
        }

        break;
    default:
        return 0;
    }

    if (binding.m_type == 2) {
        if (fabs(binding.m_scale) <= g_axisDeadZone) {
            return 0;
        }

        binding.m_scale = binding.m_scale > 0.0f ? 1.0f : -1.0f;
    }

    if (strlen(binding.GetName()) == 0) {
        return 0;
    }

    BindingNode* node;

    for (node = control->m_bindings; node; node = node->m_next) {
        if (node->Equals(binding)) {
            return 1;
        }
    }

    node = TakeNode();
    *node = binding;
    node->m_next = 0;

    if (control->m_bindings) {
        BindingNode* last = control->m_bindings;

        while (last->m_next) {
            last = last->m_next;
        }

        last->m_next = node;
    }
    else {
        control->m_bindings = node;
    }

    return 1;
}

// FUNCTION: RCRACERS 0x0044fe70
bool ControlMap::AddKey(unsigned char p_key, int p_control)
{
    Binding binding;
    binding.m_device = 0;
    binding.m_type = 0;
    binding.m_code = p_key;
    binding.m_subType = 0;
    binding.m_scale = 1.0f;
    return AddBinding(&binding, p_control);
}

// FUNCTION: RCRACERS 0x0044feb0
bool ControlMap::AddButton(unsigned char p_device, unsigned char p_button, int p_control)
{
    Binding binding;
    binding.m_device = p_device;
    binding.m_type = 1;
    binding.m_code = p_button;
    binding.m_subType = 0;
    binding.m_scale = 1.0f;
    return AddBinding(&binding, p_control);
}

// FUNCTION: RCRACERS 0x0044fef0
bool ControlMap::AddAxis(unsigned char p_device, unsigned char p_axis, int p_direction, int p_control)
{
    Binding binding;
    binding.m_device = p_device;
    binding.m_type = 2;
    binding.m_code = p_axis;
    binding.m_subType = 2;
    binding.m_scale = (float) p_direction;
    return AddBinding(&binding, p_control);
}

// FUNCTION: RCRACERS 0x0044ff30
void ControlMap::GetBindingText(int p_control, unsigned int p_device, char* p_text)
{
    *p_text = 0;
    Control* control = GetControl(p_control);

    if (control) {
        for (BindingNode* node = control->m_bindings; node; node = node->m_next) {
            if (node->m_device == p_device) {
                const char* name = node->GetName();

                if (name) {
                    if (*p_text) {
                        strcat(p_text, " ");
                    }

                    strcat(p_text, name);
                }
            }
        }
    }
}

// FUNCTION: RCRACERS 0x0044fff0
bool ControlMap::Load(const char* p_name)
{
    char path[MAX_PATH];
    char value[80];

    Clear();
    m_device = 0;
    BuildPath(path, p_name, 0);

    if (IsFile(path)) {
    for (int device = 0; device < 6; device++) {
        if (GetPrivateProfileStringA(g_input.GetDeviceName(device), "active", 0, value, sizeof(value) - 1, path) &&
            _stricmp(value, "true") == 0) {
            m_device = device;
        }

        const ControlInfo* info = &g_controlInfo[1];

        for (int control = 1; control < CONTROL_COUNT; control++, info++) {
            if (GetPrivateProfileStringA(g_input.GetDeviceName(device), info->m_name, 0, value,
                                         sizeof(value) - 1, path)) {
                char* word = value;

                while (*word) {
                    char* end = word;

                    while (*end && *end != ' ') {
                        end++;
                    }

                    if (*end) {
                        *end++ = 0;
                    }

                    Binding binding;

                    if (binding.Parse(device, word)) {
                        AddBinding(&binding, control);
                    }

                    word = end;
                }
            }
        }
    }

        return 1;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x00450130
bool IsFile(const char* p_path)
{
    WIN32_FIND_DATAA data;
    HANDLE find = FindFirstFileA(p_path, &data);

    if (find != INVALID_HANDLE_VALUE) {
        FindClose(find);

        if (!(data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
            return 1;
        }
    }

    return 0;
}

// FUNCTION: RCRACERS 0x00450170
bool ControlMap::Save(const char* p_name)
{
    char path[MAX_PATH];
    char value[80];

    BuildPath(path, p_name, 0);
    SetFileAttributesA(path, FILE_ATTRIBUTE_NORMAL);
    DeleteFileA(path);

    for (unsigned int device = 0; device < 6; device++) {
        WritePrivateProfileStringA(g_input.GetDeviceName(device), "active", m_device == device ? "true" : "false",
                                   path);

        const ControlInfo* info = &g_controlInfo[1];

        for (int control = 1; control < CONTROL_COUNT; control++, info++) {
            GetBindingText(control, device, value);

            if (value[0]) {
                WritePrivateProfileStringA(g_input.GetDeviceName(device), info->m_name, value, path);
            }
        }
    }

    return 1;
}
