// the dialog that changes the settings of the four car types while the game runs
#include "sim/dirty.h"
#include "shell/app.h"
#include "sim/cartype.h"

#include <commctrl.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>

#define CAR_COUNT     4
#define SETTING_COUNT 16
#define SLOT_COUNT    4

// the sixteen settings from m_speed to m_straightWheelForce
#define SETTINGS_OF(car)                                                                                  \
    {                                                                                                     \
        &g_carTypes[car].m_speed, &g_carTypes[car].m_accel, &g_carTypes[car].m_turning,                   \
        &g_carTypes[car].m_shocks, &g_carTypes[car].m_weight, &g_carTypes[car].m_traction,                \
        &g_carTypes[car].m_frontWheelTraction, &g_carTypes[car].m_rearWheelTraction,                      \
        &g_carTypes[car].m_momentOfInertia, &g_carTypes[car].m_maxWeightShift,                            \
        &g_carTypes[car].m_kineticFrictionAdjust, &g_carTypes[car].m_rotationalInertiaMultiplier,         \
        &g_carTypes[car].m_rotationalInertiaDecay, &g_carTypes[car].m_coastingDuration,                   \
        &g_carTypes[car].m_straightWheelThresh, &g_carTypes[car].m_straightWheelForce                     \
    }

// a car type as far as its constructor goes: the vectors and matrices construct themselves
struct SavedCarType {
    struct Corner : public Vector3 {
        Corner() {}
    };

    struct Turn : public Matrix3 {
        Turn() {}
    };

    char m_unk0x00[0x24];
    Corner m_corners[4];  // 0x024
    Corner m_wheels[4];   // 0x054
    Turn m_rotations[4];  // 0x084
    Turn m_inverses[4];   // 0x114
    char m_unk0x1a4[0x474 - 0x1a4];
};

// GLOBAL: RCRACERS 0x00474170
char g_settingText[32];

// GLOBAL: RCRACERS 0x00474190
SavedCarType g_savedCarTypes[CAR_COUNT];

// SYNTHETIC: RCRACERS 0x004123e0
// $E2

// SYNTHETIC: RCRACERS 0x004123f0
// $E1

// GLOBAL: RCRACERS 0x00469444
const char* g_tunedCarNames[CAR_COUNT] = {"Buggy", "Stadium", "Monster", "Baja"};

// GLOBAL: RCRACERS 0x00469454
const char* g_settingNames[SETTING_COUNT] = {"Top Speed",
                                             "Accel",
                                             "Turn Rate",
                                             "Shocks",
                                             "Mass",
                                             "Traction (Arcade)",
                                             "Front Friction",
                                             "Rear Friction",
                                             "Inertia",
                                             "Max Weight Shift",
                                             "Kinetic Friction",
                                             "Inertia Multiplier",
                                             "Inertia Decay",
                                             "Coasting Duration",
                                             "Straight Thresh",
                                             "Straight Force"};

// GLOBAL: RCRACERS 0x00469514
float* g_settings[CAR_COUNT][SETTING_COUNT] = {SETTINGS_OF(0), SETTINGS_OF(1), SETTINGS_OF(2), SETTINGS_OF(3)};

// GLOBAL: RCRACERS 0x00469614
int g_shownSettings[SLOT_COUNT] = {6, 7, 10, 8};

// GLOBAL: RCRACERS 0x00469494
float g_settingMaxima[SETTING_COUNT] = {100.0f, 100.0f, 100.0f, 100.0f, 100.0f, 100.0f, 100.0f, 100.0f,
                                        100.0f, 100.0f, 100.0f, 100.0f, 100.0f, 100.0f, 100.0f, 100.0f};

// GLOBAL: RCRACERS 0x004694d4
float g_settingSteps[SETTING_COUNT] = {0.01f, 0.01f, 0.01f, 0.01f, 0.01f, 0.01f, 0.01f, 0.01f,
                                       0.01f, 0.01f, 0.01f, 0.01f, 0.01f, 0.01f, 0.01f, 0.01f};

// GLOBAL: RCRACERS 0x00475360
float g_settingMinima[SETTING_COUNT];

// GLOBAL: RCRACERS 0x004753a0
bool g_tuningOpen;

// GLOBAL: RCRACERS 0x004753a4
int g_tunedCar;

