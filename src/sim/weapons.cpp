#include "chaos/common.h"
#include "chaos/graph/bitmap.h"
#include "chaos/graph/surface.h"
#include "chaos/misc/frameclock.h"
#include "chaos/misc/random.h"
#include "sim/grid.h"
#include "sim/pickups.h"
#include "sim/race.h"
#include "sim/scriptmath.h"
#include "sim/track.h"
#include "sim/view.h"
#include "sim/vmodel.h"
#include "sim/weapons.h"

#include <math.h>
#include <stdio.h>

#define PI 3.14159265358979323846
#define DEGREE 0.017453292519943295
#define TWO_PI 6.2831854f

extern FrameClock g_raceClock;

// GLOBAL: RCRACERS 0x010d2ea8
WeaponList g_weapons;

// SYNTHETIC: RCRACERS 0x00418e60
// $E3

// SYNTHETIC: RCRACERS 0x00418e70
// $E2

// GLOBAL: RCRACERS 0x010d2e68
Billboard g_sparks;

// GLOBAL: RCRACERS 0x010d2e74
BitmapSet* g_targetBitmaps;

// shades of green for the bubble and the arcs of the octopus
// GLOBAL: RCRACERS 0x010d2e78
int g_weaponColors[7];

// GLOBAL: RCRACERS 0x010d2e98
Billboard g_redSparks;

// GLOBAL: RCRACERS 0x010d4868
unsigned int g_targetFrame;

// the warning that runs while a vehicle is caught
// GLOBAL: RCRACERS 0x010d486c
int g_trapSound;

// GLOBAL: RCRACERS 0x00462e24
const int g_oilSounds[3] = {0xcf9, 0xcfa, 0xcfb};

// GLOBAL: RCRACERS 0x00462e30
const int g_trapSounds[6] = {0xbd3, 0xbd4, 0xbd5, 0xbd6, 0xbd7, 0xbd8};

// GLOBAL: RCRACERS 0x00469200
SoundParams g_defaultSound = {1, 100, 0, 100};

// GLOBAL: RCRACERS 0x00462dfc
const int g_explosionSounds[10] = {0xcf5, 0xcf6, 0xcf7, 0xcf8, 0xcf9, 0xcfa, 0xcfb, 0xcfc, 0xcf4, 0xcf3};

// heavier or lighter gravity, a setting of the race
inline float ScaleGravity(float p_gravity)
{
    if ((g_cheats.m_flags & 0x200) == 0x200) {
        p_gravity *= 0.5f;
    }

    if ((g_cheats.m_flags & 0x400) == 0x400) {
        p_gravity = p_gravity + p_gravity;
    }

    return p_gravity;
}

inline float Distance2d(const Vector3& p_from, const Vector3& p_to)
{
    float y = p_to.y - p_from.y;
    float x = p_to.x - p_from.x;

    return (float) sqrt(x * x + y * y);
}

inline float Distance2d(const Vector3& p_from, const Vector2& p_to)
{
    float y = p_to.y - p_from.y;
    float x = p_to.x - p_from.x;

    return (float) sqrt(x * x + y * y);
}

inline float Gravity()
{
    return ScaleGravity(-g_route.m_unk0x10f0);
}

// FUNCTION: RCRACERS 0x00418ec0
void Weapon::Drop()
{
    char name[260];
    sprintf(name, "%sX", g_pickupNames[m_type]);
    m_model->Load(name, 0, 0);

    Vector3& rotation = m_model->m_rotation;
    rotation.z = rotation.y = rotation.x = 0.0f;
    m_timer = -1;
    m_state = 1;

    Vehicle* vehicle = &g_vehicles.m_vehicles[m_vehicle];
    m_position = *vehicle->GetDirection();
    m_position *= -g_carTypes[vehicle->m_type].m_length;
    m_position += vehicle->m_position;

    if (g_views.m_views[m_vehicle].IsHuman()) {
        StartSound(0xbcb, 0);
    } else {
        StartSoundAt(0xbcb, m_position, 0);
    }

    m_velocity = *vehicle->GetDirection();
    m_velocity *= g_route.m_frameTime * -0.1f;

    m_velocity.z = g_route.m_frameTime * Gravity() * 0.2f;

    int part = m_model->m_model->FindPart("fuse");

    if (part) {
        m_model->m_transparentParts = 1 << part;
        m_model->m_stippleParts = 0;
    } else {
        m_model->m_transparentParts = 0;
        m_model->m_stippleParts = 0;
    }
}

