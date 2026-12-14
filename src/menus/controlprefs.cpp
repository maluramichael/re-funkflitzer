// the option screens for the controls: the bindings of the players, and the tuning of the joystick
#include "menus/screens.h"

#include "chaos/input/controlmap.h"
#include "shell/controls.h"
#include "sim/race.h"

#include <string.h>
#include <windows.h>

extern ControlMap g_controls[4];
extern Vehicles g_vehicles;
extern int g_forceFeedback; // sim/vehicle.cpp
extern int g_digitalInput;

TBIButton* __fastcall FindButton(int p_id, int p_unk0x28); // 0x432f00
void Unk0x00429e30();                                     // 0x429e30, redraws the bindings
void __fastcall OpenTuningPrefs();                         // 0x42b1a0

class BindingCapture;

void __fastcall CenterCursor();
bool __fastcall NeedsRelease(const Binding* p_binding);
void __fastcall SelectDevice(int p_device);
void __fastcall SelectBindingPlayer(int p_player);
int __fastcall OnControlPrefs(int p_id, int p_value);
int __fastcall OnTuningPrefs(int p_id, int p_value);

// waits for the input that is to be assigned to a game control, name invented; SIZE 0x2c
// VTABLE: RCRACERS 0x00463468
class BindingCapture : public SimObject {
public:
    BindingCapture();
    ~BindingCapture();
    virtual bool OnMessage(const Message& p_message);

    void Start(TBIButton* p_button, int p_control);
    void Finish();
    bool OnInput(const InputEvent* p_event);

    TBIButton* m_button;       // 0x08, the field of the control
    int m_control;             // 0x0c, 0 = not waiting
    int m_timeout;             // 0x10
    int m_blinkTime;           // 0x14
    int m_blink;               // 0x18
    bool m_hasFirst;           // 0x1c, a key that only counts when another one follows
    Binding m_first;           // 0x20
    unsigned int m_activeAxes; // 0x28, deflected when the waiting started
};

// GLOBAL: RCRACERS 0x00463430
extern const unsigned char g_modifierKeys[3] = {VK_SHIFT, VK_CONTROL, VK_MENU};

// GLOBAL: RCRACERS 0x00463434
extern const unsigned char g_reservedKeys[17] = {VK_F1,  VK_F2,  VK_F3,  VK_F4,  VK_F5,     VK_F6,
                                                 VK_F7,  VK_F8,  VK_F9,  VK_F10, VK_F11,    VK_F12,
                                                 VK_F13, VK_F14, VK_F15, VK_ESCAPE, VK_PAUSE};

// the ids of the buttons of one choice, 0 terminated
// GLOBAL: RCRACERS 0x00463448
extern const int g_deviceChoices[4] = {0x4b7, 0x4b8, 0x4b9, 0};

// GLOBAL: RCRACERS 0x00463458
extern const int g_playerChoices[3] = {0x4b5, 0x4b6, 0};

// GLOBAL: RCRACERS 0x010d9120
int g_controlPrefsPage;

// GLOBAL: RCRACERS 0x010d9124
int g_tuningPrefsPage;

// GLOBAL: RCRACERS 0x010d9128
POINT g_savedCursor;

// GLOBAL: RCRACERS 0x010d9130
TBFont* g_bindingFont;

// GLOBAL: RCRACERS 0x010d9134
BindingCapture* g_capture;

// GLOBAL: RCRACERS 0x010d9138
int g_bindingPlayer;

// GLOBAL: RCRACERS 0x010d913c
int g_bindingDevice;

// GLOBAL: RCRACERS 0x010d9140
int g_deviceCount;


inline int Limit(int p_value, int p_min, int p_max)
{
    return p_value >= p_max ? p_max : p_value <= p_min ? p_min : p_value;
}

// FUNCTION: RCRACERS 0x00429e90
BindingCapture::BindingCapture() : m_button(0), m_control(0)
{
    g_inputListeners.Add(this);
}

