// the pickups of a race
#include "sim/pickups.h"
#include "sim/race.h"
#include "sim/track.h"

#include <stdio.h>

// GLOBAL: RCRACERS 0x00469818
const char* g_pickupNames[8] = {0, "TURBO", "ROCKET", "BOMB", "OIL", "BUBBLE", "MONEY", "OCTOPUS"};

// GLOBAL: RCRACERS 0x00469838
PickupType g_pickupTypes[8] = {
    {0, 0, 0},          {0xffff, 300, 0},   {0xffff00, 300, 0}, {0xffffff, 300, 0},
    {0xffff00, 300, 0}, {0xff00, 300, 0},   {0xff00, 300, 0},   {0xffffff, 300, 0},
};

// FUNCTION: RCRACERS 0x00416640
void Pickups::Load()
{
    for (int i = 1; i < 8; i++) {
        char name[260];
        sprintf(name, "%sI.bmx", g_pickupNames[i]);
        g_pickupTypes[i].m_icon = (BitmapSet*) g_track.LoadFile(-1, name, 0);
    }

    Clear();
    m_unk0x1e0 = 0;
    m_unk0x1e4 = 0;
    g_unk0x010d2ea8.Unk0x0041aa40();
}

// FUNCTION: RCRACERS 0x004166c0
void Pickups::Release()
{
    PickupType* type = &g_pickupTypes[1];

    for (int i = 1; i < 8; i++, type++) {
        type->m_icon = 0;
    }

    Clear();
    g_unk0x010d2ea8.Unk0x0041ab40();
}