// the ground position of a point
inline Vector2 Flat(const Vector3& p_vector)
{
    Vector2 result;
    result.x = p_vector.x;
    result.y = p_vector.y;
    return result;
}

// FUNCTION: RCRACERS 0x00419080
void Weapon::UpdateDrop()
{
    if (m_state < 5) {
        Vehicle* own = &g_vehicles.m_vehicles[m_vehicle];

        for (unsigned int i = 0; i < g_views.m_count; i++) {
            Vehicle* vehicle = &g_vehicles.m_vehicles[i];

            if (vehicle != own && Distance(vehicle->m_position, m_position) < 5.0f) {
                m_state = 4;
                m_timer = 1;
            }
        }
    }

    switch (m_state) {
    case 1:
    case 2:
    case 3: {
        float gravity = ScaleGravity(g_route.m_gravity);

        m_velocity.z += m_velocity.z > 0.0f ? gravity * 0.75f : gravity;

        Vector2 old = Flat(m_position);
        Add(m_position, m_velocity);

        int index = g_track.m_grid->GetIndex(m_position);
        int surface = g_track.m_grid->m_types[index];

        if (surface < 0x100 && !g_route.m_surfaces[surface]) {
            m_position.x = old.x;
            m_position.y = old.y;
        }

        float ground = g_track.m_grid->GetHeight(m_position);

        if (m_position.z < ground) {
            if (++m_state == 4) {
                m_timer = g_random.Step() % 60 + 300;
            }

            m_velocity.z *= -0.5f;
            m_position.z = ground;
            float y = m_velocity.y;
            float x = m_velocity.x;

            float speed = (float) sqrt(m_velocity.x * m_velocity.x + m_velocity.y * m_velocity.y) * 0.5f;
            float angle = (float) (g_random.Step() % 360 * DEGREE + (float) atan2(y, x));
            m_velocity.x = (float) cos(angle) * speed;
            m_velocity.y = (float) sin(angle) * speed;
        }

        // the casts pick the memberwise copy of Coord, a plain assignment schedules differently
        (Coord&) m_model->m_position = (const Vector3&) m_position;
        m_model->m_rotation.z += 0.034906585f;

        if (g_raceClock.m_flags & 0x10) {
            m_model->m_frame++;
        }

        break;
    }
    case 4:
        if (g_raceClock.m_flags & 0x10) {
            m_model->m_frame++;
        }

        if (m_timer == 1) {
            m_model->Load("boomX", "boomX", "boomX_");
            m_model->m_transparentParts = -1;
            m_model->m_stippleParts = -1;
            m_model->m_rotation.z = 0.0f;
            m_model->m_frame = 0;
            m_timer = -1;
            m_state = 5;
            Explode(0xbcc, m_vehicle, m_position);
        }

        break;
    case 5:
        if (g_raceClock.m_flags & 0x10) {
            m_model->m_frame++;
        }

        if (!m_model->m_texture || m_model->m_frame == m_model->m_texture->m_count) {
            m_model->Clear();
            m_timer = 1;
        }

        break;
    }
}



// Distance() with a named result, Explode only matches this way
inline float Distance3d(const Vector3& p_from, const Vector3& p_to)
{
    float z = p_to.z - p_from.z;
    float y = p_to.y - p_from.y;
    float x = p_to.x - p_from.x;
    float result = (float) sqrt(x * x + y * y + z * z);

    return result;
}

