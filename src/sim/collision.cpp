// how a vehicle runs into walls, steps and other vehicles
#include "chaos/misc/random.h"
#include "sim/grid.h"
#include "sim/race.h"
#include "sim/sounds.h"
#include "sim/track.h"
#include "sim/vehicle.h"
#include "sim/view.h"
#include "sim/vmodel.h"
#include "chaos/graph/surface.h"

#include <math.h>

// names invented. What Vehicle::Collide is made of, nothing outside this file needs it
struct VehicleCollision : public Vehicle {
    bool IsWayBlocked(const Vector3* p_from, const Vector3* p_to);     // 0x4106d0
    bool SweepWalls(const Vector3* p_before);                          // 0x4108a0
    bool FindOverlap(const Vector3* p_position, Vehicle** p_other);    // 0x410b00
    void BounceOffWall(const Vector2& p_normal);                       // 0x4115a0
    void PushOutOfWall(const Vector3* p_before);                       // 0x411990
    void BounceOffVehicle(const Vector3* p_before, Vehicle* p_other);  // 0x411b40
    void PlayBumpSound(float p_impact);                                // 0x412320
};

// GLOBAL: RCRACERS 0x00462d70
static const int g_bumpSounds[3] = {0xbdf, 0xbe0, 0xbe1};

// GLOBAL: RCRACERS 0x00469440
float g_maxStepHeight = 6.0f;

inline void Subtract(Vector3& p_result, const Vector3& p_vector)
{
    p_result.x -= p_vector.x;
    p_result.y -= p_vector.y;
    p_result.z -= p_vector.z;
}

inline void Add(Vector3& p_result, const Vector3& p_vector)
{
    p_result.x += p_vector.x;
    p_result.y += p_vector.y;
    p_result.z += p_vector.z;
}

inline void Scale(Vector3& p_vector, float p_factor)
{
    p_vector.x *= p_factor;
    p_vector.y *= p_factor;
    p_vector.z *= p_factor;
}

inline void Negate(Vector3& p_vector)
{
    p_vector.x = -p_vector.x;
    p_vector.y = -p_vector.y;
    p_vector.z = -p_vector.z;
}

inline float Dot(const Vector3& p_a, const Vector3& p_b)
{
    return p_a.x * p_b.x + p_a.y * p_b.y + p_a.z * p_b.z;
}

inline float Square(float p_value)
{
    return p_value * p_value;
}

// the order of the terms is the one of the original
inline float Magnitude(const Vector3& p_vector)
{
    float y = p_vector.y;
    float z = p_vector.z;
    return (float) sqrt(Square(y) + Square(z) + Square(p_vector.x));
}

inline float Distance(const Vector3& p_from, const Vector3& p_to)
{
    float z = p_to.z - p_from.z;
    float y = p_to.y - p_from.y;
    float x = p_to.x - p_from.x;

    return (float) sqrt(x * x + y * y + z * z);
}

inline void Difference(Vector3& p_result, const Vector3& p_from, const Vector3& p_vector)
{
    p_result.x = p_from.x - p_vector.x;
    p_result.y = p_from.y;
    p_result.z = p_from.z;
    p_result.y -= p_vector.y;
    p_result.z -= p_vector.z;
}

// into 0 to 1
inline void Limit(float& p_part)
{
    if (p_part >= 1.0f) {
        p_part = 1.0f;
    } else if (p_part <= 0.0f) {
        p_part = 0.0f;
    }
}

inline float Magnitude(const Vector2& p_vector)
{
    return (float) sqrt(p_vector.x * p_vector.x + p_vector.y * p_vector.y);
}

inline Vector2 MakeVector2(float p_x, float p_y)
{
    Vector2 vector;

    vector.x = p_x;
    vector.y = p_y;
    return vector;
}

inline void Set(Vector2& p_result, float p_x, float p_y)
{
    p_result.x = p_x;
    p_result.y = p_y;
}

inline void Copy(Vector3& p_result, const Vector3& p_vector)
{
    p_result.x = p_vector.x;
    p_result.y = p_vector.y;
    p_result.z = p_vector.z;
}

