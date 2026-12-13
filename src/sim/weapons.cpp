#include "chaos/common.h"
#include "chaos/graph/bitmap.h"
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

// GLOBAL: RCRACERS 0x00462dfc
const int g_explosionSounds[10] = {0xcf5, 0xcf6, 0xcf7, 0xcf8, 0xcf9, 0xcfa, 0xcfb, 0xcfc, 0xcf4, 0xcf3};

// heavier or lighter gravity, a setting of the race
inline float ScaleGravity(float p_gravity)
{
    if ((g_vehicles.m_flags & 0x200) == 0x200) {
        p_gravity *= 0.5f;
    }

    if ((g_vehicles.m_flags & 0x400) == 0x400) {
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
    return ScaleGravity(-g_track.m_unk0x2aa8);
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
    m_position *= -g_track.m_carTypes[vehicle->m_type].m_length;
    m_position += vehicle->m_position;

    if (g_views.m_views[m_vehicle].IsHuman()) {
        StartSound(0xbcb, 0);
    } else {
        StartSoundAt(0xbcb, m_position, 0);
    }

    m_velocity = *vehicle->GetDirection();
    m_velocity *= g_track.m_frameTime * -0.1f;

    m_velocity.z = g_track.m_frameTime * Gravity() * 0.2f;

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
        float gravity = ScaleGravity(g_track.m_gravity);

        m_velocity.z += m_velocity.z > 0.0f ? gravity * 0.75f : gravity;

        Vector2 old = Flat(m_position);
        Add(m_position, m_velocity);

        int index = g_track.m_grid->GetIndex(m_position);
        int surface = g_track.m_grid->m_types[index];

        if (surface < 0x100 && !g_track.m_surfaces[surface]) {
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
                    force *= vehicle->m_unk0x0c == 0 ? g_track.m_unk0x2ac8 : g_track.m_unk0x2ac4;
                    vehicle->m_unk0x464 = 120;
                    vehicle->m_unk0x470 = 0;
                    vehicle->m_unk0x474 = 0;
                }

                force = g_track.m_frameTime * force * 60.0f;
                vehicle->Unk0x0041de40(0x139, (int) (force * (Gravity() * 5.0f)));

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
    m_position *= g_track.m_carTypes[vehicle.m_type].m_length * -0.5f;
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
    m_position *= g_track.m_carTypes[vehicle.m_type].m_length;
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
        int point = g_track.m_route.m_points[m_waypoint];

        if (surface == point) {
            m_waypoint++;

            if (m_waypoint >= g_track.m_route.m_count) {
                m_waypoint = g_track.m_route.m_loop;
                point = g_track.m_route.m_points[m_waypoint];
            }
        }

        Vector2 goal = *(Vector2*) &g_track.m_model->GetPart(point)->m_pivot;

        if (Distance2d(m_position, m_target->m_position) < Distance2d(m_position, goal)) {
            goal = *(Vector2*) &m_target->m_position;
        }

        Vector3& turned = m_model->m_rotation;
        float& rotation = turned.z;
        float angle = -(float) atan2(goal.y - m_position.y, goal.x - m_position.x) - rotation;

        while (angle > PI) {
            angle -= TWO_PI;
        }

        while (angle < -PI) {
            angle += TWO_PI;
        }

        rotation = angle * g_track.m_frameTime * 6.0f + rotation;

        float speed = g_track.m_frameTime * 90.0f;
        m_velocity.x = (float) cos(-rotation) * speed;
        m_velocity.y = (float) sin(-rotation) * speed;
        m_velocity.z = 0.0f;
        m_position.x = m_velocity.x + m_position.x;
        m_position.y = m_velocity.y + m_position.y;

        float height = g_track.m_grid->GetHeight(m_position);
        height = height + 1.0f - m_position.z;

        if (m_timer != 1 && height <= 5.0f && (surface >= 0x100 || g_track.m_surfaces[surface])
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
                m_trail.Add(from, m_velocity, 1);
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