// FUNCTION: RCRACERS 0x004193a0
void Explode(int p_sound, int p_vehicle, const Vector3& p_position)
{
    View* view = &g_views.m_views[p_vehicle];

    if (view->IsHuman()) {
        StartSound(0xbca, 0);
    } else {
        StartSoundAt(0xbca, p_position, 0);
    }

    View* other = g_views.m_views;
    float nearest = 100.0f;
    Vehicle* vehicle = g_vehicles.m_vehicles;

    for (unsigned int i = 0; i < g_views.m_count; i++, other++, vehicle++) {
        if ((vehicle->m_unk0x134 & 0x20) != 0x20) {
            float distance = Distance3d(vehicle->m_position, p_position);

            if (other != view && distance < nearest) {
                nearest = distance;
            }

            if (distance < 15.0f) {
                float force = 1.0f;

                if (distance > 5.0f) {
                    force -= (distance - 5.0f) * 0.1f;
                }

                if ((vehicle->GetData()->m_flags & 2) == 2) {
                    force *= vehicle->m_unk0x0c == 0 ? g_route.m_easyComputerExplosionMult : g_route.m_computerExplosionMult;
                    vehicle->m_unk0x464 = 120;
                    vehicle->m_unk0x470 = 0;
                    vehicle->m_unk0x474 = 0;
                }

                force = g_route.m_frameTime * force * 60.0f;
                vehicle->SetValue(0x139, (int) (force * (Gravity() * 5.0f)));

                vehicle->m_spin.x += (float) (g_random.Range(-10, 10) * DEGREE) * force;
                vehicle->m_spin.y += (float) (g_random.Range(-10, 10) * DEGREE) * force;
                vehicle->m_spin.z += (float) (g_random.Range(-10, 10) * DEGREE) * force;
            }
        }
    }

    if (nearest < 15.0f && view->IsHuman()) {
        unsigned int count = p_sound == 0xbca ? 10 : 8;
        StartSound(g_explosionSounds[g_random.Step() % count], 0);
    }
}

// FUNCTION: RCRACERS 0x00419650
void Weapon::StartTurbo()
{
    m_model->Load("turboX", "turbo1X", "turbo2X");
    m_model->m_transparentParts = -1;
    m_model->m_stippleParts = -1;
    m_model->m_rotation.z = 0.0f;
    m_model->m_frame = 0;

    Vehicle& vehicle = g_vehicles.m_vehicles[m_vehicle];
    m_position = *vehicle.GetDirection();
    m_position *= g_carTypes[vehicle.m_type].m_length * -0.5f;
    m_position += vehicle.m_position;
    (Coord&) m_model->m_position = (const Vector3&) m_position;
    m_state = 1;
    m_timer = -1;

    if (g_views.m_views[m_vehicle].IsHuman()) {
        StartSound(0xbcd, 0);

        unsigned int roll = g_random.Step() % 100;

        if (roll < 10) {
            StartSound(0xcfe, 0);
        }
    }

    vehicle.m_unk0xc4 |= 1;
}

// FUNCTION: RCRACERS 0x00419790
void Weapon::UpdateTurbo()
{
    if (m_state == 1) {
        if (g_raceClock.m_flags & 4) {
            m_model->m_frame++;

            if (!m_model->m_texture || m_model->m_frame == m_model->m_texture->m_count) {
                m_model->Clear();
                m_timer = -1;
                m_state = 2;
            }
        }
    } else if (m_state == 2) {
        Vehicle& vehicle = g_vehicles.m_vehicles[m_vehicle];
        vehicle.m_unk0xc4 &= ~1;
        m_timer = 1;
        m_state = 3;
    }
}

// FUNCTION: RCRACERS 0x00419820
void Weapon::FireRocket()
{
    char name[260];
    sprintf(name, "%sX", g_pickupNames[m_type]);
    m_model->Load(name, 0, 0);
    m_timer = 600;
    m_state = 1;
    Vehicle& vehicle = g_vehicles.m_vehicles[m_vehicle];
    m_model->m_frame = 0;
    m_position = *vehicle.GetDirection();
    Set(m_model->m_rotation, 0.0f, 0.0f, -(float) atan2(m_position.y, m_position.x));
    m_position *= g_carTypes[vehicle.m_type].m_length;
    m_position += vehicle.m_position;
    StartSoundAt(0xbc9, m_position, 0);
    m_waypoint = vehicle.m_waypoint;

    int part = m_model->m_model->FindPart("fuse");

    if (part) {
        m_model->m_transparentParts = 1 << part;
    } else {
        m_model->m_transparentParts = 0;
    }

    m_model->m_stippleParts = 0;
    void* bitmap = g_track.LoadFile(-1, "rocket2x.bmx", 0);
    m_trail.Start(bitmap, 1.0f);
}