// FUNCTION: RCRACERS 0x00429ec0
BindingCapture::~BindingCapture()
{
    g_inputListeners.Remove(this);
}

// FUNCTION: RCRACERS 0x00429ee0
void BindingCapture::Start(TBIButton* p_button, int p_control)
{
    m_button = p_button;
    m_control = p_control;
    p_button->m_redraw = 1;
    GetCursorPos(&g_savedCursor);
    ShowCursor(0);
    CenterCursor();

    m_activeAxes = 0;

    if (g_bindingDevice >= 2) {
        m_activeAxes = g_input.GetActiveAxes(g_bindingDevice);
    }

    g_controls[g_bindingPlayer].RemoveBindings(m_control, g_bindingDevice);

    DWORD now = GetTickCount();
    m_timeout = now + 5000;
    m_blinkTime = now + 333;
    m_blink = 1;
    m_hasFirst = 0;
}

// FUNCTION: RCRACERS 0x00429f80
void __fastcall CenterCursor()
{
    HWND window = g_window;

    if (window) {
        RECT rect;

        if (GetClientRect(window, &rect)) {
            POINT point;
            point.x = (rect.left + rect.right) / 2;
            point.y = (rect.top + rect.bottom) / 2;
            ClientToScreen(window, &point);
            SetCursorPos(point.x, point.y);
        }
    }
}

// FUNCTION: RCRACERS 0x00429ff0
void BindingCapture::Finish()
{
    if (m_control) {
        char text[0x100];
        g_controls[g_bindingPlayer].GetBindingText(m_control, g_bindingDevice, text);

        if (text[0]) {
            int first;
            int last;

            if (m_control == 0x12 || m_control == 0x13) {
                first = 1;
                last = 0x23;
            } else if (m_control >= 1 && m_control <= 0x13) {
                first = 1;
                last = 0x13;
            } else if (m_control >= 0x12 && m_control <= 0x1b) {
                first = 0x12;
                last = 0x1b;
            } else {
                first = m_control;
                last = m_control;
            }

            // the same input must not be left on another control
            for (int player = 0; player < 4; player++) {
                for (int control = first; control <= last; control++) {
                    if (player != g_bindingPlayer || control != m_control) {
                        char other[0x100];
                        g_controls[player].GetBindingText(control, g_bindingDevice, other);

                        if (!_stricmp(text, other)) {
                            g_controls[player].RemoveBindings(control, g_bindingDevice);
                        }
                    }
                }
            }
        }

        Unk0x00429e30();
    }

    m_button->m_redraw = 1;
    m_button = 0;
    m_control = 0;
    SetCursorPos(g_savedCursor.x, g_savedCursor.y);
    ShowCursor(1);
}

// FUNCTION: RCRACERS 0x0042a150
bool BindingCapture::OnInput(const InputEvent* p_event)
{
    if (m_control) {
        int now = GetTickCount();

        if (now >= m_timeout) {
            g_controls[g_bindingPlayer].RemoveBindings(m_control, g_bindingDevice);
            Finish();
            return 1;
        }

        if (now >= m_blinkTime) {
            m_button->m_redraw = 1;
            m_blink = m_blink == 0;
            m_blinkTime = now + 333;
        }
    }

    if (!m_control) {
        return 0;
    }

    if (p_event->m_device != g_bindingDevice) {
        return 0;
    }

    if (m_hasFirst) {
        if (p_event->Equals(m_first)) {
            return 1;
        }

        // released again: it is the binding
        m_first.m_subType = 1;
        m_first.m_scale = 0.0f;
        int released = p_event->Equals(m_first);
        m_first.m_subType = 0;
        m_first.m_scale = 1.0f;

        if (released) {
            Finish();
            return 1;
        }
    }

    if (!p_event->m_type && memchr(g_reservedKeys, p_event->m_code, sizeof(g_reservedKeys))) {
        return 1;
    }

    if (g_input.IsAxisInMask(p_event, m_activeAxes)) {
        return 1;
    }

    if (!g_controls[g_bindingPlayer].AddBinding(p_event, m_control)) {
        return 1;
    }

    if (!m_hasFirst && NeedsRelease(p_event)) {
        m_first = *(const Binding*) p_event;
        m_hasFirst = 1;
        return 1;
    }

    Finish();
    return 1;
}

