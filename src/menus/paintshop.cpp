// the painting screen: its title and its menu handler, the original is menus/vehicle_select.cpp
#include "menus/screens.h"

#include "sim/players.h"

#include <stdio.h>
#include <windows.h>

extern int g_profileNumber;  // 0x10dac64
extern int g_paintState;     // 0x10dade4
extern TBFont* g_garageFont; // 0x10dadf8

const char* __fastcall GetVehicleName(int p_car);   // 0x4321d0
void __fastcall CloseGarage();                      // 0x4326a0
void __fastcall PaintCar(int p_color, int p_input); // 0x4328e0
void __fastcall NextGaragePlayer();                 // 0x432930

// FUNCTION: RCRACERS 0x00432aa0
void __fastcall DrawPaintTitle(TBIButton* p_control)
{
    p_control->Draw();

    char text[80];
    sprintf(text, "%s, LACKIEREN  SIE  IHREN  %s", g_profile.m_name, GetVehicleName(g_profile.m_car));
    int x = (p_control->m_width - g_garageFont->GetWidth(text, -1, 1)) / 2 + p_control->m_x;
    int y = (p_control->m_height - g_garageFont->GetHeight(text, -1)) / 2 + p_control->m_y;
    DrawStyledText(g_garageFont, text, x, y + 2, g_profileNumber);
}

// FUNCTION: RCRACERS 0x00432b40
int __fastcall OnPaintShop(int p_id, int p_value)
{
    switch (p_id) {
    case 0xa92:
        PaintCar(2, p_value);
        break;
    case 0xa91:
        PaintCar(3, p_value);
        break;
    case 0xa93:
        PaintCar(1, p_value);
        break;
    case -1:
    case 0xa90:
    case 0xa9a:
        g_paintState = 2;
        break;
    case 0xa8f:
    case 0xa98:
        CloseGarage();
        NextGaragePlayer();
        break;
    case 0xa94:
        PaintCar(4, p_value);
        break;
    case 0xa95:
        PaintCar(5, p_value);
        break;
    case 0xa96:
        PaintCar(6, p_value);
        break;
    }

    return p_value;
}