inline void Scale(Vector2& p_vector, float p_factor)
{
    p_vector.x *= p_factor;
    p_vector.y *= p_factor;
}

inline void SetLength(Vector2& p_vector, float p_length)
{
    float length = Magnitude(p_vector);

    if (length > 0.0f) {
        float factor = p_length / length;
        p_vector.x *= factor;
        p_vector.y *= factor;
    }
}

inline float Clamp(float p_value, float p_min, float p_max)
{
    return p_value < p_max ? (p_value > p_min ? p_value : p_min) : p_max;
}

// the same, asking for the upper end first as the original does at one place
inline float Within(float p_value, float p_min, float p_max)
{
    return p_value >= p_max ? p_max : (p_value > p_min ? p_value : p_min);
}

// for a vector that is known to have a length
inline void Normalize(Vector2& p_vector)
{
    float factor = 1.0f / Magnitude(p_vector);

    p_vector.x *= factor;
    p_vector.y *= factor;
}

inline void Swap(float& p_a, float& p_b)
{
    float value = p_a;
    p_a = p_b;
    p_b = value;
}

inline void SwapAxes(Matrix3& p_matrix)
{
    Swap(p_matrix.m[1], p_matrix.m[2]);
    Swap(p_matrix.m[4], p_matrix.m[6]);
    Swap(p_matrix.m[5], p_matrix.m[7]);
}

// a surface of the grid that no vehicle gets through
inline bool IsWall(int p_type)
{
    return p_type < 0x100 && !g_route.m_surfaces[p_type];
}

// FUNCTION: RCRACERS 0x004106d0
bool VehicleCollision::IsWayBlocked(const Vector3* p_from, const Vector3* p_to)
{
    bool blocked = false;
    float distance = Distance(*p_from, *p_to);
    float step = g_track.m_grid->m_scale * 0.5f;

    if (step < distance) {
        step /= distance;
    } else {
        step = 1.0f;
    }

    float part = 0.0f;

    do {
        part += step;
        Limit(part);

        Vector3 point;
        Copy(point, *p_to);
        Subtract(point, *p_from);
        Scale(point, part);
        Add(point, *p_from);

        if (CheckWalls(&point, 0) || CheckSteps(&point, 0)) {
            blocked = true;
        }
    } while (part < 1.0f);

    return blocked;
}

// for two vectors over the ground
inline float Dot2(const Vector2& p_a, const Vector2& p_b)
{
    return p_a.x * p_b.x + p_a.y * p_b.y;
}

// same result as Within, the lower end is compared with <= as in the original
inline float Bounded(float p_value, float p_min, float p_max)
{
    return p_value >= p_max ? p_max : (p_value <= p_min ? p_min : p_value);
}

// FUNCTION: RCRACERS 0x004108a0
bool VehicleCollision::SweepWalls(const Vector3* p_before)
{
    Vector3 target;
    Copy(target, m_position);

    Copy(m_position, *p_before);

    float distance = Distance(*p_before, target);
    float step = g_track.m_grid->m_scale * 0.5f;

    if (step < distance) {
        step /= distance;
    } else {
        step = 1.0f;
    }

    float part = 0.0f;

    do {
        part += step;
        Limit(part);

        Vector3 point;
        point.x = target.x - p_before->x;
        point.y = target.y - p_before->y;
        point.z = target.z - p_before->z;
        Scale(point, part);
        Add(point, *p_before);

        Vector2& normal = m_wallNormal;
        Vector2 velocity;
        Set(velocity, m_velocity.x, m_velocity.y);
        normal.x = velocity.x;
        normal.y = velocity.y;

        if (!CheckWalls(&point, &normal)) {
            if (CheckSteps(&point, &normal)) {
                return true;
            }

            Copy(m_position, point);
            continue;
        }

        m_wallFrames = 8;
        m_unk0xc4 |= 2;
        m_wallSpeed = -Dot2(MakeVector2(m_velocity.x, m_velocity.y), normal);

        float topSpeed = m_carType->m_motorTopSpeed[m_levels[2]] * m_carType->m_speed * g_route.m_frameTime;
        m_wallSpeed = Bounded(m_wallSpeed, topSpeed * 0.1f, topSpeed);
        return true;
    } while (part < 1.0f);

    return false;
}