inline void CopyGround(Vector2& p_to, const Vector3& p_from)
{
    p_to.x = p_from.x;
    p_to.y = p_from.y;
}

inline void SubtractGround(Vector2& p_to, const Vector3& p_from)
{
    p_to.x -= p_from.x;
    p_to.y -= p_from.y;
}

// FUNCTION: RCRACERS 0x00419970
void Weapon::UpdateRocket()
{
    m_target = 0;

    Vehicle* own = &g_vehicles.m_vehicles[m_vehicle];
    Vehicle* vehicle = g_vehicles.m_vehicles;

    for (unsigned int i = 0; i < g_views.m_count; i++, vehicle++) {

        if (vehicle != own && (vehicle->m_unk0x134 & 0x20) != 0x20) {
            if (!m_target || vehicle->m_rank < m_target->m_rank) {
                m_target = vehicle;
            }
        }
    }

    if (!m_target) {
        m_target = own;
    }

    switch (m_state) {
    case 2:
        if (g_raceClock.m_flags & 0x10) {
            m_model->m_frame++;
        }

        if (!m_model->m_texture || m_model->m_frame == m_model->m_texture->m_count) {
            m_model->Clear();
            m_timer = 1;
        }

        break;
    case 1: {
        if (g_raceClock.m_flags & 0x10) {
            m_model->m_frame++;
        }

        int surface = g_track.m_grid->GetType(m_position);
        int point = g_route.m_points[m_waypoint];

        if (surface == point) {
            m_waypoint++;

            if (m_waypoint >= g_route.m_count) {
                m_waypoint = g_route.m_loop;
                point = g_route.m_points[m_waypoint];
            }
        }

        Vector2 goal;
        CopyGround(goal, g_track.m_model->GetPart(point)->m_pivot);

        if (Distance2d(m_position, m_target->m_position) < Distance2d(m_position, goal)) {
            CopyGround(goal, m_target->m_position);
        }

        Vector3& turned = m_model->m_rotation;
        float& rotation = turned.z;
        SubtractGround(goal, m_position);
        float angle = -(float) atan2(goal.y, goal.x) - rotation;

        while (angle > PI) {
            angle -= TWO_PI;
        }

        while (angle < -PI) {
            angle += TWO_PI;
        }

        rotation = angle * g_route.m_frameTime * 6.0f + rotation;

        float speed = g_route.m_frameTime * 90.0f;
        m_velocity.x = (float) cos(-rotation) * speed;
        m_velocity.y = (float) sin(-rotation) * speed;
        m_velocity.z = 0.0f;
        float x = m_velocity.x;
        m_position.x = x + m_position.x;
        float y = m_velocity.y;
        m_position.y = y + m_position.y;

        float height = g_track.m_grid->GetHeight(m_position);
        height = height + 1.0f - m_position.z;

        if (m_timer != 1 && height <= 5.0f && (surface >= 0x100 || g_route.m_surfaces[surface])
            && Distance2d(m_position, m_target->m_position) >= 5.0f) {
            height += 4.0f;
            height = height >= 5.0f ? 5.0f : (height > -0.25f ? height : -0.25f);
            m_position.z += height;

            if (g_raceClock.m_flags & 4) {
                ModelPart* body = m_model->m_model->GetPart(0);
                float length = (float) sqrt(body->m_min.x * body->m_min.x + body->m_min.y * body->m_min.y);
                float heading = -rotation;

                Vector3 from;
                Set(from, m_position.x - (float) cos(heading) * length, m_position.y - (float) sin(heading) * length, m_position.z);
                m_trail.Add(&from, &m_velocity, 1);
            }
        } else {
            m_trail.Start(0, 0.0f);
            m_timer = -1;
            m_state = 2;
            m_target = 0;
            m_model->Load("boomX", "boomX", "boomX_");
            m_model->m_transparentParts = -1;
            m_model->m_stippleParts = -1;
            m_model->m_rotation.z = 0.0f;
            m_model->m_frame = 0;
            Explode(0xbca, m_vehicle, m_position);
        }

        (Coord&) m_model->m_position = (const Vector3&) m_position;
        break;
    }
    }
}

