// the screen between the races of a cup where the car gets better tires, shocks and motor
#include "menus/screens.h"

#include "sim/players.h"
#include "sim/race.h"

#include <stdio.h>
#include <string.h>

int StartSound(int p_sound, const void* p_params);            // 0x40cc80
char* __fastcall ToUpper(char* p_string);                     // 0x404990
const char* __fastcall GetVehicleName(int p_car);             // 0x4321d0
int __fastcall OnRanking(int p_id, int p_value);              // 0x42c830
void __fastcall SetupRanking(TBInterface* p_page);            // 0x42c390

// the sounds of the bought parts, defined in trackselect.cpp
extern const int g_unk0x004635f4[4]; // 0x4635f4

void __fastcall DrawUpgradeTitle(TBIButton* p_control);
void __fastcall DrawUpgradePrice(TBIButton* p_control);
void __fastcall DrawCredits(TBIButton* p_control);
void __fastcall DrawUpgradeMessage(TBIButton* p_control);
int __fastcall OnUpgradeShop(int p_id, int p_value);
void __fastcall CloseUpgradeShop();
void __fastcall BuyUpgrade(int p_part);

// by part: tires, shocks and motor, in cents
// GLOBAL: RCRACERS 0x0046b6ec
int g_partPrices[4] = {1000, 1000, 1500, 0};

// GLOBAL: RCRACERS 0x0046b6fc
const char* g_partNames[3] = {
    "Reifen",
    "Sto\xdf"
    "d\xe4mpfer",
    "Motor"};

// frames the message below the car stays
// GLOBAL: RCRACERS 0x010dad40
int g_upgradeMessageTime;

// GLOBAL: RCRACERS 0x010dad44
TBFont* g_upgradeTitleFont;

// GLOBAL: RCRACERS 0x010dad48
TBFont* g_upgradePriceFont;

// GLOBAL: RCRACERS 0x010dad4c
TBFont* g_upgradeMessageFont;

// GLOBAL: RCRACERS 0x010dad50
void* g_upgradePage;

// GLOBAL: RCRACERS 0x010dad54
const char* g_upgradeMessage;

inline void ShowUpgradeLevels()
{
    SetButtonFrame(0xaf6, g_profile.m_levels[g_profile.m_car - 1][2]);
    SetButtonFrame(0xaf8, g_profile.m_levels[g_profile.m_car - 1][0]);
    SetButtonFrame(0xaf7, g_profile.m_levels[g_profile.m_car - 1][1]);
}

// FUNCTION: RCRACERS 0x00431460
void __fastcall SetupUpgradeShop(TBInterface* p_page)
{
    g_cheats.Clear();
    PlayResultMusic();
    g_upgradePage = (void*) p_page->m_unk0x04;
    g_upgradeMessageTime = 0;
    g_upgradeTitleFont = LoadFont("heat_results1.tbf");
    g_upgradePriceFont = LoadFont("heat_results2.tbf");
    g_upgradeMessageFont = LoadFont("tselect.tbf");
    g_profile.Load(1);
    SetButtonFrame(0xafa, g_profile.m_cup.m_mode);
    SetHandlers(0xafa, DrawUpgradeTitle, 0, OnUpgradeShop);
    SetHandlers(0xafb, DrawUpgradePrice, 0, OnUpgradeShop);
    SetHandlers(0xafd, DrawUpgradePrice, 0, OnUpgradeShop);
    SetHandlers(0xafc, DrawUpgradePrice, 0, OnUpgradeShop);
    SetHandlers(0xb01, DrawUpgradeMessage, 0, OnUpgradeShop);
    SetHandlers(0xaf9, DrawCredits, 0, OnUpgradeShop);
    ShowUpgradeLevels();
}

// FUNCTION: RCRACERS 0x004315a0
void __fastcall DrawUpgradeTitle(TBIButton* p_control)
{
    p_control->Draw();

    char text[80];
    sprintf(text, "%s, MODERNISIEREN SIE IHREN %s", g_profile.m_name, GetVehicleName(g_profile.m_car));
    int x = (p_control->m_width - g_upgradeTitleFont->GetWidth(text, -1, 1)) / 2 + p_control->m_x;
    int y = (p_control->m_height - g_upgradeTitleFont->GetHeight(text, -1)) / 2 + p_control->m_y;
    DrawRgbText(g_upgradeTitleFont, text, x, y, 0xffffff);
}

// FUNCTION: RCRACERS 0x00431640
void __fastcall DrawUpgradePrice(TBIButton* p_control)
{
    p_control->Draw();

    int part = 0;

    switch (p_control->m_id) {
    case 0xafb:
        part = 2;
        break;
    case 0xafc:
        part = 1;
        break;
    case 0xafd:
        part = 0;
        break;
    }

    int price = g_partPrices[part];
    char text[80];
    char* end = text + sprintf(text, "%s ", g_partNames[part]);
    sprintf(end, "$%d", price / 100);
    ToUpper(text);
    int x = (p_control->m_width - g_upgradePriceFont->GetWidth(text, -1, 1)) / 2 + p_control->m_x;
    int y = (p_control->m_height - g_upgradePriceFont->GetHeight(text, -1)) / 2 + p_control->m_y;
    DrawRgbText(g_upgradePriceFont, text, x, y, 0xffffff);
}