// FUNCTION: RCRACERS 0x00410b00
bool VehicleCollision::FindOverlap(const Vector3* p_position, Vehicle** p_other)
{
    bool hit = false;

    for (unsigned int i = m_index + 1; i < g_views.m_count; i++) {
        int flags = GetData()->GetVehicle()->m_unk0x134;
        Vehicle* other = &g_vehicles.m_vehicles[i];

        if ((flags & 0x20) != 0x20 && !other->IsImmune() && (flags & 2) != 2 && (other->m_unk0x134 & 2) != 2) {
            float radius = g_carTypes[m_type].m_unk0x1ac;
            float otherRadius = g_carTypes[other->m_type].m_unk0x1ac;

            if (Distance(*p_position, other->m_position) < radius + otherRadius) {
                Copy(m_overlapPosition, *p_position);
                m_overlapPosition.x -= other->m_position.x;
                m_overlapPosition.y -= other->m_position.y;
                m_overlapPosition.z -= other->m_position.z;

                float share = radius / (radius + otherRadius);
                m_overlapPosition.x *= share;
                m_overlapPosition.y *= share;
                m_overlapPosition.z *= share;

                Add(m_overlapPosition, other->m_position);

                hit = true;
                if (p_other) {
                    *p_other = other;
                }
                break;
            }
        }
    }

    return hit;
}

// FUNCTION: RCRACERS 0x00410cc0
bool Vehicle::CheckWalls(const Vector3* p_position, Vector2* p_normal)
{
    bool hit = false;
    Point cell;

    g_track.m_grid->GetCell(*p_position, &cell);

    cell.x -= m_carType->m_maskSize / 2;
    cell.y -= m_carType->m_maskSize / 2;
    const unsigned char* mask = m_carType->m_mask;
    int size = m_carType->m_maskSize;
    for (int y = 0; size > y; y++) {
        for (int x = 0; x < size; x++) {
            if (*mask++
                && IsWall(g_track.m_grid->m_types[((y + cell.y) << g_track.m_grid->m_shift) + x + cell.x])) {
                hit = true;
            }
        }
    }

    if (hit == true && p_normal) {
        GetWallNormal(p_position, p_normal);
    }

    return hit;
}

// FUNCTION: RCRACERS 0x00410dd0
bool Vehicle::CheckSteps(const Vector3* p_position, Vector2* p_normal)
{
    if ((m_unk0xc4 & 4) == 4) {
        return false;
    }

    bool hit = false;
    Point cell;

    g_track.m_grid->GetCell(*p_position, &cell);

    cell.x -= m_carType->m_maskSize / 2;
    cell.y -= m_carType->m_maskSize / 2;
    const unsigned char* mask = m_carType->m_mask;
    float ground = g_track.m_grid->GetHeight(*p_position);
    float highest = g_track.m_grid->GetHeight(*p_position);

    for (int y = 0; y < m_carType->m_maskSize; y++) {
        for (int x = 0; x < m_carType->m_maskSize; x++) {
            if (*mask++) {
                int row = y + cell.y;
                float height = g_track.m_grid->GetHeight((row << g_track.m_grid->m_shift) + x + cell.x);

                if (height > highest) {
                    highest = height;
                }
            }
        }
    }

    if (highest - ground > g_maxStepHeight) {
        if (p_normal) {
            Vector2 direction = *p_normal;

            GetStepNormal(p_position, p_normal);

            if (direction.x * p_normal->x + direction.y * p_normal->y < 0.0f) {
                hit = true;
            }
        } else {
            hit = true;
        }
    }

    return hit;
}

