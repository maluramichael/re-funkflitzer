// the screens where the players choose and paint their cars, the original is menus/vehicle_select.cpp
#include "menus/screens.h"
#include "menus/signin.h"

#include "chaos/common.h"
#include "sim/players.h"

#include <stdio.h>
#include <windows.h>

#define SOURCE_FILE "c:\\rcracing\\Dev\\menus\\vehicle_select.cpp"

#include "chaos/input/mouse.h"

int __fastcall ClearControlFlags(unsigned int p_flags, int p_id, int p_page); // 0x432f70
void __fastcall ShowButton(int p_id, unsigned char p_show);                    // 0x405150
void __fastcall OpenGarage();                                                  // 0x4322e0
void __fastcall DrawPaintTitle(TBIButton* p_control);                          // 0x432aa0
int __fastcall OnPaintShop(int p_id, int p_value);                             // 0x432b40

void __fastcall ShowAboutPage(int p_button, int p_text);
int __fastcall OnAboutVehicle(int p_id, int p_value);
void __fastcall SetupGarage(TBInterface* p_page);
int __fastcall OnGarageTitle(TBIButton* p_button, int p_event);
void __fastcall DrawGarageTitle(TBIButton* p_control);
int __fastcall OnGarageCar(TBIButton* p_button, int p_event);
int __fastcall OnGarage(int p_id, int p_value);
void __fastcall CloseGarage();
void __fastcall ChooseCar(int p_car, int p_input);
void __fastcall PreviousGaragePlayer();
void __fastcall OpenPaintShop();
void __fastcall SetupPaintShop(TBInterface* p_page);
void __fastcall PaintCar(int p_color, int p_input);
void __fastcall NextGaragePlayer();
int __fastcall OnPaintAnimation(TBIButton* p_button, int p_event);
int __fastcall OnPaintArea(TBIButton* p_button, int p_event);

// the car a click on the picture of the car leads to
// GLOBAL: RCRACERS 0x00463608
extern const int g_nextCar[4] = {2, 3, 1, 0};

// GLOBAL: RCRACERS 0x0046b764
const char* g_vehicleNames[4] = {"BUGGY", "STADION-TRUCK", "MONSTER-TRUCK", "BAJA-BUG"};

// GLOBAL: RCRACERS 0x010dadd8
void* g_garagePage;

// GLOBAL: RCRACERS 0x010daddc
void* g_paintPage;

// the title of the garage blinks a few times
// GLOBAL: RCRACERS 0x010dade0
unsigned char g_garageTitleShown;

// 0 = the car rolls in, 1 = choosing the colour
// GLOBAL: RCRACERS 0x010dade4
int g_paintState;

// GLOBAL: RCRACERS 0x010dade8
unsigned int g_garageBlinkTime;

// GLOBAL: RCRACERS 0x010dadf0
int g_garageBlinks;

// GLOBAL: RCRACERS 0x010dadf4
void* g_aboutVehiclePage;

// GLOBAL: RCRACERS 0x010dadf8
TBFont* g_garageFont;

// FUNCTION: RCRACERS 0x004321d0
const char* __fastcall GetVehicleName(int p_car)
{
    return g_vehicleNames[(p_car - 1) & 3];
}

// FUNCTION: RCRACERS 0x004321e0
void __fastcall SetupAboutVehicle(TBInterface* p_page)
{
    g_aboutVehiclePage = (void*) p_page->m_unk0x04;
    ShowAboutPage(0x1f43, 0x1f49);
}

// FUNCTION: RCRACERS 0x00432200
void __fastcall ShowAboutPage(int p_button, int p_text)
{
    SetControlFlags(0x404, 0x1f47, 0);
    SetControlFlags(0x404, 0x1f48, 0);
    SetControlFlags(0x404, 0x1f49, 0);
    SetControlFlags(0x404, 0x1f46, 0);
    ClearControlFlags(4, p_text, 0);
    UpdateMenu(g_aboutVehiclePage);
}

// FUNCTION: RCRACERS 0x00432270
int __fastcall OnAboutVehicle(int p_id, int p_value)
{
    switch (p_id) {
    case 0x1f41:
        ShowAboutPage(p_id, 0x1f47);
        break;
    case 0x1f42:
        ShowAboutPage(p_id, 0x1f48);
        break;
    case 0x1f43:
        ShowAboutPage(p_id, 0x1f49);
        break;
    case 0x1f44:
        ShowAboutPage(p_id, 0x1f46);
        break;
    case 0x1f45:
        CloseDialog();
        break;
    }

    return p_value;
}

