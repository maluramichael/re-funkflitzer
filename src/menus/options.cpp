// the option screens for sound, graphics and the race
#include "menus/screens.h"

#include "chaos/common.h"
#include "sim/sounds.h"

extern int g_unk0x010da948;
extern int g_gammaOffset;
extern int g_unk0x010da960;
extern int g_swapStatus;
extern int g_showNames;
extern int g_unk0x010da970; // the type of the race
extern int g_lapCount;

// GLOBAL: RCRACERS 0x010da938
int g_engineVolume;

// GLOBAL: RCRACERS 0x010da940
int g_musicVolume;

// GLOBAL: RCRACERS 0x010da944
int g_announcerVolume;

// the ids of the buttons of one choice, 0 terminated
// GLOBAL: RCRACERS 0x00463500
extern const int g_raceTypeChoices[3] = {0x584, 0x58f, 0};

// GLOBAL: RCRACERS 0x0046350c
extern const int g_lapChoices[11] = {0x585, 0x586, 0x587, 0x588, 0x589, 0x58a, 0x58b, 0x58c, 0x58d, 0x58e, 0};

// GLOBAL: RCRACERS 0x00463538
extern const int g_nameChoices[3] = {0x521, 0x520, 0};

// GLOBAL: RCRACERS 0x00463544
extern const int g_unk0x00463544[3] = {0x51a, 0x519, 0};

// width in the low, height in the high word
// GLOBAL: RCRACERS 0x00463550
extern const int g_resolutions[3] = {0x1e00280, 0x2580320, 0x3000400};

// GLOBAL: RCRACERS 0x0046355c
extern const int g_resolutionChoices[4] = {0x51d, 0x51e, 0x51f, 0};

// GLOBAL: RCRACERS 0x010d91a4
int g_unk0x010d91a4;

// GLOBAL: RCRACERS 0x010d91a8
int g_unk0x010d91a8;

// GLOBAL: RCRACERS 0x010d91ac
int g_unk0x010d91ac;

int __fastcall OnRacePrefs(int p_id, int p_value);
void __fastcall SetupRacePrefs(TBInterface* p_page); // 0x42d920, not rebuilt yet
int __fastcall OnEngineVolume(TBIButton* p_button, int p_event);
int __fastcall OnAnnouncerVolume(TBIButton* p_button, int p_event);
int __fastcall OnSoundVolume(TBIButton* p_button, int p_event);
int __fastcall OnMusicVolume(TBIButton* p_button, int p_event);
int __fastcall OnSoundPrefs(int p_id, int p_value);

// FUNCTION: RCRACERS 0x0042dbb0
int __fastcall OnRaceType(TBIButton* p_button, int p_event)
{
    return OnChoice(p_button, p_event, g_raceTypeChoices, &g_unk0x010da970);
}

// the choices count from 0
// FUNCTION: RCRACERS 0x0042dbc0
int __fastcall OnLapCount(TBIButton* p_button, int p_event)
{
    g_lapCount--;
    int result = OnChoice(p_button, p_event, g_lapChoices, &g_lapCount);
    g_lapCount++;
    return result;
}

// FUNCTION: RCRACERS 0x0042dbf0
int __fastcall OnRacePrefs(int p_id, int p_value)
{
    switch (p_id) {
    case 0x57b:
        g_unk0x010d91a4 = 0;
        OpenControlPrefs();
        break;
    case 0x57a:
        g_unk0x010d91a4 = 0;
        OpenGraphicsPrefs();
        break;
    case 0x59a:
        ResetCurrentSettings();
        ApplyCurrentSettings();
        break;
    case 0x59d:
        g_unk0x010d91a4 = 0;
        OpenSoundPrefs();
        break;
    case 0x59c:
        g_unk0x010d91a4 = 0;
        SaveCurrentSettings();
        OpenMenu("MainMenu.tbi", OnMainMenu, (MenuSetup) SetupMainMenu, &g_unk0x0046ff80);
        break;
    case -1:
    case 0x59b:
        g_unk0x010d91a4 = 0;
        LoadCurrentSettings();
        ApplyCurrentSettings();
        OpenMenu("MainMenu.tbi", OnMainMenu, (MenuSetup) SetupMainMenu, &g_unk0x0046ff80);
        break;
    }

    return p_value;
}