// FUNCTION: RCRACERS 0x00419d60
void Weapon::DrawRocket()
{
    m_trail.Draw();

    if (m_target && g_targetBitmaps) {
        g_targetFrame = (g_targetFrame + 1) % g_targetBitmaps->m_count;

        const Vector3& at = m_target->m_position;
        Vector3 position;
        position.x = at.x;
        position.y = at.y;
        position.z = at.z + 0.5f;

        Billboard marker;
        marker.Set(g_targetBitmaps, 5.0f);
        marker.m_frame = g_targetFrame;
        marker.Draw(position, 1);
    }
}

// FUNCTION: RCRACERS 0x00419df0
void Weapon::StartBubble()
{
    m_model->m_transparentParts = 0;
    m_model->m_stippleParts = 0;
    m_model->m_rotation.z = 0.0f;
    m_model->m_frame = 0;
    m_model->m_ownPart = 2;

    Vector3& turn = m_model->m_partRotation;
    turn.z = turn.y = turn.x = 0.0f;
    m_model->m_poseFrame = 0;
    m_model->m_color = g_weaponColors[0];
    m_model->m_partColor = g_weaponColors[0];

    Vehicle* vehicle = &g_vehicles.m_vehicles[m_vehicle];
    m_position = vehicle->m_position;
    (Coord&) m_model->m_position = (const Vector3&) m_position;
    m_state = 0;
    m_unk0x0c = 0;
    m_timer = 600;
    vehicle->m_unk0x134 |= 0x20;

    if (g_views.m_views[m_vehicle].IsHuman()) {
        m_sound = 0xbce;
        StartSound(0xbce, &g_defaultSound);
    } else {
        m_sound = 0;
    }
}

// FUNCTION: RCRACERS 0x00419ee0
void Weapon::UpdateBubble()
{
    if (m_state < 4) {
        Vehicle* vehicle = &g_vehicles.m_vehicles[m_vehicle];

        if (m_timer == 1) {
            m_model->Clear();
            vehicle->m_unk0x134 &= ~0x20;

            if (m_sound) {
                StopSound(m_sound);
            }

            m_state = 4;
        }
    }
}

// FUNCTION: RCRACERS 0x00419f40
void Weapon::StartOil()
{
    m_state = 1;
    m_timer = 60;

    Vehicle* vehicle = &g_vehicles.m_vehicles[m_vehicle];
    m_position = *vehicle->GetDirection();
    m_position *= g_carTypes[vehicle->m_type].m_length * -0.5f;
    Add(m_position, vehicle->m_position);
    m_position.z = g_track.m_grid->GetHeight(m_position) + 0.1f;
    (Coord&) m_model->m_position = (const Vector3&) m_position;

    Vector3& rotation = m_model->m_rotation;
    rotation.z = rotation.y = rotation.x = 0.0f;
    m_model->m_transparentParts = 0;
    m_model->m_stippleParts = 0;
    m_state = 2;
    m_timer = -1;
}