// FUNCTION: RCRACERS 0x004322e0
void __fastcall OpenGarage()
{
    g_profile.Load(g_unk0x010dac60.m_player);

    const char* page = 0;

    switch (g_profile.m_car) {
    case 1:
        page = "main_buggy.tbi";
        break;
    case 2:
        page = "main_stadium.tbi";
        break;
    case 3:
        page = "main_monster.tbi";
        break;
    case 4:
        page = "main_baja.tbi";
        break;
    }

    if (!page) {
        Assert(SOURCE_FILE, 175, "", 1);
    }

    OpenMenu(page, OnGarage, (MenuSetup) SetupGarage, &g_unk0x0046ff80);
}

// FUNCTION: RCRACERS 0x00432370
void __fastcall SetupGarage(TBInterface* p_page)
{
    g_garagePage = (void*) p_page->m_unk0x04;
    g_garageFont = LoadFont("vselect.tbf");
    g_garageBlinks = 4;
    g_garageTitleShown = 1;
    g_garageBlinkTime = timeGetTime() + 300;
    SetHandlers(0xa2a, DrawGarageTitle, OnGarageTitle, OnGarage);
    g_profile.Load(g_unk0x010dac60.m_player);
    SetControlFlags(0xc, 0xa2b, 0);
    SetControlFlags(0xc, 0xa2c, 0);
    SetControlFlags(0xc, 0xa2e, 0);
    SetControlFlags(0xc, 0xa36, 0);
    SetControlFlags(0x400, 0xa29, 0);
    SetButtonFrame(0xa35, g_profile.m_colors[g_profile.m_car - 1] - 1);
    SetHandlers(0xa35, 0, OnGarageCar, OnGarage);
}

// FUNCTION: RCRACERS 0x00432460
int __fastcall OnGarageTitle(TBIButton* p_button, int p_event)
{
    unsigned int now = timeGetTime();

    if (g_garageBlinks > 0 && now >= g_garageBlinkTime) {
        g_garageBlinkTime = now + 300;
        g_garageTitleShown = !g_garageTitleShown;
        g_garageBlinks--;
        p_button->m_redraw++;
    }

    return p_event;
}

// FUNCTION: RCRACERS 0x004324c0
void __fastcall DrawGarageTitle(TBIButton* p_control)
{
    p_control->Draw();

    if (g_garageTitleShown) {
        char text[80];
        sprintf(text, "%s, W\xc4HLEN  SIE  IHR   FAHRZEUG", g_profile.m_name);
        int x = (p_control->m_width - g_garageFont->GetWidth(text, -1, 1)) / 2 + p_control->m_x;
        int y = (p_control->m_height - g_garageFont->GetHeight(text, -1)) / 2 + p_control->m_y;
        DrawStyledText(g_garageFont, text, x, y + 2, g_unk0x010dac60.m_player);
    }
}

// a click on the car itself counts as one on its button
// FUNCTION: RCRACERS 0x00432560
int __fastcall OnGarageCar(TBIButton* p_button, int p_event)
{
    if ((p_event & 1) && (g_unk0x010dbf50 & 6) && g_mouseX >= 0xe2 && g_mouseX < 0x228 && g_mouseY >= 0 &&
        g_mouseY < 0x110) {
        p_event |= 0x300;
    }

    return p_event;
}

// FUNCTION: RCRACERS 0x004325a0
int __fastcall OnGarage(int p_id, int p_value)
{
    switch (p_id) {
    case -1:
    case 0xa2d:
        CloseGarage();
        PreviousGaragePlayer();
        break;
    case 0xa2f:
        CloseGarage();
        g_profile.Save(g_unk0x010dac60.m_player);
        OpenPaintShop();
        break;
    case 0xa30:
        OpenDialog("about_veh.tbi", OnAboutVehicle, (MenuSetup) SetupAboutVehicle, &g_unk0x0046ff80);
        break;
    case 0xa31:
        ChooseCar(3, p_value);
        break;
    case 0xa35:
        ChooseCar(g_nextCar[(g_profile.m_car - 1) & 3] + 1, 0);
        break;
    case 0xa32:
        ChooseCar(2, p_value);
        break;
    case 0xa34:
        ChooseCar(1, p_value);
        break;
    case 0xa33:
        ChooseCar(4, p_value);
        break;
    }

    return p_value;
}

// FUNCTION: RCRACERS 0x004326a0
void __fastcall CloseGarage()
{
    g_garageFont->Release();
}

// a double click on a car goes on to the paint shop
// FUNCTION: RCRACERS 0x004326b0
void __fastcall ChooseCar(int p_car, int p_input)
{
    g_profile.m_car = p_car;
    CloseGarage();
    g_profile.Save(g_unk0x010dac60.m_player);

    if ((p_input & 1) && (g_unk0x010dbf50 & 4)) {
        OpenPaintShop();
    } else {
        OpenGarage();
    }
}