// keys and buttons that may be held down for a combination
// FUNCTION: RCRACERS 0x0042a2d0
bool __fastcall NeedsRelease(const Binding* p_binding)
{
    if (!p_binding->m_subType) {
        if (p_binding->m_type == 1) {
            return 1;
        }

        if (p_binding->m_type == 0) {
            for (unsigned int i = 0; i < sizeof(g_modifierKeys); i++) {
                if (p_binding->m_code == g_modifierKeys[i]) {
                    return 1;
                }
            }
        }
    }

    return 0;
}

// FUNCTION: RCRACERS 0x0042a300
bool BindingCapture::OnMessage(const Message& p_message)
{
    if (p_message.m_id != 0xc9) {
        return 0;
    }

    return OnInput((const InputEvent*) &p_message);
}

// a bar that shows how far a control is pressed
// FUNCTION: RCRACERS 0x0042a320
void __fastcall DrawControlBar(TBIButton* p_button, int p_control)
{
    float value = g_controls[g_bindingPlayer].GetValue(p_control);

    if (g_digitalInput) {
        value = value > 0.1f;
    }

    int height = p_button->m_height;
    int level = Limit((int) (height * value), 0, height - 1);
    int rest = height - level - 1;

    p_button->m_surface->SetMode(8);
    int color = p_button->m_surface->SetColor(0x1d);
    p_button->m_surface->DrawRect(&TBRect(p_button->m_x, p_button->m_y, p_button->m_width, p_button->m_height));
    p_button->m_surface->SetColor(0xa9);
    p_button->m_surface->DrawRect(
        &TBRect(p_button->m_x, p_button->m_y + rest, p_button->m_width, p_button->m_height - rest));
    p_button->m_surface->ClearMode(8);
    p_button->m_surface->SetColor(0xb9);
    p_button->m_surface->DrawRect(&TBRect(p_button->m_x, p_button->m_y, p_button->m_width, p_button->m_height));
    p_button->m_surface->SetColor(color);
}

// the field with the name of what is assigned to a control
// FUNCTION: RCRACERS 0x0042a4b0
void __fastcall DrawBindingField(TBIButton* p_button, int p_control)
{
    TBFontTextControl text(g_bindingFont);

    int color = p_button->m_surface->SetColor(0x1d);
    p_button->m_surface->SetMode(8);
    p_button->m_surface->DrawRect(&TBRect(p_button->m_x, p_button->m_y, p_button->m_width, p_button->m_height));
    p_button->m_surface->ClearMode(8);
    p_button->m_surface->SetColor(0xb9);
    p_button->m_surface->DrawRect(&TBRect(p_button->m_x, p_button->m_y, p_button->m_width, p_button->m_height));

    text.m_x = p_button->m_x;
    text.m_y = p_button->m_y;
    text.m_width = p_button->m_width;
    text.m_height = p_button->m_height;
    text.m_flags = 0x20;

    char binding[0x100];

    if (g_capture->m_button == p_button) {
        if (g_capture->m_blink) {
            strcpy(binding, "???");
            text.m_text = binding;
        } else {
            text.m_text = 0;
        }
    } else {
        g_controls[g_bindingPlayer].GetBindingText(p_control, g_bindingDevice, binding);
        TranslateText(binding);
        text.m_text = binding;
    }

    p_button->m_surface->SetColor(0xf4);
    p_button->m_surface->DrawControl(&text);
    p_button->m_surface->SetColor(color);
}

// FUNCTION: RCRACERS 0x0042a690
void __fastcall DrawAccelerateField(TBIButton* p_button)
{
    DrawBindingField(p_button, 1);
}