// FUNCTION: RCRACERS 0x0042dcb0
void __fastcall OpenRacePrefs()
{
    OpenMenu("prefs_race.tbi", OnRacePrefs, (MenuSetup) SetupRacePrefs, &g_unk0x0046ff80);
}

// FUNCTION: RCRACERS 0x0042dcd0
void __fastcall SetupSoundPrefs(TBInterface* p_page)
{
    g_unk0x010d91ac = p_page->m_unk0x04;
    SetHandlers(0x5e4, 0, OnEngineVolume, OnSoundPrefs);
    SetHandlers(0x5e6, 0, OnAnnouncerVolume, OnSoundPrefs);
    SetHandlers(0x5e7, 0, OnSoundVolume, OnSoundPrefs);
    SetHandlers(0x5e8, 0, OnMusicVolume, OnSoundPrefs);
    SetControlFlags(0x201, 0x5e4, 0);
    SetControlFlags(0x201, 0x5e6, 0);
    SetControlFlags(0x201, 0x5e7, 0);
    SetControlFlags(0x201, 0x5e8, 0);
    SetButtonFrame(0x5e0, 3);
    SetControlFlags(0x400, 0x5e0, 0);
}

// FUNCTION: RCRACERS 0x0042dda0
int __fastcall OnEngineVolume(TBIButton* p_button, int p_event)
{
    return OnSlider(p_button, p_event, &g_engineVolume, 100);
}

// FUNCTION: RCRACERS 0x0042ddb0
int __fastcall OnAnnouncerVolume(TBIButton* p_button, int p_event)
{
    return OnSlider(p_button, p_event, &g_announcerVolume, 100);
}

// FUNCTION: RCRACERS 0x0042ddc0
int __fastcall OnSoundVolume(TBIButton* p_button, int p_event)
{
    int result = OnSlider(p_button, p_event, &g_soundVolume, 100);
    // the settings start with the engine volume
    ApplySoundSettings((Settings*) &g_engineVolume);
    return result;
}

// FUNCTION: RCRACERS 0x0042dde0
int __fastcall OnMusicVolume(TBIButton* p_button, int p_event)
{
    int previous = g_musicVolume;
    int result = OnSlider(p_button, p_event, &g_musicVolume, 100);

    if (previous != g_musicVolume) {
        UpdateMusicVolume();
    }

    return result;
}

// FUNCTION: RCRACERS 0x0042de10
int __fastcall OnSoundPrefs(int p_id, int p_value)
{
    switch (p_id) {
    case 0x5de:
        g_unk0x010d91ac = 0;
        OpenControlPrefs();
        break;
    case 0x5dd:
        g_unk0x010d91ac = 0;
        OpenRacePrefs();
        break;
    case 0x5df:
        g_unk0x010d91ac = 0;
        OpenGraphicsPrefs();
        break;
    case 0x5e3:
        g_unk0x010d91ac = 0;
        SaveCurrentSettings();
        OpenMenu("MainMenu.tbi", OnMainMenu, (MenuSetup) SetupMainMenu, &g_unk0x0046ff80);
        break;
    case -1:
    case 0x5e2:
        g_unk0x010d91ac = 0;
        LoadCurrentSettings();
        ApplyCurrentSettings();
        OpenMenu("MainMenu.tbi", OnMainMenu, (MenuSetup) SetupMainMenu, &g_unk0x0046ff80);
        break;
    case 0x5e1:
        ResetCurrentSettings();
        ApplyCurrentSettings();
        break;
    }

    return p_value;
}

// FUNCTION: RCRACERS 0x0042def0
void __fastcall OpenSoundPrefs()
{
    OpenMenu("prefs_sounds.tbi", OnSoundPrefs, (MenuSetup) SetupSoundPrefs, &g_unk0x0046ff80);
}