// FUNCTION: RCRACERS 0x00410f50
void Vehicle::GetWallNormal(const Vector3* p_position, Vector2* p_normal)
{
    Vector2 center;
    center.x = 0.0f;
    center.y = 0.0f;
    int count = 0;
    Point cell;

    g_track.m_grid->GetCell(*p_position, &cell);

    CarType* type = m_carType;
    cell.x -= type->m_maskSize / 2;
    cell.y -= type->m_maskSize / 2;
    const unsigned char* mask = type->m_mask;

    for (int y = 0; y < type->m_maskSize; y++) {
        for (int x = 0; x < type->m_maskSize; x++) {
            if (*mask++) {
                Point tile;
                tile.x = x + cell.x;
                tile.y = y + cell.y;

                if (IsWall(g_track.m_grid->m_types[(tile.y << g_track.m_grid->m_shift) + tile.x])) {
                    center.x += tile.x;
                    center.y += tile.y;
                    count++;
                }
            }
        }
    }

    if (count) {
        center.x /= count;
        center.y /= count;
        center.x += 0.5f;
        center.y += 0.5f;
        Point start;
        start.x = (int) center.x;
        start.y = (int) center.y;
        start.x -= m_carType->m_maskSize / 2;
        start.y -= m_carType->m_maskSize / 2;
        Point position;
        g_track.m_grid->GetCell(*p_position, &position);

        float awayX = 0.0f;
        float awayY = 0.0f;

        mask = m_carType->m_mask;

        for (int row = 0; row < m_carType->m_maskSize; row++) {
            for (int column = 0; column < m_carType->m_maskSize; column++) {
                if (*mask++) {

                    if (column + start.x >= 0 && column + start.x < g_track.m_grid->m_width && row + start.y >= 0
                        && row + start.y < g_track.m_grid->m_height
                        && IsWall(g_track.m_grid->m_types[((row + start.y) << g_track.m_grid->m_shift) + column + start.x])) {
                        int dx = position.x - column - start.x;
                        int dy = position.y - row - start.y;
                        int square = dx * dx + dy * dy;

                        if (square) {
                            awayX += (float) dx / square;
                            awayY += (float) dy / square;
                        }
                    }
                }
            }
        }

        p_normal->x = awayX;
        p_normal->y = awayY;
        SetLength(*p_normal, 1.0f);
    } else {
        p_normal->x = 1.0f;
        p_normal->y = 0.0f;
    }
}

// FUNCTION: RCRACERS 0x00411270
void Vehicle::GetStepNormal(const Vector3* p_position, Vector2* p_normal)
{
    Vector2 center;
    center.x = 0.0f;
    center.y = 0.0f;
    int count = 0;
    Point cell;
    Point position;

    g_track.m_grid->GetCell(*p_position, &cell);

    cell.x -= m_carType->m_maskSize / 2;
    cell.y -= m_carType->m_maskSize / 2;
    float ground = g_track.m_grid->GetHeight(*p_position);
    const unsigned char* mask = m_carType->m_mask;

    for (int y = 0; y < m_carType->m_maskSize; y++) {
        for (int x = 0; x < m_carType->m_maskSize; x++) {
            if (*mask++) {
                Point tile;
                tile.x = x + cell.x;
                tile.y = y + cell.y;

                if (g_track.m_grid->GetHeight((tile.y << g_track.m_grid->m_shift) + tile.x) - ground > g_maxStepHeight) {
                    center.x += tile.x;
                    center.y += tile.y;
                    count++;
                }
            }
        }
    }

    if (count) {
        center.x /= count;
        center.y /= count;
        center.x += 0.5f;
        center.y += 0.5f;
        Point start;
        start.x = (int) center.x;
        start.y = (int) center.y;
        g_track.m_grid->GetCell(*p_position, &position);

        float awayX = 0.0f;
        float awayY = 0.0f;

        start.x -= m_carType->m_maskSize / 2;
        start.y -= m_carType->m_maskSize / 2;
        mask = m_carType->m_mask;

        for (int row = 0; row < m_carType->m_maskSize; row++) {
            for (int column = 0; column < m_carType->m_maskSize; column++) {
                if (*mask++) {
                    if (column + start.x >= 0 && column + start.x < g_track.m_grid->m_width && row + start.y >= 0
                        && row + start.y < g_track.m_grid->m_height
                        && g_track.m_grid->GetHeight(((row + start.y) << g_track.m_grid->m_shift) + column + start.x)
                                   - ground
                               > g_maxStepHeight) {
                        int dx = position.x - column - start.x;
                        int dy = position.y - row - start.y;
                        int square = dx * dx + dy * dy;

                        if (square) {
                            awayX += (float) dx / square;
                            awayY += (float) dy / square;
                        }
                    }
                }
            }
        }

        p_normal->x = awayX;
        p_normal->y = awayY;
        SetLength(*p_normal, 1.0f);
    } else {
        p_normal->x = 1.0f;
        p_normal->y = 0.0f;
    }
}