// FUNCTION: RCRACERS 0x0042a6a0
void __fastcall DrawBrakeField(TBIButton* p_button)
{
    DrawBindingField(p_button, 2);
}

// FUNCTION: RCRACERS 0x0042a6b0
void __fastcall DrawLeftField(TBIButton* p_button)
{
    DrawBindingField(p_button, 3);
}

// FUNCTION: RCRACERS 0x0042a6c0
void __fastcall DrawRightField(TBIButton* p_button)
{
    DrawBindingField(p_button, 4);
}

// FUNCTION: RCRACERS 0x0042a6d0
void __fastcall DrawActionField(TBIButton* p_button)
{
    DrawBindingField(p_button, 9);
}

// FUNCTION: RCRACERS 0x0042a6e0
void __fastcall DrawAccelerateBar(TBIButton* p_button)
{
    DrawControlBar(p_button, 1);
    p_button->m_redraw = 1;
}

// FUNCTION: RCRACERS 0x0042a700
void __fastcall DrawBrakeBar(TBIButton* p_button)
{
    DrawControlBar(p_button, 2);
    p_button->m_redraw = 1;
}

// FUNCTION: RCRACERS 0x0042a720
void __fastcall DrawSteering(TBIButton* p_button)
{
    float left = g_controls[g_bindingPlayer].GetValue(4);

    if (g_digitalInput) {
        left = left > 0.1f;
    }

    float right = g_controls[g_bindingPlayer].GetValue(3);

    if (g_digitalInput) {
        right = right > 0.1f;
    }

    if (right > left) {
        left = -right;
    }

    int count = p_button->m_frameCount;
    int half = p_button->m_frameCount >> 1;
    int frame = Limit((int) (half * left) + half, 0, count - 1);

    p_button->m_frame = p_button->m_firstFrame + frame;
    p_button->Draw();
    p_button->m_redraw = 1;
}

// FUNCTION: RCRACERS 0x0042a820
void __fastcall DrawActionLamp(TBIButton* p_button)
{
    int pressed = g_controls[g_bindingPlayer].GetValue(9) != 0.0f ? 1 : 0;

    p_button->m_frame = p_button->m_firstFrame + pressed;
    p_button->Draw();
    p_button->m_redraw = 1;
}

int __fastcall OnBindingField(TBIButton* p_button, int p_event);
int __fastcall OnDeviceButton(TBIButton* p_button, int p_event);
int __fastcall OnPlayerButton(TBIButton* p_button, int p_event);
int __fastcall OnSettingSwitch(TBIButton* p_button, int p_event);

// FUNCTION: RCRACERS 0x0042a870
void __fastcall SetupControlPrefs(TBInterface* p_page)
{
    g_controlPrefsPage = p_page->m_unk0x04;
    g_bindingFont = LoadFont("calculator.tbf");

    SetHandlers(0x4c1, DrawAccelerateField, OnBindingField, OnControlPrefs);
    SetHandlers(0x4c4, DrawBrakeField, OnBindingField, OnControlPrefs);
    SetHandlers(0x4c2, DrawLeftField, OnBindingField, OnControlPrefs);
    SetHandlers(0x4c3, DrawRightField, OnBindingField, OnControlPrefs);
    SetHandlers(0x4c5, DrawActionField, OnBindingField, OnControlPrefs);
    SetHandlers(0x4c0, DrawSteering, OnBindingField, OnControlPrefs);
    SetHandlers(0x4c6, DrawBrakeBar, OnBindingField, OnControlPrefs);
    SetHandlers(0x4c7, DrawAccelerateBar, OnBindingField, OnControlPrefs);
    SetHandlers(0x4c8, DrawActionLamp, OnBindingField, OnControlPrefs);
    SetHandlers(0x4b7, 0, OnDeviceButton, OnControlPrefs);
    SetHandlers(0x4b8, 0, OnDeviceButton, OnControlPrefs);
    SetHandlers(0x4b9, 0, OnDeviceButton, OnControlPrefs);
    SetHandlers(0x4b5, 0, OnPlayerButton, OnControlPrefs);
    SetHandlers(0x4b6, 0, OnPlayerButton, OnControlPrefs);
    SetHandlers(0x4bb, 0, OnSettingSwitch, OnControlPrefs);
    SetHandlers(0x4bc, 0, OnSettingSwitch, OnControlPrefs);
    SetButtonFrame(0x4b3, 3);
    SetControlFlags(0x400, 0x4b3, 0);

    g_deviceCount = g_input.GetDeviceCount();
    SelectBindingPlayer(0);
    SelectDevice(g_bindingDevice);
    g_capture = new BindingCapture;
}