// FUNCTION: RCRACERS 0x0041a030
void Weapon::UpdateOil()
{
    switch (m_state) {
    case 1: {
        if (m_timer == 1) {
            m_state = 2;
            m_timer = -1;
            return;
        }

        float gravity = ScaleGravity(g_route.m_gravity);

        m_velocity.z += m_velocity.z > 0.0f ? gravity * 0.75f : gravity;

        Vector2 old = Flat(m_position);
        Add(m_position, m_velocity);

        int index = g_track.m_grid->GetIndex(m_position);
        int surface;

        if ((unsigned char) g_track.m_grid->IsOutside(m_position)
            || ((surface = g_track.m_grid->m_types[index]) < 0x100 && !g_route.m_surfaces[surface])) {
            m_position.x = old.x;
            m_position.y = old.y;
        }

        float ground = g_track.m_grid->GetHeight(m_position);

        if (m_position.z < ground) {
            m_state = 2;
            m_timer = -1;
            m_position.z = ground + 0.1f;
        } else {
            Vehicle* own = &g_vehicles.m_vehicles[m_vehicle];

            for (unsigned int i = 0; i < g_views.m_count; i++) {
                Vehicle* vehicle = &g_vehicles.m_vehicles[i];

                if (vehicle != own && Distance3d(vehicle->m_position, m_position) < 5.0f) {
                    m_state = 2;
                    m_timer = -1;
                    m_position.z = ground + 0.1f;
                }
            }
        }

        (Coord&) m_model->m_position = (const Vector3&) m_position;
        m_model->m_rotation.z += 0.034906585f;

        if (g_raceClock.m_flags & 0x10) {
            m_model->m_poseFrame++;
            m_model->m_poseFrame++;

            if (m_model->m_poseFrame > m_model->m_model->GetFrameCount(1)) {
                m_model->m_poseFrame = 1;
            }
        }

        break;
    }
    case 2:
        m_model->Clear();
        m_model->Load("splashX", 0, 0);
        m_model->m_transparentParts = -1;
        m_model->m_frame = 0;
        m_state = 3;
        m_timer = -1;

        if (g_views.m_views[m_vehicle].IsHuman()) {
            StartSound(0xbd1, 0);
        }

        break;
    case 3:
        if (g_raceClock.m_flags & 4) {
            m_model->m_frame++;

            if (m_model->m_frame == 20) {
                m_state = 4;
                m_timer = 180;
            }
        }

        break;
    case 4:
        if (m_timer == 1) {
            m_state = 5;
            m_timer = -1;
        }

        break;
    case 5:
        if (g_raceClock.m_flags & 4) {
            m_model->m_frame++;

            if (m_model->m_frame >= m_model->m_texture->m_count) {
                m_model->Clear();
                m_state = 6;
                m_timer = 1;
            }
        }

        break;
    }
}

// FUNCTION: RCRACERS 0x0041a360
void Weapon::DrawOil()
{
    if (m_state >= 3) {
        View* view = g_views.m_views;
        Vehicle* vehicle = g_vehicles.m_vehicles;

        for (unsigned int i = 0; i < g_views.m_count; i++, view++, vehicle++) {
            if (view->m_vehicle != m_vehicle && Distance3d(vehicle->m_position, m_position) < 7.0f) {
                m_target = vehicle;

                if ((vehicle->m_unk0x134 & 0x20) != 0x20) {
                    if (view->IsHuman() && vehicle->m_spinTime <= 0) {
                        StartSound(g_oilSounds[g_random.Step() % 3], 0);
                    }

                    m_target->Spin(90);
                }
            }
        }
    }
}

// FUNCTION: RCRACERS 0x0041a450
void Weapon::StartOctopus()
{
    m_timer = 240;
    m_target = 0;
    m_state = 0;
    m_sound = 0;
}

// FUNCTION: RCRACERS 0x0041a470
void Weapon::UpdateOctopus()
{
    if (!m_state && m_timer == 1) {
        StopSound(m_sound);
        m_state = 1;
    }
}