inline float Norm(const Vector3& p_vector)
{
    double z = p_vector.z;
    double y = p_vector.y;

    return (float) sqrt((y * y + z * z) + p_vector.x * p_vector.x);
}

// FUNCTION: RCRACERS 0x004115a0
void VehicleCollision::BounceOffWall(const Vector2& p_normal)
{
    float impact = -(m_velocity.x * p_normal.x + m_velocity.y * p_normal.y);

    if (impact > 0.0f) {
        Vector3 change;
        Vector3 away;
        Set((Vector2&) away, -p_normal.x, -p_normal.y);
        float y = away.y;
        double factor = (g_cheats.m_flags & 4) == 4 ? impact + impact : (m_carType->m_wallCollideCor + 1.0f) * impact;
        float x = away.x * factor;
        change.x = x;
        change.y = factor * y;
        away.z = 0.0f;
        change.z = away.z * factor;
        Subtract(m_velocity, change);
        PlayBumpSound((float) fabs(impact));

        Vector3 back;
        back.x = -change.x;
        back.y = -change.y;
        back.z = -change.z;

        Matrix3 matrix = m_matrix;
        SwapAxes(matrix);

        Vector3 roll;
        Transform(back, matrix, roll);

        float topSpeed = m_carType->m_motorTopSpeed[m_levels[2]] * m_carType->m_speed * g_route.m_frameTime;
        roll.x /= topSpeed;
        roll.y /= topSpeed;
        roll.z /= topSpeed;

        m_forwardAxis.x = -roll.y;
        m_forwardAxis.y = -roll.x;

        if (Magnitude(m_forwardAxis) > 1.0f) {
            Normalize(m_forwardAxis);
        }

        m_spin.x += m_carType->m_wallCollideXRoll * (double) g_route.m_frameTime * roll.y * 3.141592653589793;
        m_spin.y += m_carType->m_wallCollideYRoll * (double) g_route.m_frameTime * roll.x * 3.141592653589793;

        float shift = m_load.y - Within(m_load.y, -0.5f, 0.5f);

        if (shift != 0.0f) {
            double turn = m_load.x;
            turn *= g_route.m_frameTime;
            turn *= shift * 6.283185307179586;
            Rotate(-(turn + turn));
        } else if (GetData()->IsComputer() || m_unk0x0c) {
            Vector2 direction = p_normal;
            Tilt(direction, fabs(m_load.x) * (double) g_route.m_frameTime * 10.0);
        } else {
            Vector3 heading;
            Copy(heading, g_track.m_model->GetPart(g_route.m_points[m_waypoint])->m_pivot);

            if (IsWayBlocked(&m_position, &heading)) {
                heading.x = p_normal.x;
                heading.y = p_normal.y;
                heading.z = 0.0f;
            } else {
                Subtract(heading, m_position);
            }

            float length = Norm(heading);

            if (length > 0.0f) {
                Scale(heading, 1.0f / length);
                Tilt((const Vector2&) heading, fabs(m_load.x) * (double) g_route.m_frameTime * 16.0);
            }
        }
    }
}

inline void ScaleByDouble(Vector2& p_vector, double p_factor)
{
    p_vector.x *= p_factor;
    p_vector.y *= p_factor;
}

// Length and Stretch differ from Magnitude and Scale only in what stays on the FPU
inline float Length(const Vector2& p_vector)
{
    double y = p_vector.y;
    return (float) sqrt(y * y + p_vector.x * p_vector.x);
}

inline void Stretch(Vector2& p_vector, float p_factor)
{
    float y = p_vector.y;
    p_vector.x *= p_factor;
    p_vector.y = y * p_factor;
}