// a click with a joystick or the keyboard does not count as one with the mouse
// FUNCTION: RCRACERS 0x0042aab0
int __fastcall OnBindingField(TBIButton* p_button, int p_event)
{
    if (g_bindingDevice != 1 && (p_event & 1) && (g_unk0x010dbf50 & 6)) {
        p_event |= 0x300;
    }

    return p_event;
}

// FUNCTION: RCRACERS 0x0042aad0
void __fastcall SelectDevice(int p_device)
{
    g_bindingDevice = p_device;
    ControlMap& map = g_controls[g_bindingPlayer];
    map.m_device = g_bindingDevice;

    if (g_bindingDevice == 2) {
        ClearControlFlags(0xc, 0x4bb, 0);
        ClearControlFlags(0xc, 0x4bc, 0);
        ClearControlFlags(0xc, 0x4ba, 0);
    } else {
        SetControlFlags(0xc, 0x4bb, 0);
        SetControlFlags(0xc, 0x4bc, 0);
        SetControlFlags(0xc, 0x4ba, 0);
    }

    SetButtonFrame(0x4c9, g_bindingDevice == 1);
    UpdateMenu((void*) g_controlPrefsPage);
}

// FUNCTION: RCRACERS 0x0042ab70
int __fastcall OnDeviceButton(TBIButton* p_button, int p_event)
{
    int previous = g_bindingDevice;
    int result = OnChoice(p_button, p_event, g_deviceChoices, &g_bindingDevice);

    if (previous != g_bindingDevice) {
        SelectDevice(g_bindingDevice);
    }

    Unk0x00429e30();
    return result;
}

// stores the device as current one and in the control map of the player
static inline void SetDevice(ControlMap& p_map, int p_device)
{
    g_bindingDevice = p_device;
    p_map.m_device = p_device;
}

// FUNCTION: RCRACERS 0x0042abb0
void __fastcall SelectBindingPlayer(int p_player)
{
    int previous = g_bindingDevice;
    g_bindingPlayer = p_player;
    g_bindingDevice = g_controls[p_player].m_device;

    if (g_bindingDevice < 0 || g_bindingDevice >= g_deviceCount) {
        SetDevice(g_controls[g_bindingPlayer], 0);
    }

    if (previous != g_bindingDevice) {
        SelectDevice(g_bindingDevice);
    }

    Unk0x00429e30();
}

// FUNCTION: RCRACERS 0x0042ac10
int __fastcall OnPlayerButton(TBIButton* p_button, int p_event)
{
    int result = OnChoice(p_button, p_event, g_playerChoices, &g_bindingPlayer);
    SelectBindingPlayer(g_bindingPlayer);
    return result;
}

// the switches for digital input and force feedback
// FUNCTION: RCRACERS 0x0042ac40
int __fastcall OnSettingSwitch(TBIButton* p_button, int p_event)
{
    unsigned int previous = p_button->m_frame;
    int* setting = p_button->m_id == 0x4bb ? &g_digitalInput : &g_forceFeedback;

    if ((p_event & 1) && (g_unk0x010dbf50 & 6)) {
        p_event |= 0x300;
        *setting = *setting == 0;

        if (p_button->m_id == 0x4bb) {
            g_vehicles.SetDefaultControls(g_bindingPlayer);
            g_controls[g_bindingPlayer].m_device = 2;
            Unk0x00429e30();
        }
    }

    if (*setting) {
        p_button->m_frame = p_button->m_frameCount - 1 + p_button->m_firstFrame;
    } else {
        p_button->m_frame = p_button->m_firstFrame;
    }

    if (previous != p_button->m_frame) {
        p_button->m_redraw = 1;
    }

    return p_event;
}

