// The functions the scripts of a track can call
// NO-EH
#define PICKUPS_ADD // see sim/pickups.h

#include "math/vector3.h"
#include "sim/pickups.h"
#include "sim/props.h"
#include "sim/script.h"
#include "sim/sprite.h"
#include "sim/trackpart.h"

#include <math.h>

#define LIMIT(value, low, high) ((value) >= (high) ? (high) : (value) <= (low) ? (low) : (value))

int ScriptNothing(int p_count, int* p_values);
int ScriptCircleProp(int p_count, int* p_values);
int ScriptMoveSprite(int p_count, int* p_values);
int ScriptAddPickup(int p_count, int* p_values);

// GLOBAL: RCRACERS 0x004691d4
ScriptFunction g_scriptFunctions[5] = {ScriptNothing, ScriptCircleProp, ScriptMoveSprite, 0, ScriptAddPickup};

// FUNCTION: RCRACERS 0x0040c070
ScriptFunction GetScriptFunction(int p_index)
{
    if (p_index > 0 && p_index < 5 && g_scriptFunctions[p_index]) {
        return g_scriptFunctions[p_index];
    }
    return ScriptNothing;
}

// FUNCTION: RCRACERS 0x0040c090
int ScriptNothing(int p_count, int* p_values)
{
    return 0;
}

// one step on a circle around a part of the track: prop, part, radius and height in thousandths
// FUNCTION: RCRACERS 0x0040c0a0
int ScriptCircleProp(int p_count, int* p_values)
{
    Prop* prop = g_props.Get(p_values[0]);
    float radius = p_values[2] * 0.001f;
    float height = p_values[3] * 0.001f;
    const TrackPart* part = &g_trackParts.m_parts[p_values[1]];

    Vector3 rotation;
    rotation.x = prop->m_rotation.x;
    rotation.y = prop->m_rotation.y;
    float angle = prop->m_rotation.z + 0.10471975803375244f;
    if (angle > 6.2831854820251465f) {
        angle -= 6.2831854820251465f;
    }
    rotation.z = angle;

    Vector3 position;
    position.z = height;
    position.x = (float) cos(angle) * radius;
    position.y = (float) sin(angle) * radius;
    position.x += part->m_position.x;
    position.y += part->m_position.y;
    position.z += part->m_position.z;

    prop->SetPosition(&position);
    prop->SetRotation(&rotation);
    return 0;
}

// type, x and y in thousandths
// FUNCTION: RCRACERS 0x0040c170
int ScriptAddPickup(int p_count, int* p_values)
{
    if (p_count == 3) {
        Vector3 position;
        position.x = p_values[1] * 0.001f;
        position.y = p_values[2] * 0.001f;
        position.z = 0.0f;
        g_pickups.Add(&position, p_values[0]);
    }
    return 0;
}

// puts a sprite between two parts of the track: sprite, from, to, share in thousandths
// FUNCTION: RCRACERS 0x0040c1c0
int ScriptMoveSprite(int p_count, int* p_values)
{
    if (p_count == 4) {
        int sprite = p_values[0];
        int from = p_values[1];
        int to = p_values[2];
        if (sprite > 0 && sprite <= g_sprites.m_count && from > 0 && from <= g_trackParts.m_count && to > 0
            && to <= g_trackParts.m_count) {
            float share = p_values[3] * 0.001f;
            share = LIMIT(share, 0.0f, 1.0f);

            const TrackPart* start = &g_trackParts.m_parts[from];
            Vector3 position = g_trackParts.m_parts[to].m_position;
            position.x -= start->m_position.x;
            position.y -= start->m_position.y;
            position.z -= start->m_position.z;
            position.x *= share;
            position.y *= share;
            position.z *= share;
            position.x += start->m_position.x;
            position.y += start->m_position.y;
            position.z += start->m_position.z;
            g_sprites.m_sprites[sprite].SetPosition(&position);
        }
    }
    return 0;
}