// FUNCTION: RCRACERS 0x0041a4a0
void Weapon::DrawOctopus()
{
    Vehicle* own = &g_vehicles.m_vehicles[m_vehicle];
    LinePoint points[5];
    const Vector3& start = own->m_position;
    g_track.m_camera.ProjectPoint(start, &points[0]);

    int caught = 0;

    View* view = g_views.m_views;
    Vehicle* vehicle = g_vehicles.m_vehicles;

    for (unsigned int i = 0; i < g_views.m_count; i++, view++, vehicle++) {
        if (view->m_vehicle != m_vehicle && Distance3d(vehicle->m_position, start) < 25.0f) {
            caught++;
            m_target = vehicle;
            g_track.m_camera.ProjectPoint(vehicle->m_position, &points[4]);

            int arcs = 2;
            float rise = (m_target->m_position.z - own->m_position.z) * (1.0f / 3.0f);

            do {
                unsigned int shade = g_random.Step() & 3;

                if (shade) {
                    int color = g_weaponColors[3 + shade];
                    Coord position;
                    position = start;

                    LinePoint* point = &points[1];

                    for (int k = 4; k > 1; k--, point++) {
                        const Vector3& to = m_target->m_position;
                        Vector2 goal;
                        goal.x = to.x;
                        goal.y = to.y;

                        float x = goal.x - position.x;
                        float y = goal.y - position.y;
                        float squared = x * x;
                        float length = (float) sqrt(squared + y * y) / k;
                        float angle = (float) atan2(y, x);

                        if (g_random.Step() & 1) {
                            angle += 0.3926991f;
                        } else {
                            angle -= 0.3926991f;
                        }

                        position.x = (float) cos(angle) * length + position.x;
                        position.y = (float) sin(angle) * length + position.y;
                        g_track.m_camera.ProjectPoint(position, point);
                        position.z = position.z + rise;
                    }

                    g_screen.m_keepDepth = 1;

                    LinePoint* from = &points[0];

                    for (int s = 1; s < 5; s++) {
                        g_screen.DrawLine(*from, points[s], color);
                        from = &points[s];
                    }

                    g_screen.m_keepDepth = 0;
                }
            } while (--arcs);

            if ((m_target->m_unk0x134 & 0x20) != 0x20) {
                m_target->Shock(15);
            }
        }
    }

    if (!caught) {
        int arcs = 2;

        do {
            unsigned int shade = g_random.Step() & 3;

            if (shade) {
                int color = g_weaponColors[3 + shade];
                float angle = (float) (g_random.Step() % 45 * DEGREE);

                for (int k = 0; k < 5; k++) {
                    Vector3 position;
                    position.x = start.x;
                    position.y = start.y;
                    position.z = start.z;
                    position.x = (float) cos(angle) * 3.0f + position.x;
                    position.y = (float) sin(angle) * 3.0f + position.y;
                    position.z = g_random.Step() % 100 * 0.01f + position.z + 0.2f;
                    g_track.m_camera.ProjectPoint(position, &points[k]);
                    angle += 1.2566371f;
                }

                g_screen.m_keepDepth = 1;
                LinePoint* from = &points[4];

                for (int s = 0; s < 5; s++) {
                    g_screen.DrawLine(*from, points[s], color);
                    from = &points[s];
                }

                g_screen.m_keepDepth = 0;
            }
        } while (--arcs);
    }

    if (!m_state && g_views.m_views[m_vehicle].IsHuman()) {
        int sound = caught ? 0xbd0 : 0xbcf;

        if (sound != m_sound) {
            StopSound(m_sound);
            m_sound = sound;
        }

        SoundParams params = g_defaultSound;
        UpdateSound(m_sound, &params);
    }
}

