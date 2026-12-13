// the settings as a whole, the buttons of the option screens and the screen for the race
#include "menus/screens.h"
#include "menus/settings.h"

extern int g_engineVolume;       // 0x10da938, the start of the settings
extern int g_unk0x010d91a8;      // the page of the graphics options
extern int g_unk0x010d91ac;      // the page of the sound options
extern int g_powerUps;           // 0x10da968
extern int g_computerVehicle;    // 0x10da978
extern int g_computerOpponents;  // 0x10da97c
extern int g_computerOpponentsM; // 0x10da980
extern int g_unk0x010dbf50;      // buttons held down
extern int g_mouseX;             // 0x10dbf20

// GLOBAL: RCRACERS 0x004634bc
extern const int g_powerUpChoices[3] = {0x57e, 0x57f, 0};

// GLOBAL: RCRACERS 0x004634c8
extern const int g_opponentKindChoices[3] = {0x59f, 0x59e, 0};

// GLOBAL: RCRACERS 0x004634d4
extern const int g_computerVehicleChoices[6] = {0x5a3, 0x5a1, 0x5a0, 0x5a2, 0x5a4, 0};

// GLOBAL: RCRACERS 0x004634ec
extern const int g_opponentCountChoices[5] = {0x580, 0x581, 0x582, 0x583, 0};

// the page of the race options
// GLOBAL: RCRACERS 0x010d91a4
int g_unk0x010d91a4;

void __fastcall RedrawRacePrefs();
void __fastcall RedrawSoundPrefs();
void __fastcall RedrawGraphicsPrefs();
int __fastcall OnPowerUps(TBIButton* p_button, int p_event);
int __fastcall OnOpponentKind(TBIButton* p_button, int p_event);
int __fastcall OnComputerVehicle(TBIButton* p_button, int p_event);
int __fastcall OnOpponentCount(TBIButton* p_button, int p_event);
int __fastcall Unk0x0042dbb0(TBIButton* p_button, int p_event);
int __fastcall Unk0x0042dbc0(TBIButton* p_button, int p_event);
int __fastcall OnRacePrefs(int p_id, int p_value);

// FUNCTION: RCRACERS 0x0042d740
void __fastcall LoadCurrentSettings()
{
    LoadSettings((Settings*) &g_engineVolume);
}

// FUNCTION: RCRACERS 0x0042d750
void __fastcall SaveCurrentSettings()
{
    SaveSettings((Settings*) &g_engineVolume);
}

// FUNCTION: RCRACERS 0x0042d760
void __fastcall ResetCurrentSettings()
{
    SetDefaultSettings((Settings*) &g_engineVolume);
}

// FUNCTION: RCRACERS 0x0042d770
void __fastcall ApplyCurrentSettings()
{
    ApplySoundSettings((Settings*) &g_engineVolume);
    RedrawSoundPrefs();
    RedrawGraphicsPrefs();
    RedrawRacePrefs();
}

// FUNCTION: RCRACERS 0x0042d790
void __fastcall RedrawRacePrefs()
{
    if (g_unk0x010d91a4) {
        UpdateMenu((void*) g_unk0x010d91a4);
    }
}

// FUNCTION: RCRACERS 0x0042d7a0
void __fastcall RedrawSoundPrefs()
{
    if (g_unk0x010d91ac) {
        UpdateMenu((void*) g_unk0x010d91ac);
    }
}

// FUNCTION: RCRACERS 0x0042d7b0
void __fastcall RedrawGraphicsPrefs()
{
    if (g_unk0x010d91a8) {
        UpdateMenu((void*) g_unk0x010d91a8);
    }
}

// FUNCTION: RCRACERS 0x0042d7d0
int __fastcall OnChoice(TBIButton* p_button, int p_event, const int* p_choices, int* p_value)
{
    bool clicked = false;
    int down = p_event & 1;

    if (down && (g_unk0x010dbf50 & 6)) {
        for (int i = 0; p_choices[i]; i++) {
            if (p_button->m_id == p_choices[i]) {
                clicked = true;
                *p_value = i;
                break;
            }
        }
    }

    unsigned int frame = p_button->m_frame;

    if (p_button->m_id == p_choices[*p_value]) {
        if (!clicked) {
            p_button->m_frame = p_button->m_firstFrame + 3;
        } else if (frame < p_button->m_firstFrame + 3) {
            p_button->m_frame = frame + 1;
        }
    } else if (down) {
        p_button->m_frame = p_button->m_firstFrame + 1;
    } else {
        p_button->m_frame = p_button->m_firstFrame;
    }

    if (p_button->m_frame != frame) {
        p_button->m_redraw = 1;
    }

    return p_event;
}