// FUNCTION: RCRACERS 0x00411990
void VehicleCollision::PushOutOfWall(const Vector3* p_before)
{
    if (--m_wallFrames <= 0) {
        m_unk0xc4 &= ~2;
    }

    Vector2 push;
    push.x = m_wallNormal.x;
    push.y = m_wallNormal.y;
    Stretch(push, m_wallSpeed);

    if (Length(push) < g_track.m_grid->m_scale) {
        push.x = m_wallNormal.x;
        push.y = m_wallNormal.y;
        float length = Length(push);

        if (length > 0.0f) {
            Stretch(push, g_track.m_grid->m_scale / length);
        }
    }

    // from here on the place the vehicle wants to get to
    push.x += m_position.x;
    push.y += m_position.y;
    float nearest = 9999.0f;
    Vector2 best;
    best.x = m_position.x;
    best.y = m_position.y;

    for (int i = 0; i < 8; i++) {
        double angle = i * 0.7853981633974483;
        Vector2 point;
        point.x = (float) cos(angle);
        point.y = (float) sin(angle);
        ScaleByDouble(point, m_wallSpeed);

        point.x += m_position.x;
        point.y += m_position.y;

        if (!CheckWalls((const Vector3*) &point, 0)) {
            float y = push.y - point.y;
            float x = push.x - point.x;
            float distance = (float) sqrt(x * x + y * y);

            if (distance < nearest) {
                best = point;
                nearest = distance;
            }
        }
    }

    m_position.x = best.x;
    m_position.y = best.y;
    m_wallSpeed *= 0.75f;
}

inline void Apart(Vector3& p_result, const Vector3& p_from, const Vector3& p_vector)
{
    *(Vector2*) &p_result.y = *(const Vector2*) &p_from.y;
    p_result.x = p_from.x - p_vector.x;
    p_result.y -= p_vector.y;
    p_result.z -= p_vector.z;
}

inline void Take(Vector3& p_to, const Vector3& p_from)
{
    p_to.x = p_from.x;
    p_to.y = p_from.y;
    p_to.z = p_from.z;
}