// FUNCTION: RCRACERS 0x00431720
void __fastcall DrawCredits(TBIButton* p_control)
{
    p_control->Draw();

    char text[80];
    sprintf(text, "$%d,%02d", g_profile.m_cup.m_entries[0].m_credits / 100, g_profile.m_cup.m_entries[0].m_credits % 100);
    int x = (p_control->m_width - g_upgradePriceFont->GetWidth(text, -1, 1)) / 2 + p_control->m_x;
    int y = (p_control->m_height - g_upgradePriceFont->GetHeight(text, -1)) / 2 + p_control->m_y;
    DrawRgbText(g_upgradePriceFont, text, x, y, 0xffffff);
}

// the message blinks for its last frames
// FUNCTION: RCRACERS 0x004317d0
void __fastcall DrawUpgradeMessage(TBIButton* p_control)
{
    p_control->Draw();

    PALETTEENTRY color = {0, 0x24, 0, 0};
    TBPaletteSearch* palette = p_control->m_surface->m_palette;
    p_control->m_surface->SetColor(palette->FindNearest(&color, 10, 0xec));
    p_control->m_surface->SetMode(8);
    p_control->m_surface->DrawRect(p_control);
    p_control->m_surface->AddClip(p_control, 0);

    if (g_upgradeMessageTime > 0) {
        if (((unsigned char) ~(g_upgradeMessageTime >> 2) & 1) || g_upgradeMessageTime < 30) {
            const char* message = g_upgradeMessage;
            int x = p_control->m_width + p_control->m_x - g_upgradeMessageFont->GetWidth(message, -1, 1) - 15;
            int y = (p_control->m_height - g_upgradeMessageFont->GetHeight(message, -1)) / 2 + p_control->m_y + 3;
            DrawRgbText(g_upgradeMessageFont, message, x, y, 0xff);
        }

        g_upgradeMessageTime--;
    }

    p_control->m_redraw = 1;
}

// FUNCTION: RCRACERS 0x004318d0
int __fastcall OnUpgradeShop(int p_id, int p_value)
{
    if ((g_cheats.m_flags & 1) == 1 && _stricmp(g_profile.m_name, "i cheat") == 0) {
        g_profile.m_cup.m_entries[0].m_credits += 20000;

        if (g_profile.m_cup.m_entries[0].m_credits > 99999) {
            g_profile.m_cup.m_entries[0].m_credits = 99999;
        }

        UpdateMenu(g_upgradePage);
        g_cheats.m_flags &= ~1;
    }

    switch (p_id) {
    case 0xaf2:
        BuyUpgrade(1);
        break;
    case 0xaf1:
        BuyUpgrade(2);
        break;
    case 0xaf3:
        BuyUpgrade(0);
        break;
    case 0xaf5:
        CloseUpgradeShop();
        g_profile.m_credits = g_profile.m_cup.m_entries[0].m_credits;
        g_profile.Save(1);
        OpenMenu("NextRace.tbi", OnRanking, (MenuSetup) SetupRanking, &g_unk0x0046ff80);
        break;
    case -1:
    case 0xaf4:
        g_profile.m_credits = g_profile.m_cup.m_entries[0].m_credits;
        g_profile.Save(1);
        CloseUpgradeShop();
        OpenMenu("MainMenu.tbi", OnMainMenu, (MenuSetup) SetupMainMenu, &g_unk0x0046ff80);
        break;
    }

    return p_value;
}

// FUNCTION: RCRACERS 0x00431a10
void __fastcall CloseUpgradeShop()
{
    g_upgradeTitleFont->Release();
    g_upgradePriceFont->Release();
    g_upgradeMessageFont->Release();
}

// FUNCTION: RCRACERS 0x00431a30
void __fastcall BuyUpgrade(int p_part)
{
    if (g_profile.m_levels[g_profile.m_car - 1][p_part] < 4) {
        if (g_partPrices[p_part] <= g_profile.m_cup.m_entries[0].m_credits) {
            StartSound(g_unk0x004635f4[p_part], 0);
            g_profile.m_cup.m_entries[0].m_credits -= g_partPrices[p_part];
            g_profile.m_levels[g_profile.m_car - 1][p_part]++;
            ShowUpgradeLevels();
            UpdateMenu(g_upgradePage);
        } else {
            StartSound(0xbc2, 0);
            g_upgradeMessage = "LEIDER NICHT GENUG GELD.";
            g_upgradeMessageTime = 60;
        }
    } else {
        StartSound(0xbc2, 0);
        g_upgradeMessage = "KEINE MODERNISIERUNG M\xd6GLICH.";
        g_upgradeMessageTime = 60;
    }
}

// FUNCTION: RCRACERS 0x00431b40
void __fastcall OpenUpgradeShop()
{
    OpenMenu("upgrade.tbi", OnUpgradeShop, (MenuSetup) SetupUpgradeShop, &g_unk0x0046ff80);
}