inline int ClampSlider(int p_value, int p_max)
{
    if (p_value >= p_max) {
        return p_max;
    }

    return p_value > 0 ? p_value : 0;
}

// FUNCTION: RCRACERS 0x0042d890
int __fastcall OnSlider(TBIButton* p_button, int p_event, int* p_value, int p_max)
{
    if ((p_event & 1) && (g_unk0x010dbf50 & 1)) {
        *p_value = (g_mouseX - p_button->m_x) * (p_max + 1) / p_button->m_width;
        *p_value = ClampSlider(*p_value, p_max);
    }

    int frame = *p_value * p_button->m_frameCount / p_max;

    if (frame <= 0) {
        *p_value = 0;
        frame = 0;
    } else if (frame >= p_button->m_frameCount - 1) {
        *p_value = p_max;
        frame = p_button->m_frameCount - 1;
    }

    p_button->m_frame = p_button->m_firstFrame + frame;
    p_button->m_redraw = 1;
    return p_event;
}

// FUNCTION: RCRACERS 0x0042d920
void __fastcall SetupRacePrefs(TBInterface* p_page)
{
    g_unk0x010d91a4 = p_page->m_unk0x04;
    SetHandlers(0x57e, 0, OnPowerUps, OnRacePrefs);
    SetHandlers(0x57f, 0, OnPowerUps, OnRacePrefs);
    SetHandlers(0x59f, 0, OnOpponentKind, OnRacePrefs);
    SetHandlers(0x59e, 0, OnOpponentKind, OnRacePrefs);
    SetHandlers(0x5a0, 0, OnComputerVehicle, OnRacePrefs);
    SetHandlers(0x5a1, 0, OnComputerVehicle, OnRacePrefs);
    SetHandlers(0x5a2, 0, OnComputerVehicle, OnRacePrefs);
    SetHandlers(0x5a3, 0, OnComputerVehicle, OnRacePrefs);
    SetHandlers(0x5a4, 0, OnComputerVehicle, OnRacePrefs);
    SetHandlers(0x580, 0, OnOpponentCount, OnRacePrefs);
    SetHandlers(0x581, 0, OnOpponentCount, OnRacePrefs);
    SetHandlers(0x582, 0, OnOpponentCount, OnRacePrefs);
    SetHandlers(0x583, 0, OnOpponentCount, OnRacePrefs);
    SetHandlers(0x584, 0, Unk0x0042dbb0, OnRacePrefs);
    SetHandlers(0x58f, 0, Unk0x0042dbb0, OnRacePrefs);
    SetHandlers(0x585, 0, Unk0x0042dbc0, OnRacePrefs);
    SetHandlers(0x586, 0, Unk0x0042dbc0, OnRacePrefs);
    SetHandlers(0x587, 0, Unk0x0042dbc0, OnRacePrefs);
    SetHandlers(0x588, 0, Unk0x0042dbc0, OnRacePrefs);
    SetHandlers(0x589, 0, Unk0x0042dbc0, OnRacePrefs);
    SetHandlers(0x58a, 0, Unk0x0042dbc0, OnRacePrefs);
    SetHandlers(0x58b, 0, Unk0x0042dbc0, OnRacePrefs);
    SetHandlers(0x58c, 0, Unk0x0042dbc0, OnRacePrefs);
    SetHandlers(0x58d, 0, Unk0x0042dbc0, OnRacePrefs);
    SetHandlers(0x58e, 0, Unk0x0042dbc0, OnRacePrefs);
    SetButtonFrame(0x579, 3);
    SetControlFlags(0x400, 0x579, 0);
}

// FUNCTION: RCRACERS 0x0042db70
int __fastcall OnPowerUps(TBIButton* p_button, int p_event)
{
    return OnChoice(p_button, p_event, g_powerUpChoices, &g_powerUps);
}

// FUNCTION: RCRACERS 0x0042db80
int __fastcall OnOpponentKind(TBIButton* p_button, int p_event)
{
    return OnChoice(p_button, p_event, g_opponentKindChoices, &g_computerOpponentsM);
}

// FUNCTION: RCRACERS 0x0042db90
int __fastcall OnComputerVehicle(TBIButton* p_button, int p_event)
{
    return OnChoice(p_button, p_event, g_computerVehicleChoices, &g_computerVehicle);
}

// FUNCTION: RCRACERS 0x0042dba0
int __fastcall OnOpponentCount(TBIButton* p_button, int p_event)
{
    return OnChoice(p_button, p_event, g_opponentCountChoices, &g_computerOpponents);
}