// FUNCTION: RCRACERS 0x0041a8d0
bool Weapon::Start(int p_vehicle, int p_type)
{
    Stop();
    m_model = g_models.Add(0);

    if (m_model) {
        m_vehicle = p_vehicle;
        m_type = p_type;
        m_state = 0;
        m_trail.Start(0, 0.0f);

        switch (m_type) {
        case 1:
            StartTurbo();
            break;
        case 2:
            FireRocket();
            break;
        case 3:
            Drop();
            break;
        case 5:
            StartBubble();
            break;
        case 4:
            StartOil();
            break;
        case 7:
            StartOctopus();
            break;
        default:
            Stop();
            break;
        }

        return 1;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x0041a9a0
void Weapon::Stop()
{
    m_type = 0;
    m_state = 0;

    if (m_model) {
        g_models.Remove(m_model);
        m_model = 0;
    }

    m_trail.Start(0, 0.0f);
}

// FUNCTION: RCRACERS 0x0041a9e0
void Weapon::Update()
{
    if (m_timer > 0 && !--m_timer) {
        Stop();
        return;
    }

    switch (m_type) {
    case 1:
        UpdateTurbo();
        break;
    case 2:
        UpdateRocket();
        break;
    case 3:
        UpdateDrop();
        break;
    case 5:
        UpdateBubble();
        break;
    case 4:
        UpdateOil();
        break;
    case 7:
        UpdateOctopus();
        break;
    }
}

// FUNCTION: RCRACERS 0x0041aa40
void WeaponList::Init()
{
    g_targetBitmaps = (BitmapSet*) g_track.LoadFile(-1, "target.bmx", 1);
    BitmapSet* sparks = (BitmapSet*) g_track.LoadFile(-1, "spark.bmx", 1);
    g_sparks.Set(sparks, 8.0f);
    BitmapSet* redSparks = (BitmapSet*) g_track.LoadFile(-1, "sparkr.bmx", 1);
    g_redSparks.Set(redSparks, 8.0f);
    g_weaponColors[0] = GetTrackColor(0, 50, 0);
    g_weaponColors[1] = GetTrackColor(0, 100, 0);
    g_weaponColors[2] = GetTrackColor(0, 150, 0);
    g_weaponColors[3] = GetTrackColor(0, 200, 0);
    g_weaponColors[4] = GetTrackColor(200, 200, 200);
    g_weaponColors[5] = GetTrackColor(0, 150, 255);
    g_weaponColors[6] = GetTrackColor(0, 255, 255);
    Clear();
}

// FUNCTION: RCRACERS 0x0041ab40
void WeaponList::Release()
{
    Clear();
}

// FUNCTION: RCRACERS 0x0041ab50
void WeaponList::Clear()
{
    for (int i = 0; i < 16; i++) {
        if (m_weapons[i].m_type) {
            m_weapons[i].Stop();
        }
    }
}

// FUNCTION: RCRACERS 0x0041ab80
bool WeaponList::Use(int p_vehicle, int p_type)
{
    Weapon* weapon = m_weapons;

    for (int i = 0; i < 16; i++, weapon++) {
        if (!weapon->m_type) {
            return weapon->Start(p_vehicle, p_type);
        }
    }

    return 0;
}

// FUNCTION: RCRACERS 0x0041abb0
bool WeaponList::IsUsing(int p_vehicle)
{
    for (int i = 0; i < 16; i++) {
        if (m_weapons[i].m_type && m_weapons[i].m_vehicle == p_vehicle) {
            return 1;
        }
    }

    return 0;
}

// FUNCTION: RCRACERS 0x0041abe0
void WeaponList::Update()
{
    for (int i = 0; i < 16; i++) {
        if (m_weapons[i].m_type) {
            m_weapons[i].Update();
        }
    }

    if (g_raceClock.m_flags & 8) {
        g_sparks.Next();
        g_redSparks.Next();
    }
}

// FUNCTION: RCRACERS 0x0041ac20
void WeaponList::Prepare()
{
    for (int i = 0; i < 16; i++) {
        switch (m_weapons[i].m_type) {
        case 2:
            m_weapons[i].m_trail.Prepare();
            break;
        }
    }
}

// FUNCTION: RCRACERS 0x0041ac50
void WeaponList::Draw()
{
    for (int i = 0; i < 16; i++) {
        switch (m_weapons[i].m_type) {
        case 7:
            m_weapons[i].DrawOctopus();
            break;
        case 4:
            m_weapons[i].DrawOil();
            break;
        case 2:
            m_weapons[i].DrawRocket();
            break;
        }
    }

    unsigned char caught = 0;
    unsigned char skidding = 0;

    View* view = g_views.m_views;
    Vehicle* vehicle = g_vehicles.m_vehicles;

    for (unsigned int j = 0; j < g_views.m_count; j++, view++, vehicle++) {

        if (vehicle->m_bubbleShockTime > 0 || vehicle->m_shockTime > 0) {
            g_sparks.Draw(vehicle->m_position, 1);

            if (view->IsHuman()) {
                caught = 1;
            }
        } else if (vehicle->m_redShockTime > 0) {
            g_redSparks.Draw(vehicle->m_position, 1);

            if (view->IsHuman()) {
                caught = 1;
            }
        } else if (vehicle->m_spinTime > 0 && view->IsHuman()) {
            skidding = 1;
        }
    }

    if (caught && IsSoundIdle(0xbea)) {
        if (IsSoundIdle(g_trapSound)) {
            g_trapSound = g_trapSounds[g_random.Step() % 6];
            StartSound(g_trapSound, 0);
        }
    } else if (g_trapSound) {
        StopSound(g_trapSound);
        g_trapSound = 0;
    }

    if (skidding) {
        if (IsSoundIdle(0xbd2)) {
            StartSound(0xbd2, &g_defaultSound);
        }
    } else if (!IsSoundIdle(0xbd2)) {
        StopSound(0xbd2);
    }
}

// SYNTHETIC: RCRACERS 0x0041ade0
// TrailPoint::TrailPoint
