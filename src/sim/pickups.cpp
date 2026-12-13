// the pickups of a race
#define PICKUPS_ADD

#include "chaos/graph/bitmap.h"
#include "chaos/misc/frameclock.h"
#include "chaos/misc/random.h"
#include "sim/grid.h"
#include "sim/pickups.h"
#include "sim/weapons.h"
#include "sim/race.h"
#include "sim/track.h"
#include "sim/view.h"
#include "sim/vmodel.h"

#include <math.h>
#include <stdio.h>

extern FrameClock g_raceClock;
extern int g_powerUps; // 0x10da968
int FindTrackColor(int p_color); // 0x410200

// GLOBAL: RCRACERS 0x00469818
const char* g_pickupNames[8] = {0, "TURBO", "ROCKET", "BOMB", "OIL", "BUBBLE", "MONEY", "OCTOPUS"};

// GLOBAL: RCRACERS 0x00469838
PickupType g_pickupTypes[8] = {
    {0, 0, 0},          {0xffff, 300, 0},   {0xffff00, 300, 0}, {0xffffff, 300, 0},
    {0xffff00, 300, 0}, {0xff00, 300, 0},   {0xff00, 300, 0},   {0xffffff, 300, 0},
};

// GLOBAL: RCRACERS 0x010d2bd0
Pickups g_pickups;

// SYNTHETIC: RCRACERS 0x00416620
// $E3

// SYNTHETIC: RCRACERS 0x00416630
// $E2

// FUNCTION: RCRACERS 0x00416640
void Pickups::Load()
{
    for (int i = 1; i < 8; i++) {
        char name[260];
        sprintf(name, "%sI.bmx", g_pickupNames[i]);
        g_pickupTypes[i].m_icon = (BitmapSet*) g_track.LoadFile(-1, name, 0);
    }

    Clear();
    m_frame = 0;
    m_nextFrame = 0;
    g_weapons.Init();
}

// FUNCTION: RCRACERS 0x004166c0
void Pickups::Release()
{
    PickupType* type = &g_pickupTypes[1];

    for (int i = 1; i < 8; i++, type++) {
        type->m_icon = 0;
    }

    Clear();
    g_weapons.Release();
}

// FUNCTION: RCRACERS 0x004166f0
void Pickups::Clear()
{
    for (int i = 0; i < 20; i++) {
        m_pickups[i].m_type = 0;
    }
}

// FUNCTION: RCRACERS 0x00416710
bool Pickups::Add(const Vector3* p_position, int p_type)
{
    if (p_type > 0 && p_type < 8 && g_powerUps) {
        Pickup* pickup = m_pickups;

        for (int i = 0; i < 20; i++, pickup++) {
            if (!pickup->m_type) {
                pickup->m_type = p_type;
                (Coord&) pickup->m_position = *p_position;
                pickup->m_position.z = g_track.m_grid->GetHeight(*p_position) + 1.0f;
                pickup->m_time = 0;
                pickup->m_model = g_models.Add(g_pickupNames[p_type], &pickup->m_position);
                pickup->m_model->m_ownPart = pickup->m_model->m_model->FindPart("ring");
                pickup->m_model->m_partColor = FindTrackColor(g_pickupTypes[p_type].m_color);
                return true;
            }
        }
    }

    return false;
}

// FUNCTION: RCRACERS 0x004167c0
void Pickups::Update()
{
    if (g_raceClock.m_frames >= m_nextFrame) {
        m_frame++;
        m_nextFrame = g_raceClock.m_frames + 10;
    }

    Pickup* pickup = m_pickups;

    for (int i = 0; i < 20; i++, pickup++) {
        if (pickup->m_type) {
            if (pickup->m_time > 0 && !--pickup->m_time) {
                StartSoundAt((g_random.Step() & 1) ? 0xbc7 : 0xbc8, pickup->m_position, 0);
            }

            pickup->m_model->m_rotation.z += 0.034906585f;
            Vector3& rotation = pickup->m_model->m_partRotation;
            rotation.x += 0.1308997f;
            rotation.y += 0.1308997f;
            rotation.z += 0.1308997f;
            pickup->m_model->m_frame = m_frame;

            if (pickup->m_time) {
                pickup->m_model->m_flags |= 2;
            } else {
                pickup->m_model->m_flags &= ~2;
            }
        }
    }

    g_weapons.Update();
}

// FUNCTION: RCRACERS 0x004168b0
void PickupSlot::Init(int p_vehicle)
{
    m_type = 0;
    m_vehicle = p_vehicle;
}

// FUNCTION: RCRACERS 0x004168c0
Bitmap* PickupSlot::GetIcon()
{
    if (m_type && g_pickupTypes[m_type].m_icon) {
        BitmapSet* icon = g_pickupTypes[m_type].m_icon;
        return icon->GetFrame(g_pickups.m_frame % (unsigned int) icon->m_count);
    }

    return 0;
}

// FUNCTION: RCRACERS 0x004168f0
int PickupSlot::GetType()
{
    return m_type;
}

// FUNCTION: RCRACERS 0x00416900
int PickupSlot::GetCount()
{
    if (m_type) {
        return m_count;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x00416910
void PickupSlot::Use(bool p_fire)
{
    if (p_fire && m_type) {
        if (m_cooldown > 0) {
            m_cooldown--;
        }

        Vehicle* vehicle = &g_vehicles.m_vehicles[m_vehicle];

        if (!m_cooldown && !(m_type == 5 && (vehicle->m_unk0x134 & 0x20) == 0x20) &&
            !(m_type == 1 && (vehicle->m_unk0xc4 & 1) == 1)) {
            g_weapons.Use(m_vehicle, m_type);

            if (--m_count <= 0) {
                m_type = 0;
            } else {
                m_cooldown = 15;
            }
        }
    }
}

inline float Distance(const Vector3& p_from, const Vector3& p_to)
{
    float z = p_to.z - p_from.z;
    float y = p_to.y - p_from.y;
    float x = p_to.x - p_from.x;

    return (float) sqrt(x * x + y * y + z * z);
}

// FUNCTION: RCRACERS 0x004169a0
void PickupSlot::Collect(const Vector3* p_position)
{
    Pickup* pickup = g_pickups.m_pickups;

    for (int i = 0; i < 20; i++, pickup++) {
        if (pickup->m_type && !pickup->m_time) {
            if (Distance(*p_position, pickup->m_position) < 4.0f) {
                if (m_type && pickup->m_type == m_type) {
                    if (++m_count > 3) {
                        m_count = 3;
                        return;
                    }
                } else {
                    // Set, built into the function
                    Fill(pickup->m_type);
                }

                pickup->m_time = g_pickupTypes[pickup->m_type].m_duration;

                if (pickup->m_time) {
                    pickup->m_model->m_flags |= 2;
                }

                if ((g_views.m_views[m_vehicle].m_flags & 2) != 2 && pickup->m_type != 6) {
                    StartSound((g_random.Step() & 1) ? 0xbc5 : 0xbc6, 0);
                }

                return;
            }
        }
    }
}

// FUNCTION: RCRACERS 0x00416aa0
void PickupSlot::Set(int p_type)
{
    m_count = 1;
    m_type = p_type;
    m_cooldown = 0;
}