// FUNCTION: RCRACERS 0x004326f0
void __fastcall PreviousGaragePlayer()
{
    g_profile.Save(g_unk0x010dac60.m_player);

    if (g_unk0x010dac60.m_player > 1) {
        g_unk0x010dac60.m_player--;
        OpenGarage();
    } else {
        g_unk0x010dac60.GoBack(3);
    }
}

// FUNCTION: RCRACERS 0x00432730
void __fastcall OpenPaintShop()
{
    const char* page = 0;

    switch (g_profile.m_car) {
    case 1:
        page = "paint_buggie.tbi";
        break;
    case 2:
        page = "paint_stadium.tbi";
        break;
    case 3:
        page = "paint_monster.tbi";
        break;
    case 4:
        page = "paint_baja.tbi";
        break;
    }

    if (!page) {
        Assert(SOURCE_FILE, 402, "", 1);
    }

    OpenMenu(page, OnPaintShop, (MenuSetup) SetupPaintShop, &g_unk0x0046ff80);
}

// FUNCTION: RCRACERS 0x004327b0
void __fastcall SetupPaintShop(TBInterface* p_page)
{
    g_garageFont = LoadFont("paint.tbf");
    SetHandlers(0xa99, DrawPaintTitle, 0, OnPaintShop);
    g_paintPage = (void*) p_page->m_unk0x04;
    g_paintState = 0;
    g_profile.Load(g_unk0x010dac60.m_player);
    PaintCar(g_profile.m_colors[g_profile.m_car - 1], 0);
    ShowButton(0xa93, 0);
    ShowButton(0xa92, 0);
    ShowButton(0xa91, 0);
    ShowButton(0xa94, 0);
    ShowButton(0xa95, 0);
    ShowButton(0xa96, 0);
    SetControlFlags(0x201, 0xa97, 0);
    SetHandlers(0xa97, 0, OnPaintAnimation, OnPaintShop);

    if (g_unk0x010dac60.m_player < g_unk0x010dac60.m_players) {
        SetControlFlags(0xc, 0xa8f, 0);
    } else {
        SetControlFlags(0xc, 0xa98, 0);
    }
    SetControlFlags(0xc, 0xa8d, 0);
    SetControlFlags(0xc, 0xa8e, 0);
    SetHandlers(0xa9a, 0, OnPaintArea, OnPaintShop);
}

// p_color from 1, a double click takes it
// FUNCTION: RCRACERS 0x004328e0
void __fastcall PaintCar(int p_color, int p_input)
{
    SetButtonFrame(0xa9a, p_color - 1);
    UpdateMenu(g_paintPage);
    g_profile.m_colors[g_profile.m_car - 1] = p_color;

    if ((p_input & 1) && (g_unk0x010dbf50 & 4)) {
        CloseGarage();
        NextGaragePlayer();
    }
}

// FUNCTION: RCRACERS 0x00432930
void __fastcall NextGaragePlayer()
{
    g_profile.Save(g_unk0x010dac60.m_player);

    if (g_unk0x010dac60.m_player + 1 <= g_unk0x010dac60.m_players) {
        g_unk0x010dac60.m_player++;
        OpenGarage();
    } else {
        g_unk0x010dac60.GoOn(3);
    }
}

// the car rolls in frame by frame and out again, state 2 goes back to the garage
// FUNCTION: RCRACERS 0x00432970
int __fastcall OnPaintAnimation(TBIButton* p_button, int p_event)
{
    switch (g_paintState) {
    case 2:
    case 3:
        if (p_button->m_frame > p_button->m_firstFrame) {
            p_button->m_frame--;
            p_button->m_redraw++;
        } else {
            CloseGarage();
            g_profile.Save(g_unk0x010dac60.m_player);

            switch (g_paintState) {
            case 2:
                OpenGarage();
                break;
            }
        }
        break;
    case 0:
        if (p_button->m_frame < p_button->m_frameCount - 1 + p_button->m_firstFrame) {
            p_button->m_frame++;
            p_button->m_redraw++;
        } else {
            ShowButton(0xa93, 1);
            ShowButton(0xa92, 1);
            ShowButton(0xa91, 1);
            ShowButton(0xa94, 1);
            ShowButton(0xa95, 1);
            ShowButton(0xa96, 1);
            g_paintState = 1;
        }
        break;
    }

    return p_event;
}

// FUNCTION: RCRACERS 0x00432a50
int __fastcall OnPaintArea(TBIButton* p_button, int p_event)
{
    if (g_paintState == 1 && (p_event & 1) && (g_unk0x010dbf50 & 6) && g_mouseX >= 0xe2 && g_mouseX < 0x228 &&
        g_mouseY >= 0 && g_mouseY < 0x110) {
        p_event |= 0x300;
    }

    return p_event;
}
