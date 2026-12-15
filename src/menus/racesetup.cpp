// the screen before a race of two: the keys of both players
#include "menus/screens.h"
#include "menus/settings.h"

#include "chaos/input/controlmap.h"
#include "sim/players.h"

#include <string.h>

extern ControlMap g_controls[4];

// GLOBAL: RCRACERS 0x004635c4
extern const int g_swapStatusChoices[3] = {0xc83, 0xc84, 0};

// GLOBAL: RCRACERS 0x010dac48
TBFont* g_setupFont;

// GLOBAL: RCRACERS 0x010dac4c
TBFont* g_calculatorFont;

void __fastcall DrawBinding(TBIButton* p_control, int p_player, int p_action);
void __fastcall CloseRaceSetup();
void __fastcall DrawPlayerName(TBIButton* p_control);
int __fastcall OnRaceSetup(int p_id, int p_value);

// FUNCTION: RCRACERS 0x0042f7c0
void __fastcall DrawBindingButton(TBIButton* p_control)
{
    switch (p_control->m_id) {
    case 0xc87:
        DrawBinding(p_control, 0, 3);
        break;
    case 0xc89:
        DrawBinding(p_control, 0, 4);
        break;
    case 0xc88:
        DrawBinding(p_control, 0, 1);
        break;
    case 0xc8a:
        DrawBinding(p_control, 0, 2);
        break;
    case 0xc8b:
        DrawBinding(p_control, 0, 9);
        break;
    case 0xc8d:
        DrawBinding(p_control, 1, 3);
        break;
    case 0xc8e:
        DrawBinding(p_control, 1, 4);
        break;
    case 0xc8c:
        DrawBinding(p_control, 1, 1);
        break;
    case 0xc8f:
        DrawBinding(p_control, 1, 2);
        break;
    case 0xc90:
        DrawBinding(p_control, 1, 9);
        break;
    }
}

// FUNCTION: RCRACERS 0x0042f870
void __fastcall DrawBinding(TBIButton* p_control, int p_player, int p_action)
{
    int shade = GetColorIndex(0x84000);
    int fill = GetColorIndex(0x11e354);
    int color = GetColorIndex(0xfcfcfc);

    p_control->m_surface->SetColor(shade);
    p_control->m_surface->SetMode(8);
    p_control->m_surface->DrawRect(p_control);
    p_control->m_surface->SetColor(fill);
    p_control->m_surface->ClearMode(8);
    p_control->m_surface->DrawRect(p_control);

    char binding[0x100];
    unsigned int device = g_controls[p_player].m_device;
    g_controls[p_player].GetBindingText(p_action, device, binding);
    TranslateText(binding);

    TBFontTextControl text(g_calculatorFont);
    text.m_x = p_control->m_x;
    text.m_y = p_control->m_y;
    text.m_width = p_control->m_width;
    text.m_height = p_control->m_height;
    text.m_flags = 0x20;
    text.m_text = binding;

    p_control->m_surface->SetColor(color);
    p_control->m_surface->DrawControl(&text);
}

// FUNCTION: RCRACERS 0x0042f9e0
void __fastcall SetupRaceSetup()
{
    g_setupFont = LoadFont("race_setup.tbf");
    g_calculatorFont = LoadFont("calculator.tbf");

    int device = g_controls[0].m_device;
    SetButtonFrame(0xc81, device);
    SetButtonFrame(0xc93, device == 1);
    device = g_controls[1].m_device;
    SetButtonFrame(0xc82, device);
    SetButtonFrame(0xc94, device == 1);

    SetHandlers(0xc91, DrawPlayerName, 0, OnRaceSetup);
    SetHandlers(0xc92, DrawPlayerName, 0, OnRaceSetup);
    SetHandlers(0xc87, DrawBindingButton, 0, OnRaceSetup);
    SetHandlers(0xc89, DrawBindingButton, 0, OnRaceSetup);
    SetHandlers(0xc88, DrawBindingButton, 0, OnRaceSetup);
    SetHandlers(0xc8a, DrawBindingButton, 0, OnRaceSetup);
    SetHandlers(0xc8b, DrawBindingButton, 0, OnRaceSetup);
    SetHandlers(0xc8d, DrawBindingButton, 0, OnRaceSetup);
    SetHandlers(0xc8e, DrawBindingButton, 0, OnRaceSetup);
    SetHandlers(0xc8c, DrawBindingButton, 0, OnRaceSetup);
    SetHandlers(0xc8f, DrawBindingButton, 0, OnRaceSetup);
    SetHandlers(0xc90, DrawBindingButton, 0, OnRaceSetup);
    int __fastcall OnSwapStatus(TBIButton * p_button, int p_event);
    SetHandlers(0xc83, 0, OnSwapStatus, OnRaceSetup);
    SetHandlers(0xc84, 0, OnSwapStatus, OnRaceSetup);
}

// FUNCTION: RCRACERS 0x0042fb80
int __fastcall OnSwapStatus(TBIButton* p_button, int p_event)
{
    return OnChoice(p_button, p_event, g_swapStatusChoices, &g_prefs.m_flipView);
}

// FUNCTION: RCRACERS 0x0042fb90
void __fastcall DrawPlayerName(TBIButton* p_control)
{
    p_control->Draw();

    int player = (p_control->m_id != 0xc91) + 1;
    Profile profile;
    profile.Load(player);

    char name[0x50];
    strcpy(name, profile.m_name);

    int width = g_setupFont->GetWidth(name, -1, 1);
    int x;

    if (width > p_control->m_width) {
        x = p_control->m_x - width + p_control->m_width;
    } else {
        x = p_control->m_x + (p_control->m_width - width) / 2;
    }

    int y = (p_control->m_height - g_setupFont->GetHeight(name, -1)) / 2 + p_control->m_y - 1;
    DrawStyledText(g_setupFont, name, x, y, player);
}

// FUNCTION: RCRACERS 0x0042fc60
int __fastcall OnRaceSetup(int p_id, int p_value)
{
    switch (p_id) {
    case -1:
    case 0xc85:
        CloseRaceSetup();
        ShowTrackSelection();
        break;
    case 0xc86:
        CloseRaceSetup();
        OpenMenu("MainMenu.tbi", OnMainMenu, (MenuSetup) SetupMainMenu, &g_unk0x0046ff80);
        break;
    }

    return p_value;
}

// FUNCTION: RCRACERS 0x0042fcb0
void __fastcall CloseRaceSetup()
{
    if (g_setupFont) {
        g_setupFont->Release();
        g_setupFont = 0;
    }

    if (g_calculatorFont) {
        g_calculatorFont->Release();
        g_calculatorFont = 0;
    }
}

// FUNCTION: RCRACERS 0x0042fcf0
void __fastcall OpenRaceSetup()
{
    OpenMenu("race_setup.tbi", OnRaceSetup, (MenuSetup) SetupRaceSetup, &g_unk0x0046ff80);
}