int __fastcall OnShowNames(TBIButton* p_button, int p_event);
int __fastcall Unk0x0042e010(TBIButton* p_button, int p_event);
int __fastcall OnResolution(TBIButton* p_button, int p_event);
int __fastcall OnGamma(TBIButton* p_button, int p_event);
int __fastcall OnGraphicsPrefs(int p_id, int p_value);

// FUNCTION: RCRACERS 0x0042df10
void __fastcall SetupGraphicsPrefs(TBInterface* p_page)
{
    g_unk0x010d91a8 = p_page->m_unk0x04;
    SetHandlers(0x521, 0, OnShowNames, OnGraphicsPrefs);
    SetHandlers(0x520, 0, OnShowNames, OnGraphicsPrefs);
    SetHandlers(0x51a, 0, Unk0x0042e010, OnGraphicsPrefs);
    SetHandlers(0x519, 0, Unk0x0042e010, OnGraphicsPrefs);
    SetHandlers(0x51d, 0, OnResolution, OnGraphicsPrefs);
    SetHandlers(0x51e, 0, OnResolution, OnGraphicsPrefs);
    SetHandlers(0x51f, 0, OnResolution, OnGraphicsPrefs);
    SetHandlers(0x525, 0, OnGamma, OnGraphicsPrefs);
    SetControlFlags(0x201, 0x525, 0);
    SetButtonFrame(0x518, 3);
    SetControlFlags(0x400, 0x518, 0);
}

// FUNCTION: RCRACERS 0x0042e000
int __fastcall OnShowNames(TBIButton* p_button, int p_event)
{
    return OnChoice(p_button, p_event, g_nameChoices, &g_showNames);
}

// FUNCTION: RCRACERS 0x0042e010
int __fastcall Unk0x0042e010(TBIButton* p_button, int p_event)
{
    return OnChoice(p_button, p_event, g_unk0x00463544, &g_unk0x010da948);
}

// FUNCTION: RCRACERS 0x0042e020
int __fastcall OnResolution(TBIButton* p_button, int p_event)
{
    int index = 1;

    for (int i = 0; i < 3; i++) {
        if (g_resolutions[i] == g_unk0x010da960) {
            index = i;
            break;
        }
    }

    int result = OnChoice(p_button, p_event, g_resolutionChoices, &index);
    g_unk0x010da960 = g_resolutions[index];
    g_unk0x010da960 = ApplyResolution(g_unk0x010da960);
    return result;
}

// FUNCTION: RCRACERS 0x0042e080
int __fastcall OnGamma(TBIButton* p_button, int p_event)
{
    return OnSlider(p_button, p_event, &g_gammaOffset, 100);
}

// FUNCTION: RCRACERS 0x0042e090
int __fastcall OnGraphicsPrefs(int p_id, int p_value)
{
    switch (p_id) {
    case 0x516:
        g_unk0x010d91a8 = 0;
        OpenControlPrefs();
        break;
    case 0x515:
        g_unk0x010d91a8 = 0;
        OpenRacePrefs();
        break;
    case 0x517:
        g_unk0x010d91a8 = 0;
        OpenSoundPrefs();
        break;
    case 0x524:
        g_unk0x010d91a8 = 0;
        SaveCurrentSettings();
        OpenMenu("MainMenu.tbi", OnMainMenu, (MenuSetup) SetupMainMenu, &g_unk0x0046ff80);
        break;
    case -1:
    case 0x523:
        g_unk0x010d91a8 = 0;
        LoadCurrentSettings();
        ApplyCurrentSettings();
        OpenMenu("MainMenu.tbi", OnMainMenu, (MenuSetup) SetupMainMenu, &g_unk0x0046ff80);
        break;
    case 0x522:
        ResetCurrentSettings();
        ApplyCurrentSettings();
        break;
    }

    return p_value;
}

// FUNCTION: RCRACERS 0x0042e170
void __fastcall OpenGraphicsPrefs()
{
    OpenMenu("prefs_graphics.tbi", OnGraphicsPrefs, (MenuSetup) SetupGraphicsPrefs, &g_unk0x0046ff80);
}