// FUNCTION: RCRACERS 0x0042ace0
void __fastcall CloseControlPrefs()
{
    if (g_capture) {
        // the original keeps the address for the second step
        void* memory = g_capture;
        g_capture->~BindingCapture();
        operator delete(memory);
        g_capture = 0;
    }

    if (g_bindingFont) {
        g_bindingFont->Release();
        g_bindingFont = 0;
    }
}

// FUNCTION: RCRACERS 0x0042ad20
void __fastcall CaptureBinding(int p_id, int p_control)
{
    if (!g_capture->m_control) {
        TBIButton* button = FindButton(p_id, 0);

        if (button && p_control) {
            g_capture->Start(button, p_control);
        }
    }
}

// FUNCTION: RCRACERS 0x0042ad50
int __fastcall OnControlPrefs(int p_id, int p_value)
{
    switch (p_id) {
    case 0x4b2:
        CloseControlPrefs();
        OpenSoundPrefs();
        break;
    case 0x4b1:
        CloseControlPrefs();
        OpenGraphicsPrefs();
        break;
    case 0x4b4:
        CloseControlPrefs();
        OpenRacePrefs();
        break;
    case 0x4bd:
        ResetCurrentSettings();
        SelectBindingPlayer(g_bindingPlayer);
        Unk0x00429e30();
        break;
    case 0x4ba:
        CloseControlPrefs();
        OpenTuningPrefs();
        break;
    case -1:
    case 0x4be:
        LoadCurrentSettings();
        CloseControlPrefs();
        OpenMenu("MainMenu.tbi", OnMainMenu, (MenuSetup) SetupMainMenu, &g_unk0x0046ff80);
        break;
    case 0x4bf:
        SaveCurrentSettings();
        CloseControlPrefs();
        OpenMenu("MainMenu.tbi", OnMainMenu, (MenuSetup) SetupMainMenu, &g_unk0x0046ff80);
        break;
    case 0x4c1:
        CaptureBinding(p_id, 1);
        break;
    case 0x4c4:
        CaptureBinding(p_id, 2);
        break;
    case 0x4c2:
        CaptureBinding(p_id, 3);
        break;
    case 0x4c3:
        CaptureBinding(p_id, 4);
        break;
    case 0x4c5:
        CaptureBinding(p_id, 9);
        break;
    }

    return p_value;
}

// FUNCTION: RCRACERS 0x0042aeb0
void __fastcall OpenControlPrefs()
{
    OpenMenu("prefs_controls.tbi", OnControlPrefs, (MenuSetup) SetupControlPrefs, &g_unk0x0046ff80);
}

int __fastcall OnAccelerateDeadZone(TBIButton* p_button, int p_event);
int __fastcall OnSteeringDeadZone(TBIButton* p_button, int p_event);
int __fastcall OnBrakeDeadZone(TBIButton* p_button, int p_event);
int __fastcall OnAccelerateSaturation(TBIButton* p_button, int p_event);
int __fastcall OnSteeringSaturation(TBIButton* p_button, int p_event);
int __fastcall OnBrakeSaturation(TBIButton* p_button, int p_event);