// FUNCTION: RCRACERS 0x00411b40
void VehicleCollision::BounceOffVehicle(const Vector3* p_before, Vehicle* p_other)
{
    Vector3 direction;

    direction.Set(p_other->m_position);
    Subtract(direction, *p_before);

    if (Norm(direction) == 0.0f) {
        Apart(direction, p_other->m_position, m_position);
    }

    if (Norm(direction) == 0.0f) {
        Apart(direction, m_velocity, p_other->m_velocity);
    }

    float factor = 1.0f / direction.Length();
    direction.Scale(factor);

    float closing = Dot(direction, m_velocity) - Dot(direction, p_other->m_velocity);

    // each velocity is split into the part along the line between the two and the rest
    Vector3 rest;
    Vector3 along;
    rest.Set(m_velocity);
    along.Set(direction);
    Scale(along, Dot(direction, m_velocity));
    Subtract(rest, along);

    Vector3 otherRest;
    Vector3 otherAlong;
    otherRest.Set(p_other->m_velocity);
    otherAlong.Set(direction);
    Scale(otherAlong, Dot(direction, p_other->m_velocity));
    Subtract(otherRest, otherAlong);

    if (closing > 0.0f) {
        if (GetData()->IsHuman() || p_other->GetData()->IsHuman()) {
            if (m_type == 2 || p_other->m_type == 2) {
                StartSoundAt(0xbe3, m_position, 0);
            } else if (m_type == 1 || p_other->m_type == 1) {
                StartSoundAt(0xbe2, m_position, 0);
            } else {
                StartSoundAt(0xbe4, m_position, 0);
            }
        }

        if (GetData()->IsComputer() && p_other->GetData()->IsHuman()) {
            Vehicle* vehicle = GetData()->GetVehicle();
            vehicle->m_unk0x464 = 15;
            vehicle->m_unk0x470 = 0.0f;
            vehicle->m_unk0x474 = 0.0f;
        }

        if (GetData()->IsHuman() && p_other->GetData()->IsComputer()) {
            Vehicle* vehicle = p_other->GetData()->GetVehicle();
            vehicle->m_unk0x464 = 15;
            vehicle->m_unk0x470 = 0.0f;
            vehicle->m_unk0x474 = 0.0f;
        }

        Vector3 change;
        Vector3 otherChange;
        change.Set(along);
        otherChange.Set(otherAlong);

        Subtract(along, otherAlong);
        otherAlong = along;

        float mass = m_carType->m_weight;
        float otherMass = p_other->m_carType->m_weight;

        if (GetData()->IsHuman()) {
            mass *= m_unk0x0c == 0 ? g_route.m_easyHumanMassMult : g_route.m_humanMassMult;
        }

        if (p_other->GetData()->IsHuman()) {
            otherMass *= p_other->m_unk0x0c == 0 ? g_route.m_easyHumanMassMult : g_route.m_humanMassMult;
        }

        float bounce = p_other->m_carType->m_vehicleCollideCor * m_carType->m_vehicleCollideCor;

        if ((g_cheats.m_flags & 4) == 4) {
            bounce = 1.0f;
        }

        Scale(along, (mass - otherMass) * bounce / (mass + otherMass));
        Scale(otherAlong, (mass + mass) * bounce / (mass + otherMass));
        Add(along, otherChange);
        Add(otherAlong, otherChange);
        Add(rest, along);
        Take(m_velocity, rest);
        Add(otherRest, otherAlong);
        Take(p_other->m_velocity, otherRest);

        Subtract(change, along);
        Negate(change);
        Subtract(otherChange, otherAlong);
        Negate(otherChange);

        Matrix3 matrix = m_matrix;
        SwapAxes(matrix);

        Vector3 roll;
        Transform(change, matrix, roll);

        float topSpeed = m_carType->m_motorTopSpeed[m_levels[2]] * m_carType->m_speed * g_route.m_frameTime;
        roll.x /= topSpeed;
        roll.y /= topSpeed;
        roll.z /= topSpeed;

        m_forwardAxis.x = roll.y;
        m_forwardAxis.y = -roll.x;
        m_spin.x += (m_carType->m_vehicleCollideXRoll * (double) roll.y) * g_route.m_frameTime * 3.141592653589793;
        m_spin.y += (m_carType->m_vehicleCollideYRoll * (double) roll.x) * g_route.m_frameTime * 3.141592653589793;

        matrix = p_other->m_matrix;
        SwapAxes(matrix);
        Transform(otherChange, matrix, roll);

        topSpeed = p_other->m_carType->m_motorTopSpeed[p_other->m_levels[2]] * p_other->m_carType->m_speed
                   * g_route.m_frameTime;
        roll.x /= topSpeed;
        roll.y /= topSpeed;
        roll.z /= topSpeed;

        p_other->m_forwardAxis.x = roll.y;
        p_other->m_forwardAxis.y = -roll.x;
        p_other->m_spin.x += (p_other->m_carType->m_vehicleCollideXRoll * (double) roll.y) * g_route.m_frameTime * 3.141592653589793;
        p_other->m_spin.y += (p_other->m_carType->m_vehicleCollideYRoll * (double) roll.x) * g_route.m_frameTime * 3.141592653589793;
    }
}

// FUNCTION: RCRACERS 0x00412320
void VehicleCollision::PlayBumpSound(float p_impact)
{
    if (GetData()->IsHuman()
        && p_impact > m_carType->m_motorTopSpeed[m_levels[2]] * m_carType->m_speed * g_route.m_frameTime * 0.2) {
        StartSoundAt(g_bumpSounds[g_random.Step() % 3], m_position, 0);
    }
}

// FUNCTION: RCRACERS 0x00410830
void Vehicle::Collide(const Vector3* p_before)
{
    VehicleCollision* self = static_cast<VehicleCollision*>(this);

    if (self->SweepWalls(p_before) == true) {
        self->BounceOffWall(m_wallNormal);
    }

    if ((m_unk0xc4 & 2) == 2) {
        self->PushOutOfWall(p_before);
    }

    Vehicle* other = 0;

    if (self->FindOverlap(&m_position, &other) == true) {
        self->BounceOffVehicle(p_before, other);
    }
}