// FUNCTION: RCRACERS 0x00412450
void FillTuningDialog(HWND p_dialog)
{
    SendDlgItemMessageA(p_dialog, 0x482, CB_RESETCONTENT, 0, 0);
    for (int car = 0; car < CAR_COUNT; car++) {
        SendDlgItemMessageA(p_dialog, 0x482, CB_ADDSTRING, 0, (LPARAM) g_tunedCarNames[car]);
    }
    SendDlgItemMessageA(p_dialog, 0x482, CB_SETCURSEL, g_tunedCar, 0);

    SendDlgItemMessageA(p_dialog, 0x487, CB_RESETCONTENT, 0, 0);
    SendDlgItemMessageA(p_dialog, 0x4a2, CB_RESETCONTENT, 0, 0);
    SendDlgItemMessageA(p_dialog, 0x4a6, CB_RESETCONTENT, 0, 0);
    SendDlgItemMessageA(p_dialog, 0x4aa, CB_RESETCONTENT, 0, 0);
    for (int i = 0; i < SETTING_COUNT; i++) {
        SendDlgItemMessageA(p_dialog, 0x487, CB_ADDSTRING, 0, (LPARAM) g_settingNames[i]);
        SendDlgItemMessageA(p_dialog, 0x4a2, CB_ADDSTRING, 0, (LPARAM) g_settingNames[i]);
        SendDlgItemMessageA(p_dialog, 0x4a6, CB_ADDSTRING, 0, (LPARAM) g_settingNames[i]);
        SendDlgItemMessageA(p_dialog, 0x4aa, CB_ADDSTRING, 0, (LPARAM) g_settingNames[i]);
    }
    SendDlgItemMessageA(p_dialog, 0x487, CB_SETCURSEL, g_shownSettings[0], 0);
    SendDlgItemMessageA(p_dialog, 0x4a2, CB_SETCURSEL, g_shownSettings[1], 0);
    SendDlgItemMessageA(p_dialog, 0x4a6, CB_SETCURSEL, g_shownSettings[2], 0);
    SendDlgItemMessageA(p_dialog, 0x4aa, CB_SETCURSEL, g_shownSettings[3], 0);

    sprintf(g_settingText, "%f", *g_settings[g_tunedCar][g_shownSettings[0]]);
    SetDlgItemTextA(p_dialog, 0x486, g_settingText);
    sprintf(g_settingText, "%f", *g_settings[g_tunedCar][g_shownSettings[1]]);
    SetDlgItemTextA(p_dialog, 0x4a3, g_settingText);
    sprintf(g_settingText, "%f", *g_settings[g_tunedCar][g_shownSettings[2]]);
    SetDlgItemTextA(p_dialog, 0x4a7, g_settingText);
    sprintf(g_settingText, "%f", *g_settings[g_tunedCar][g_shownSettings[3]]);
    SetDlgItemTextA(p_dialog, 0x4ab, g_settingText);
}

// FUNCTION: RCRACERS 0x004126a0
void RestoreCarTypes(HWND p_dialog)
{
    memcpy(g_carTypes, g_savedCarTypes, sizeof(g_carTypes));
    FillTuningDialog(p_dialog);
}

// FUNCTION: RCRACERS 0x004126c0
void SaveCarTypes(HWND p_dialog)
{
    memcpy(g_savedCarTypes, g_carTypes, sizeof(g_carTypes));
    FillTuningDialog(p_dialog);
}

// FUNCTION: RCRACERS 0x004126e0
int OnTuningInit(HWND p_dialog, HWND p_focus, LPARAM p_param)
{
    SaveCarTypes(p_dialog);
    g_tuningOpen = true;
    return 1;
}