// FUNCTION: RCRACERS 0x0042aed0
void __fastcall SetupTuningPrefs(TBInterface* p_page)
{
    g_tuningPrefsPage = p_page->m_unk0x04;

    SetHandlers(0x642, DrawSteering, OnBindingField, OnTuningPrefs);
    SetHandlers(0x649, DrawBrakeBar, OnBindingField, OnTuningPrefs);
    SetHandlers(0x64a, DrawAccelerateBar, OnBindingField, OnTuningPrefs);
    SetHandlers(0x64b, DrawActionLamp, OnBindingField, OnTuningPrefs);
    SetHandlers(0x643, 0, OnAccelerateDeadZone, OnTuningPrefs);
    SetHandlers(0x644, 0, OnSteeringDeadZone, OnTuningPrefs);
    SetHandlers(0x647, 0, OnBrakeDeadZone, OnTuningPrefs);
    SetHandlers(0x645, 0, OnAccelerateSaturation, OnTuningPrefs);
    SetHandlers(0x646, 0, OnSteeringSaturation, OnTuningPrefs);
    SetHandlers(0x648, 0, OnBrakeSaturation, OnTuningPrefs);
    SetControlFlags(0x201, 0x643, 0);
    SetControlFlags(0x201, 0x644, 0);
    SetControlFlags(0x201, 0x647, 0);
    SetControlFlags(0x201, 0x645, 0);
    SetControlFlags(0x201, 0x646, 0);
    SetControlFlags(0x201, 0x648, 0);
}

// FUNCTION: RCRACERS 0x0042b030
int __fastcall OnAccelerateDeadZone(TBIButton* p_button, int p_event)
{
    ControlInfo* info = (ControlInfo*) GetControlInfo(1);

    if (info) {
        return OnSlider(p_button, p_event, &info->m_deadZone, 100);
    }

    return p_event;
}

// FUNCTION: RCRACERS 0x0042b060
int __fastcall OnBrakeDeadZone(TBIButton* p_button, int p_event)
{
    ControlInfo* info = (ControlInfo*) GetControlInfo(2);

    if (info) {
        return OnSlider(p_button, p_event, &info->m_deadZone, 100);
    }

    return p_event;
}

// left and right share one slider
// FUNCTION: RCRACERS 0x0042b090
int __fastcall OnSteeringDeadZone(TBIButton* p_button, int p_event)
{
    ControlInfo* left = (ControlInfo*) GetControlInfo(3);

    if (left) {
        p_event = OnSlider(p_button, p_event, &left->m_deadZone, 100);
        ControlInfo* right = (ControlInfo*) GetControlInfo(4);

        if (right) {
            right->m_deadZone = left->m_deadZone;
        }
    }

    return p_event;
}

// FUNCTION: RCRACERS 0x0042b0d0
int __fastcall OnAccelerateSaturation(TBIButton* p_button, int p_event)
{
    ControlInfo* info = (ControlInfo*) GetControlInfo(1);

    if (info) {
        return OnSlider(p_button, p_event, &info->m_saturation, 100);
    }

    return p_event;
}

// FUNCTION: RCRACERS 0x0042b100
int __fastcall OnBrakeSaturation(TBIButton* p_button, int p_event)
{
    ControlInfo* info = (ControlInfo*) GetControlInfo(2);

    if (info) {
        return OnSlider(p_button, p_event, &info->m_saturation, 100);
    }

    return p_event;
}

// FUNCTION: RCRACERS 0x0042b130
int __fastcall OnSteeringSaturation(TBIButton* p_button, int p_event)
{
    ControlInfo* left = (ControlInfo*) GetControlInfo(3);

    if (left) {
        p_event = OnSlider(p_button, p_event, &left->m_saturation, 100);
        ControlInfo* right = (ControlInfo*) GetControlInfo(4);

        if (right) {
            right->m_saturation = left->m_saturation;
        }
    }

    return p_event;
}

// FUNCTION: RCRACERS 0x0042b170
int __fastcall OnTuningPrefs(int p_id, int p_value)
{
    if (p_id == -1 || p_id == 0x641) {
        g_tuningPrefsPage = 0;
        OpenControlPrefs();
    }

    return p_value;
}

// FUNCTION: RCRACERS 0x0042b1a0
void __fastcall OpenTuningPrefs()
{
    OpenMenu("prefs_tuning.tbi", OnTuningPrefs, (MenuSetup) SetupTuningPrefs, &g_unk0x0046ff80);
}