// FUNCTION: RCRACERS 0x00412700
int OnTuningCommand(HWND p_dialog, int p_id, HWND p_control, UINT p_code)
{
    switch (p_id) {
    case 3:
        if (p_code == 0) {
            RestoreCarTypes(p_dialog);
        }
        break;
    case 0x482:
        if (p_code == CBN_SELCHANGE) {
            int selection = SendMessageA(p_control, CB_GETCURSEL, 0, 0);

            if (selection != g_tunedCar) {
                g_tunedCar = selection;
                FillTuningDialog(p_dialog);
            }
        }
        break;
    case 0x487:
        if (p_code == CBN_SELCHANGE) {
            int selection = SendMessageA(p_control, CB_GETCURSEL, 0, 0);

            if (selection != g_shownSettings[0]) {
                g_shownSettings[0] = selection;
                FillTuningDialog(p_dialog);
            }
        }
        break;
    case 0x4a2:
        if (p_code == CBN_SELCHANGE) {
            int selection = SendMessageA(p_control, CB_GETCURSEL, 0, 0);

            if (selection != g_shownSettings[1]) {
                g_shownSettings[1] = selection;
                FillTuningDialog(p_dialog);
            }
        }
        break;
    case 0x488:
        if (p_code == 0) {
            SaveCarTypes(p_dialog);
        }
        break;
    case 2:
    case 0x489:
        if (p_code == 0) {
            DestroyWindow(p_dialog);
        }
        break;
    case 0x484:
        break;
    case 0x485:
        break;
    case 0x486:
        break;
    case 0x4a3:
        break;
    case 0x4a4:
        break;
    case 0x4a5:
        break;
    case 0x4a7:
        break;
    case 0x4a8:
        break;
    case 0x4a9:
        break;
    case 0x4ab:
        break;
    case 0x4ac:
        break;
    case 0x4ad:
        break;
    case 0x4a6:
        if (p_code == CBN_SELCHANGE) {
            int selection = SendMessageA(p_control, CB_GETCURSEL, 0, 0);

            if (selection != g_shownSettings[2]) {
                g_shownSettings[2] = selection;
                FillTuningDialog(p_dialog);
            }
        }
        break;
    case 0x4aa:
        if (p_code == CBN_SELCHANGE) {
            int selection = SendMessageA(p_control, CB_GETCURSEL, 0, 0);

            if (selection != g_shownSettings[3]) {
                g_shownSettings[3] = selection;
                FillTuningDialog(p_dialog);
            }
        }
        break;
    default:
        return 1;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x00412950
int OnTuningClose(HWND p_dialog)
{
    g_tuningOpen = false;
    return 1;
}

static inline float ClampSetting(float p_value, float p_low, float p_high)
{
    return p_value >= p_high ? p_high : p_value <= p_low ? p_low : p_value;
}

// one of the four spin buttons was pressed, up lowers the value
// FUNCTION: RCRACERS 0x00412960
int OnTuningSpin(int p_id, int p_delta)
{
    int setting = g_shownSettings[0];

    switch (p_id) {
    case 0x485:
        setting = g_shownSettings[0];
        break;
    case 0x4a4:
        setting = g_shownSettings[1];
        break;
    case 0x4a8:
        setting = g_shownSettings[2];
        break;
    case 0x4ac:
        setting = g_shownSettings[3];
        break;
    }

    float* value = g_settings[g_tunedCar][setting];
    float low = g_settingMinima[setting];
    float high = g_settingMaxima[setting];
    float step = g_settingSteps[setting];

    if (p_delta > 0) {
        *value -= step;
    }
    if (p_delta < 0) {
        *value += step;
    }
    *value = ClampSetting(*value, low, high);
    return 0;
}

// FUNCTION: RCRACERS 0x00412a60
BOOL CALLBACK TuningDialogProc(HWND p_dialog, UINT p_message, WPARAM p_wParam, LPARAM p_lParam)
{
    switch (p_message) {
    case WM_INITDIALOG:
        return OnTuningInit(p_dialog, (HWND) p_wParam, p_lParam);
    case WM_COMMAND:
        OnTuningCommand(p_dialog, LOWORD(p_wParam), (HWND) p_lParam, HIWORD(p_wParam));
        break;
    case WM_DESTROY:
        OnTuningClose(p_dialog);
        break;
    case WM_NOTIFY: {
        const NM_UPDOWN* notification = (const NM_UPDOWN*) p_lParam;

        if (notification->hdr.code == UDN_DELTAPOS) {
            OnTuningSpin(notification->hdr.idFrom, notification->iDelta);
            FillTuningDialog(p_dialog);
        }
        break;
    }
    }
    return 0;
}

// FUNCTION: RCRACERS 0x00412af0
void OpenTuningDialog()
{
    if (!g_tuningOpen) {
        CreateDialogParamA(g_app.m_instance, MAKEINTRESOURCE(0x181), g_app.m_window, TuningDialogProc, 0);
    }
}

// FUNCTION: RCRACERS 0x00412b80
void InitNetwork()
{
    ResetDirtyRects();
}
