// the physics of a vehicle, part of sim/vmodel.cpp of the original
#include "chaos/graph/palette.h"
#include "chaos/io/inifile.h"
#include "chaos/io/resource.h"
#include "chaos/common.h"
#include "chaos/misc/frameclock.h"
#include "chaos/misc/random.h"
#include "math/matrix.h"
#include "math/quaternion.h"
#include "math/rotation.h"
#include "sim/bounds.h"
#include "sim/cartype.h"
#include "sim/grid.h"
#include "sim/particles.h"
#include "sim/race.h"
#include "sim/scriptmath.h"
#include "sim/track.h"
#include "sim/trackpart.h"
#include "sim/vehicle.h"
#include "sim/view.h"
#include "sim/vmodel.h"

#include <windows.h>

#include <math.h>
#include <stdio.h>
#include <string.h>

extern IniFile g_gameIni;
extern FrameClock g_raceClock;
extern Random g_effectRandom; // 0x10f4e94
void ReleaseResource(void* p_data); // 0x414eb0
void Multiply(const Matrix3& p_a, const Matrix3& p_b, Matrix3& p_out); // 0x44e3c0

// parts of g_route, defined in stubs.cpp

// which of the two ways of driving is used
// GLOBAL: RCRACERS 0x010da96c
int g_physicsMode;

// index of the colour of the dust
// GLOBAL: RCRACERS 0x010d9058
int g_dirtColor;

extern SoundParams g_singleSound; // 0x4691f0, in shell/soundfx.cpp

// GLOBAL: RCRACERS 0x00463204
int g_landingSounds[5] = {3045, 3046, 3047, 3048, 3049};

inline float Magnitude(float p_x, float p_y, float p_z)
{
    return (float) sqrt(p_x * p_x + p_y * p_y + p_z * p_z);
}

// the sum of the squares in double, like in Normalize
inline float Length(const Vector3& p_vector)
{
    double z = p_vector.z;
    double y = p_vector.y;
    double squared = z * z + y * y;

    squared += p_vector.x * p_vector.x;
    return (float) sqrt(squared);
}

// to the length 1, the sum of the squares is in double like in the original
inline void Normalize(Vector3& p_vector)
{
    double z = p_vector.z;
    double y = p_vector.y;
    double squared = z * z + y * y;

    squared += p_vector.x * p_vector.x;

    float factor = 1.0f / (float) sqrt(squared);

    p_vector.x *= factor;
    p_vector.y *= factor;
    p_vector.z *= factor;
}

// the same with y and z taken in the other order
inline void NormalizeForward(Vector3& p_vector)
{
    double y = p_vector.y;
    double z = p_vector.z;
    double squared = y * y + z * z;

    squared += p_vector.x * p_vector.x;

    float factor = 1.0f / (float) sqrt(squared);

    p_vector.x *= factor;
    p_vector.y *= factor;
    p_vector.z *= factor;
}

inline void Cross(Vector3& p_result, const Vector3& p_a, const Vector3& p_b)
{
    p_result.x = p_a.y * p_b.z - p_a.z * p_b.y;
    p_result.y = p_a.z * p_b.x - p_a.x * p_b.z;
    p_result.z = p_a.x * p_b.y - p_a.y * p_b.x;
}

// small steps in inline functions: how deep they nest decides what VC6 still expands behind them
inline float Less(float p_value, float p_amount)
{
    return p_value - p_amount;
}

inline void Reduce(Vector3& p_vector, const Vector3& p_amount)
{
    p_vector.x = Less(p_vector.x, p_amount.x);
    p_vector.y = Less(p_vector.y, p_amount.y);
    p_vector.z = Less(p_vector.z, p_amount.z);
}

inline float Reciprocal(float p_value)
{
    return 1.0f / p_value;
}

inline void ScaleValue(float& p_value, float p_factor)
{
    p_value *= p_factor;
}

inline void ScaleAxes(Vector3& p_vector, float p_factor)
{
    ScaleValue(p_vector.x, p_factor);
    ScaleValue(p_vector.y, p_factor);
    ScaleValue(p_vector.z, p_factor);
}

// to the length 1
inline void Unit(Vector3& p_vector)
{
    ScaleAxes(p_vector, Reciprocal(p_vector.Length()));
}

inline float Limit(float p_value, float p_min, float p_max)
{
    return p_value >= p_max ? p_max : (p_value <= p_min ? p_min : p_value);
}

inline void Copy(Vector3& p_to, const Vector3& p_from)
{
    p_to.x = p_from.x;
    p_to.y = p_from.y;
    p_to.z = p_from.z;
}

inline Vector3 MakeVector(float p_x, float p_y, float p_z)
{
    Vector3 vector;

    vector.x = p_x;
    vector.y = p_y;
    vector.z = p_z;
    return vector;
}

// the same as Cross, every value put together in a local: the order of the instructions far behind it depends on that
inline void CrossLocal(Vector3& p_result, const Vector3& p_a, const Vector3& p_b)
{
    float x = p_a.y * p_b.z;
    x -= p_a.z * p_b.y;
    p_result.x = x;

    float y = p_a.z * p_b.x;
    y -= p_a.x * p_b.z;
    p_result.y = y;

    float z = p_a.x * p_b.y;
    z -= p_a.y * p_b.x;
    p_result.z = z;
}

// FUNCTION: RCRACERS 0x004231a0
void Vehicle::Unk0x004231a0(const Vector3& p_offset)
{
    Vector3 forward;
    Vector3 side;
    Vector3 up;

    Copy(forward, p_offset);
    Cross(side, MakeVector(0.0f, 0.0f, 1.0f), forward);
    CrossLocal(up, forward, side);
    NormalizeForward(forward);
    Normalize(side);
    Normalize(up);
    m_matrix.SetColumn(0, forward);
    m_matrix.SetColumn(1, side);
    m_matrix.SetColumn(2, up);
}

// FUNCTION: RCRACERS 0x00423320
void Vehicle::TouchPart(int p_part)
{
    TrackPart* part = g_trackParts.Get(p_part);

    if (part) {
        if (part->m_unk0x0c) {
            m_unk0x104 = part->m_unk0x0c;
        }

        if (part->m_unk0x10) {
            m_unk0x108 = part->m_unk0x10;
        }
    }

    g_vehicles.m_vehicles[m_index].EnterPart(p_part);
}

// either direction
inline float RandomSign(float p_value)
{
    if (g_random.Step() & 1) {
        p_value = -p_value;
    }

    return p_value;
}

// FUNCTION: RCRACERS 0x00423370
void Vehicle::Spin(int p_frames)
{
    if (g_vehicles.m_vehicles[m_index].IsImmune()) {
        return;
    }

    if (m_spinTime <= 0) {
        m_spin.z += g_route.m_frameTime * RandomSign(6.2831855f);
    }

    if (p_frames > m_spinTime) {
        m_spinTime = p_frames;
    }
}

// FUNCTION: RCRACERS 0x004233f0
void Vehicle::Sink(int p_frames)
{
    if (!g_vehicles.m_vehicles[m_index].IsImmune() && p_frames > m_bubbleShockTime) {
        m_bubbleShockTime = p_frames;
    }
}

// FUNCTION: RCRACERS 0x00423430
void Vehicle::RedShock(int p_frames)
{
    if (!g_vehicles.m_vehicles[m_index].IsImmune() && p_frames > m_redShockTime) {
        m_redShockTime = p_frames;
    }
}

// FUNCTION: RCRACERS 0x00423470
void Vehicle::Shock(int p_frames)
{
    if (!g_vehicles.m_vehicles[m_index].IsImmune() && p_frames > m_shockTime) {
        m_shockTime = p_frames;
    }
}

// FUNCTION: RCRACERS 0x004234b0
bool Vehicle::Unk0x004234b0(int p_unused)
{
    GetData();

    Vector3 before;

    before.x = m_position.x;
    before.y = m_position.y;
    before.z = m_position.z;

    Move();
    m_forwardAxis.x *= 0.96f;
    m_forwardAxis.y *= 0.96f;
    Collide(&before);
    m_unk0x104 = 0;
    m_unk0x108 = 0;

    if (m_spinTime > 0) {
        m_spinTime--;
    }

    if (m_bubbleShockTime > 0) {
        m_bubbleShockTime--;
    }

    if (m_redShockTime > 0) {
        m_redShockTime--;
    }

    if (m_shockTime > 0) {
        m_shockTime--;
    }

    Ground();
    Unk0x00427a70();

    m_speedShare = m_speed / (m_carType->m_motorTopSpeed[m_levels[2]] * m_carType->m_speed * g_route.m_frameTime);
    m_speedShare = Limit(m_speedShare, 0.0f, 1.0f);

    return false;
}

// the larger of the two
inline float Larger(float p_a, float p_b)
{
    return p_a > p_b ? p_a : p_b;
}

inline void Clear(Vector2& p_vector)
{
    p_vector.x = 0.0f;
    p_vector.y = 0.0f;
}

// FUNCTION: RCRACERS 0x004235e0
void Vehicle::Setup()
{
    m_carType = &g_carTypes[m_type];

    View* view = GetData();
    char name[20];

    if ((view->m_flags & 2) == 2) {
        sprintf(name, "%s%c.mod", m_carType->m_name, m_unk0x08 + 0x40);
    } else {
        sprintf(name, "%s%d.mod", m_carType->m_name, m_unk0x08);
    }

    m_model = (ModelData*) g_resources.Find(name, 0);

    if (!m_model) {
        sprintf(name, "%s.mod", m_carType->m_name);
        m_model = (ModelData*) g_resources.Find(name, 1);
    }

    m_wheelParts[0] = m_model->FindPart("FL_Tire");
    m_wheelParts[1] = m_model->FindPart("FR_Tire");
    m_wheelParts[3] = m_model->FindPart("RL_Tire");
    m_wheelParts[2] = m_model->FindPart("RR_Tire");
    m_steeringPart = m_model->FindPart("antenna");

    if (!m_wheelParts[0] || !m_wheelParts[1]) {
        Assert("c:\\rcracing\\Dev\\sim\\vmodel.cpp", 416, "No front tires", 1);
    }

    ModelPart* body = m_model->GetPart(0);
    Extents extents;

    extents.x = Larger(-body->m_min.x, body->m_max.x);
    extents.y = Larger(-body->m_min.y, body->m_max.y);
    extents.z = Larger(-body->m_min.z, body->m_max.z);
    m_unk0xc4 = 0;
    m_spinTime = 0;
    m_bubbleShockTime = 0;
    m_redShockTime = 0;
    m_shockTime = 0;
    m_radius = extents.Length() + 0.1f;

    Unk0x00423120(&g_route.m_starts[view->m_number]);
    Unk0x004231a0(g_route.m_startDirections[view->m_number]);

    m_unk0x64.x = 0.0f;
    m_unk0x64.y = 0.0f;
    m_unk0x64.z = 0.0f;
    m_sideForce = 1.0f;
    m_forwardForce = 1.0f;
    m_unk0xa0 = 0.0f;
    m_unk0xa4 = 0.0f;
    m_unk0xa8 = 0.5f;
    Clear(m_sideAxis);
    Clear(m_forwardAxis);
    m_speedShare = 0.0f;
    m_unk0xc0 = 0.0f;

    unsigned char color[4];

    color[2] = g_gameIni.GetInt("Physics", "DirtColorBlue", 0x10);
    color[1] = g_gameIni.GetInt("Physics", "DirtColorGreen", 0x60);
    color[0] = g_gameIni.GetInt("Physics", "DirtColorRed", 0x90);
    color[3] = 0;
    g_dirtColor = FindColor(g_track.GetPalette(), color);
}

// FUNCTION: RCRACERS 0x004238b0
void Target::Release()
{
    Vehicle* vehicle = (Vehicle*) this;

    if (vehicle->m_model) {
        ReleaseResource(vehicle->m_model);
        vehicle->m_model = 0;
    }
}

// FUNCTION: RCRACERS 0x004238d0
int Target::GetValue(int p_id)
{
    Vehicle* vehicle = (Vehicle*) this;

    int result = 0;

    switch (p_id) {
    case 306:
        result = (vehicle->m_unk0xc4 & 4) == 4;
        break;
    case 307:
        result = (vehicle->m_unk0xc4 & 8) == 8;
        break;
    case 308:
        result = (int) (m_position.x * 1000.0f);
        break;
    case 309:
        result = (int) (m_position.y * 1000.0f);
        break;
    case 310:
        result = (int) (m_position.z * 1000.0f);
        break;
    case 311:
        result = (int) (vehicle->m_velocity.x * 1000.0f);
        break;
    case 312:
        result = (int) (vehicle->m_velocity.y * 1000.0f);
        break;
    case 313:
        result = (int) (vehicle->m_velocity.z * 1000.0f);
        break;
    case 314:
        result = (int) (vehicle->m_spin.x * 180.0f * (1.0 / 3.14159265358979323846));
        break;
    case 315:
        result = (int) (vehicle->m_spin.y * 180.0f * (1.0 / 3.14159265358979323846));
        break;
    case 316:
        result = (int) (vehicle->m_spin.z * 180.0f * (1.0 / 3.14159265358979323846));
        break;
    case 317:
        result = vehicle->m_bubbleShockTime;
        break;
    case 318:
        result = vehicle->m_redShockTime;
        break;
    case 319:
        result = vehicle->m_shockTime;
        break;
    case 320:
        result = vehicle->m_spinTime;
        break;
    case 321:
        result = vehicle->GetData()->IsComputer();
        break;
    case 322:
        result = !vehicle->GetData()->IsComputer();
        break;
    case 323:
        result = g_vehicles.m_vehicles[m_index].IsImmune();
        break;
    }

    return result;
}

// FUNCTION: RCRACERS 0x00423a60
void Target::SetValue(int p_id, int p_value)
{
    Vehicle* vehicle = (Vehicle*) this;

    switch (p_id) {
    case 308:
        m_position.x = p_value * 0.001f;
        break;
    case 309:
        m_position.y = p_value * 0.001f;
        break;
    case 310:
        m_position.z = p_value * 0.001f;
        break;
    case 311:
        vehicle->m_velocity.x = p_value * 0.001f;
        break;
    case 312:
        vehicle->m_velocity.y = p_value * 0.001f;
        break;
    case 313:
        vehicle->m_velocity.z = p_value * 0.001f;

        if (vehicle->m_velocity.z > 0.0f) {
            vehicle->m_unk0xc4 |= 4;
        }
        break;
    case 314:
        vehicle->m_spin.x = (float) (p_value * (3.14159265358979323846 / 180.0));
        break;
    case 315:
        vehicle->m_spin.y = (float) (p_value * (3.14159265358979323846 / 180.0));
        break;
    case 316:
        vehicle->m_spin.z = (float) (p_value * (3.14159265358979323846 / 180.0));
        break;
    case 317:
        vehicle->Sink(p_value);
        break;
    case 318:
        vehicle->RedShock(p_value);
        break;
    case 319:
        vehicle->Shock(p_value);
        break;
    case 320:
        vehicle->Spin(p_value);
        break;
    }
}

// FUNCTION: RCRACERS 0x00423b90
void Vehicle::GetWheelOffset(int p_wheel, Vector3* p_offset)
{
    Set(*p_offset, 0.0f, 0.0f, 0.0f);

    if ((m_wheelContact & (1 << p_wheel)) == (1 << p_wheel) && m_unk0xf0[p_wheel]) {
        Vector3 up;

        up.x = m_matrix.m[4];
        up.y = m_matrix.m[5];
        up.z = m_matrix.m[8];
        Multiply(up, 0.25f);
        p_offset->x = up.x;
        p_offset->y = up.y;
        p_offset->z = up.z;
    }
}

// FUNCTION: RCRACERS 0x00423c20
void Vehicle::GetSteering(Vector3* p_offset)
{
    p_offset->y = m_unk0xd8;
    p_offset->z = 0.7853982f;

    if (m_type == 2) {
        p_offset->z = 0.3926991f;
    }

    p_offset->z = m_load.y * p_offset->z;
    p_offset->x = p_offset->z * -0.5f;
}

// the matrix turned the other way around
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

// FUNCTION: RCRACERS 0x00423c60
void Vehicle::GetCorners(Vector3* p_corners)
{
    Matrix3 matrix = m_matrix;

    SwapAxes(matrix);

    for (int i = 0; i < 4; i++) {
        CarType* type = m_carType;

        Transform(type->m_corners[i], matrix, *p_corners);

        Vector3& corner = *p_corners;
        float localX = corner.x;
        corner.x = ((localX + m_position.x));
        corner.y += m_position.y;
        float worldZ = corner.z + m_position.z;
        corner.z = worldZ;
        ++p_corners;
    }
}

// FUNCTION: RCRACERS 0x00423d00
int Vehicle::IsMoving()
{
    if (Magnitude(m_velocity.x, m_velocity.y, m_velocity.z)
            > m_carType->m_motorTopSpeed[m_levels[2]] * m_carType->m_speed * g_route.m_frameTime * 0.1f
        && !(m_unk0xc4 & 0xc)) {
        return 1;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x00423d60
void Vehicle::SetThrottle(float p_throttle)
{
    if ((p_throttle > 0.0f) == (m_load.x > 0.0f)) {
        if (fabs(p_throttle) > fabs(m_load.x)) {
            float delta = p_throttle - m_load.x;

            m_load.x += Limit(delta, -m_carType->m_maxThrottleDelta, m_carType->m_maxThrottleDelta);
        } else {
            m_load.x = p_throttle;
        }
    } else {
        m_load.x = Limit(p_throttle, -m_carType->m_maxThrottleDelta, m_carType->m_maxThrottleDelta);
    }
}

// FUNCTION: RCRACERS 0x00423e90
void Vehicle::SetWheel(float p_wheel)
{
    if ((p_wheel > 0.0f) == (m_load.y > 0.0f)) {
        if (fabs(p_wheel) > fabs(m_load.y)) {
            float delta = p_wheel - m_load.y;

            m_load.y += Limit(delta, -m_carType->m_maxWheelDelta, m_carType->m_maxWheelDelta);
        } else {
            m_load.y = p_wheel;
        }
    } else {
        m_load.y = Limit(p_wheel, -m_carType->m_maxWheelDelta, m_carType->m_maxWheelDelta);
    }
}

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

// FUNCTION: RCRACERS 0x00423fc0
void Vehicle::Reset()
{
    float gravity = ScaleGravity(-g_route.m_gravity) * 2.0f;

    m_unk0xc4 |= 4;
    m_velocity.z += gravity;
}

inline void Average(Vector3& p_result, const Vector3& p_a, const Vector3& p_b)
{
    p_result.x = (p_a.x + p_b.x) * 0.5f;
    p_result.y = (p_a.y + p_b.y) * 0.5f;
    p_result.z = (p_a.z + p_b.z) * 0.5f;
}

inline void Difference(Vector3& p_result, const Vector3& p_a, const Vector3& p_b)
{
    p_result.x = p_a.x - p_b.x;
    p_result.y = p_a.y - p_b.y;
    p_result.z = p_a.z - p_b.z;
}

inline void Subtract(Vector3& p_result, const Vector3& p_vector)
{
    p_result.x -= p_vector.x;
    p_result.y -= p_vector.y;
    p_result.z -= p_vector.z;
}

// FUNCTION: RCRACERS 0x00424010
void Vehicle::GetMatrix(Matrix3* p_matrix)
{
    Vector3 corners[4];

    GetCorners(corners);

    for (int i = 0; i < 4; i++) {
        corners[i].z = g_track.m_grid->GetHeight(corners[i]);
    }

    Vector3 front;
    Vector3 back;
    Vector3 ahead;
    Vector3 across;
    Vector3 above;

    Average(front, corners[0], corners[1]);
    Average(back, corners[3], corners[2]);
    Difference(ahead, front, back);
    across.Set(corners[0]);
    Reduce(across, corners[1]);
    Cross(above, ahead, across);
    Cross(across, above, ahead);
    Unit(ahead);
    Unit(across);
    Unit(above);
    p_matrix->SetColumn(0, ahead);
    p_matrix->SetColumn(1, across);
    p_matrix->SetColumn(2, above);
}

// these go three deep on purpose: it uses up the inline budget of VC6,
// so the SetColumn calls after them stay calls like in the original
inline float LengthOf(Vector3& p_vector)
{
    return p_vector.Length();
}

inline void Shrink(Vector3& p_vector)
{
    ScaleAxes(p_vector, Reciprocal(LengthOf(p_vector)));
}

inline void SetColumns(Matrix3& p_matrix, const Vector3& p_first, const Vector3& p_second, const Vector3& p_third)
{
    p_matrix.SetColumn(0, p_first);
    p_matrix.SetColumn(1, p_second);
    p_matrix.SetColumn(2, p_third);
}

inline void Assign(Vector2& p_result, const Vector2& p_vector)
{
    p_result.x = p_vector.x;
    p_result.y = p_vector.y;
}

inline void ToUnit(Vector3& p_vector)
{
    Shrink(p_vector);
}

inline void UnitAxis(Vector3& p_vector)
{
    ToUnit(p_vector);
}

// the counterpart of Matrix3::SetColumn
inline void GetColumn(const Matrix3& p_matrix, int p_column, Vector3& p_result)
{
    if (p_column == 0) {
        p_result.x = p_matrix.m[0];
        p_result.y = p_matrix.m[2];
        p_result.z = p_matrix.m[6];
    } else if (p_column == 1) {
        p_result.x = p_matrix.m[1];
        p_result.y = p_matrix.m[3];
        p_result.z = p_matrix.m[7];
    } else {
        p_result.x = p_matrix.m[4];
        p_result.y = p_matrix.m[5];
        p_result.z = p_matrix.m[8];
    }
}

// Cross with the second component taken in two steps: closer to the original in Vehicle::Tilt (97.44 %)
inline void CrossStepped(Vector3& p_result, const Vector3& p_a, const Vector3& p_b)
{
    p_result.x = p_a.y * p_b.z - p_a.z * p_b.y;

    float y = p_a.z;
    y *= p_b.x;
    p_result.y = y - p_a.x * p_b.z;

    p_result.z = p_a.x * p_b.y - p_a.y * p_b.x;
}

// the side axis has its own chain, as deep as UnitAxis: the original scales its y the other way round
inline void SideScale(Vector3& p_vector, float p_factor)
{
    ScaleValue(p_vector.x, p_factor);
    float factor = p_factor;
    p_vector.y *= factor;
    ScaleValue(p_vector.z, p_factor);
}

inline void SideShrink(Vector3& p_vector)
{
    SideScale(p_vector, Reciprocal(LengthOf(p_vector)));
}

inline void SideToUnit(Vector3& p_vector)
{
    SideShrink(p_vector);
}

inline void SideAxis(Vector3& p_vector)
{
    SideToUnit(p_vector);
}

// FUNCTION: RCRACERS 0x00424230
void Vehicle::Tilt(const Vector2& p_direction, float p_amount)
{
    Vector3 side;
    Vector3 forward;
    Vector3 up;

    GetColumn(m_matrix, 0, forward);
    GetColumn(m_matrix, 2, up);

    Vector2 offset;

    Assign(offset, p_direction);
    float start = offset.x;
    double x = start;
    float scaled = x;
    offset.x = (p_amount * scaled);
    offset.y = p_amount * offset.y;
    forward.x += offset.x;
    forward.y = ((offset.y + forward.y));  // the double parentheses change the x87 order in VC6
    Cross(side, up, forward);
    CrossStepped(up, forward, side);
    float factor = Reciprocal(forward.Length());

    forward.Scale(factor);
    SideAxis(side);
    UnitAxis(up);
    SetColumns(m_matrix, forward, side, up);
}

// turns the point (p_x, p_y) by the angle of these cosine and sine
inline void RotatePair(float& p_x, float& p_y, float p_cos, float p_sin)
{
    float x = p_x;

    p_x = x * p_cos - p_sin * p_y;
    p_y = p_cos * p_y + x * p_sin;
}

// FUNCTION: RCRACERS 0x004243d0
void Vehicle::Rotate(const float& p_angle)
{
    float angle = p_angle;
    float c = (float) cos(angle);
    float s = (float) sin(angle);

    RotatePair(m_matrix.m[0], m_matrix.m[1], c, s);

    // the second row is written out: the original adds its two products the other way round
    float x = m_matrix.m[2];
    m_matrix.m[2] = x * c - s * m_matrix.m[3];
    float turned = x * s;
    turned += c * m_matrix.m[3];
    m_matrix.m[3] = turned;

    RotatePair(m_matrix.m[6], m_matrix.m[7], c, s);
}

inline float Dot(const Vector3& p_a, const Vector3& p_b)
{
    return p_a.x * p_b.x + p_a.y * p_b.y + p_a.z * p_b.z;
}

struct GroundPlane {
    Vector3 normal;
    float distance;
};

inline int Volume(int p_value)
{
    return p_value >= 100 ? 100 : (p_value > 0 ? p_value : 0);
}

// the part of the dot product that lies in the ground plane
inline float Dot2(const Vector2& p_a, const Vector3& p_b)
{
    return p_a.x * p_b.x + p_a.y * p_b.y;
}

// the same as Normalize, all in float with x, z, y summed in this order
inline void NormalizePlane(Vector3& p_vector)
{
    float factor = 1.0f / (float) sqrt(p_vector.x * p_vector.x + p_vector.z * p_vector.z + p_vector.y * p_vector.y);

    p_vector.x *= factor;
    p_vector.y *= factor;
    p_vector.z *= factor;
}

// the same as Normalize, the sum taken in the order x, y, z
inline void NormalizeUp(Vector3& p_vector)
{
    double z = p_vector.z;
    double y = p_vector.y;
    double squared = p_vector.x * p_vector.x + y * y;

    squared += z * z;

    float factor = 1.0f / (float) sqrt(squared);

    p_vector.x *= factor;
    p_vector.y *= factor;
    p_vector.z *= factor;
}

// the same on the value itself
inline void ApplyGravityCheats(float& p_gravity)
{
    if ((g_cheats.m_flags & 0x200) == 0x200) {
        p_gravity *= 0.5f;
    }

    if ((g_cheats.m_flags & 0x400) == 0x400) {
        p_gravity = p_gravity + p_gravity;
    }
}

inline void Set(Vector2& p_vector, float p_x, float p_y)
{
    p_vector.x = p_x;
    p_vector.y = p_y;
}

// x and y only, for a vector whose third value is worked out afterwards
inline void CopyFlat(Vector3& p_to, const Vector3& p_from)
{
    *(Vector2*) &p_to = *(const Vector2*) &p_from;
}

// a wheel on the ground: the corner is lifted onto it and counts for the mean
inline void TakeCorner(Vector3& p_sum, Vector3& p_corner, float p_height, int& p_count)
{
    p_sum.x += p_corner.x;
    p_sum.y += p_corner.y;
    p_count++;
    p_corner.z = p_height;
    p_sum.z += p_height;
}

// FUNCTION: RCRACERS 0x00424450
void Vehicle::Ground()
{
    Vector3 corners[4];

    GetCorners(corners);

    int count = 0;
    float impact = 0.0f;
    float fall = 0.0f;
    float bump = 0.0f;
    Vector3 sum;
    Vector3 normal;

    Set(sum, 0.0f, 0.0f, 0.0f);

    for (int i = 0; i < 4; i++) {
        float height = g_track.m_grid->GetHeight(corners[i]);

        if (!(m_wheelContact & (1 << i))) {
            if (corners[i].z <= height) {
                float depth = height - corners[i].z;

                m_wheelContact |= 1 << i;

                if (depth > bump) {
                    bump = depth;
                }

                TakeCorner(sum, corners[i], height, count);

                float gravity = -g_route.m_unk0x10f0;

                ApplyGravityCheats(gravity);

                float shock = g_route.m_frameTime * gravity;

                shock *= m_carType->m_shocksShock[m_levels[1]];
                shock *= m_carType->m_shocks;

                g_track.m_grid->GetNormal(corners[i], &normal);

                const Vector3& corner = m_carType->m_corners[i];
                // where the corner is, and as third value how fast the car rises
                Vector3 lever;

                Set(lever, corner.x, corner.y, m_velocity.z);

                Vector3 velocity;

                CopyFlat(velocity, m_velocity);
                velocity.z = lever.y * m_spin.x + lever.z - lever.x * m_spin.y;

                float speed = -Dot(normal, velocity);

                if (speed > shock) {
                    float force = speed - shock;

                    force *= m_carType->m_shocksCor[m_levels[1]] * m_carType->m_landingCor;

                    if (impact < force) {
                        impact = force;
                    }
                }

                float strength = (float) fabs(speed);

                if (strength > fall) {
                    fall = strength;
                }
            }
        } else if (corners[i].z <= height) {
            float depth = height - corners[i].z;

            if (depth > bump) {
                bump = depth;
            }

            TakeCorner(sum, corners[i], height, count);
        } else {
            m_wheelContact &= ~(1 << i);
        }

        TouchPart(g_track.m_grid->GetType(corners[i]));
    }

    if (GetData()->IsHuman() && fall > 0.1f) {
        SoundParams params = g_singleSound;

        params.m_volume = Volume((int) (fall * 100.0f));
        StartSound(g_landingSounds[g_random.Step() % 5], &params);
    }

    if (count > 0) {
        float number = (float) count;

        sum.x /= number;
        sum.y /= number;
        sum.z /= number;
    } else {
        sum.x = m_position.x;
        sum.y = m_position.y;
        sum.z = m_position.z;
    }

    g_track.m_grid->GetNormal(sum, &normal);

    if (impact > 0.0f) {
        m_velocity.z = impact;
    }

    Vector3 up;

    GetColumn(m_matrix, 2, up);

    float dot = Dot(up, normal);

    if (dot > 0.5f && Dot(normal, m_velocity) < 0.0f) {
        bool left = (m_wheelContact & 1) == 1 || (m_wheelContact & 2) == 2;
        bool right = (m_wheelContact & 8) == 8 || (m_wheelContact & 4) == 4;

        if (left && right) {
            m_spin.y = 0.0f;
        }

        bool front = (m_wheelContact & 1) == 1 || (m_wheelContact & 8) == 8;
        bool back = (m_wheelContact & 2) == 2 || (m_wheelContact & 4) == 4;

        if (front && back) {
            m_spin.x = 0.0f;
        }
    }

    Vector2 planar;

    Set(planar, m_velocity.x, m_velocity.y);

    if (count > 2) {
        float speed = -Dot2(planar, normal);

        m_velocity.z = max(speed, m_velocity.z);
    }

    if (dot > 0.0f) {
        Vector3 front;
        Vector3 back;
        Vector3 forward;
        Vector3 side;

        Average(front, corners[0], corners[1]);
        Average(back, corners[3], corners[2]);
        Difference(forward, front, back);
        Difference(side, corners[0], corners[1]);
        Cross(up, forward, side);
        Cross(side, up, forward);
        Normalize(forward);
        NormalizeForward(side);
        NormalizeUp(up);
        m_matrix.SetColumn(0, forward);
        m_matrix.SetColumn(1, side);
        m_matrix.SetColumn(2, up);

        if (!(m_unk0xc4 & 0x10) && m_wheelContact) {
            GroundPlane plane;

            Copy(plane.normal, up);
            NormalizePlane(plane.normal);
            plane.distance = -Dot(plane.normal, front);

            Vector3 point;
            Vector3& position = m_position;

            point.Set(position);

            // first how upright the plane stands, then how high it lies under the car
            double height;

            if ((float) (height = plane.normal.z) != 0.0f) {
                height = -(Dot(plane.normal, point) + plane.distance) / height;
                position.z = height + point.z;
            }

            if ((m_position.z > corners[0].z && m_position.z > corners[1].z && m_position.z > corners[3].z
                    && m_position.z > corners[2].z)
                || (m_position.z < corners[0].z && m_position.z < corners[1].z && m_position.z < corners[3].z
                    && m_position.z < corners[2].z)) {
                Average(m_position, front, back);
            }
        }
    } else {
        m_position.z += bump;
    }

    if ((m_unk0xc4 & 0x10) == 0x10) {
        m_unk0xc4 &= ~4;
        return;
    }

    if (m_wheelContact) {
        m_unk0xc4 &= ~0x24;

        if (Dot(normal, up) > 0.0f || up.z > 0.69f) {
            m_unk0xc4 &= ~8;
        } else if (!(m_unk0xc4 & 8)) {
            m_unk0xc4 |= 8;
            m_flipFrame = g_raceClock.m_frames;
        }
    } else {
        if ((GetData()->m_flags & 2) != 2 && (m_unk0xc4 & 4) == 0) {
            ScaleAxes(m_spin, 0.5f);

            if (!m_unk0x0c) {
                m_unk0xc4 |= 0x20;
            }
        }

        m_unk0xc4 |= 4;
    }
}

// FUNCTION: RCRACERS 0x00424df0
void Vehicle::Move()
{
    if ((m_unk0xc4 & 4) == 4) {
        Fly();
    } else if ((m_unk0xc4 & 8) == 8 || (m_unk0xc4 & 0x10) == 0x10) {
        Tumble();
    } else {
        switch (g_physicsMode) {
        case 0:
            Unk0x00425920();
            break;
        case 1:
            Unk0x004260f0();
            break;
        }
    }

    m_spin.x = Limit(m_spin.x, -0.5f, 0.5f);
    m_spin.y = Limit(m_spin.y, -0.5f, 0.5f);
    m_spin.z = Limit(m_spin.z, -0.5f, 0.5f);
}

inline void Shift(Vector3& p_position, const Vector3& p_way)
{
    p_position.x += p_way.x;
    p_position.y += p_way.y;
    p_position.z += p_way.z;
}

// gravity pulls less hard on the way up
inline float Lighter(float p_gravity, float p_speed)
{
    return p_speed > 0.0f ? p_gravity * 0.69f : p_gravity;
}

// FUNCTION: RCRACERS 0x00424ee0
void Vehicle::Fly()
{
    if ((m_unk0xc4 & 1) == 1) {
        m_unk0xc4 |= 0x20;
    }

    m_unk0xc4 &= ~8;

    if (!(m_unk0xc4 & 0x20)) {
        float frameTime = g_route.m_frameTime;
        float thrust = m_carType->m_motorTopSpeed[m_levels[2]] * m_carType->m_speed * frameTime;

        if ((g_cheats.m_flags & 0x20) == 0x20) {
            thrust = thrust + thrust;
        }

        if ((GetData()->m_flags & 2) == 2) {
            bool behind = false;

            for (unsigned int i = 0; i < g_views.m_count; i++) {
                Vehicle* other = &g_vehicles.m_vehicles[i];

                unsigned int rank = other->m_rank;

                if (rank > GetData()->GetVehicle()->m_rank && other->GetData()->IsHuman()) {
                    behind = true;
                }
            }

            if (behind == true) {
                if (!m_unk0x0c) {
                    thrust *= g_route.m_easyComputerSlowDown;
                } else {
                    thrust *= g_route.m_computerSlowDown;
                }
            }
        } else {
            bool ahead = false;

            for (unsigned int i = 0; i < g_views.m_count; i++) {
                Vehicle* other = &g_vehicles.m_vehicles[i];

                unsigned int rank = other->m_rank;

                if (rank < GetData()->GetVehicle()->m_rank && other->GetData()->IsHuman()) {
                    ahead = true;
                }
            }

            if (ahead == true) {
                if (!m_unk0x0c) {
                    thrust *= g_route.m_easyHumanSpeedUp;
                } else {
                    thrust *= g_route.m_humanSpeedUp;
                }
            }
        }

        float force = thrust * m_load.x;

        if (force < 0.0f) {
            force *= m_carType->m_reverseSpeed;
        }

        if ((m_unk0xc4 & 1) == 1) {
            force = thrust + thrust;
        }

        if (m_bubbleShockTime > 0) {
            force *= 0.5f;
        }

        if (m_redShockTime > 0) {
            force *= 0.1f;
        }

        if (m_shockTime > 0) {
            force *= 0.1f;
        }

        if (m_unk0x108) {
            force = (m_unk0x108 + 100.0f) * force * 0.01f;
        }

        float limit = m_carType->m_motorAccel[m_levels[2]] * m_carType->m_accel * frameTime * frameTime;
        float diff = force - m_speed;
        float delta = Limit(diff, -limit, limit);

        m_spin.y += (float) (delta * (3.14159265358979323846 * 0.02f));
        m_speed += delta;
    }

    Matrix3 matrix = m_matrix;
    Matrix3 rotation;

    rotation.SetRotation(m_spin);

    Multiply(matrix, rotation, m_matrix);
    float gravity = ScaleGravity(g_route.m_gravity);

    if (m_velocity.z > 0.0f) {
        m_velocity.z += gravity * 0.69f;
    } else {
        m_velocity.z += gravity;
    }
    Shift(m_position, m_velocity);
}

inline void Divide(Vector3& p_vector, float p_divisor)
{
    p_vector.x /= p_divisor;
    p_vector.y /= p_divisor;
    p_vector.z /= p_divisor;
}

inline void Negate(Vector3& p_vector)
{
    p_vector.x = -p_vector.x;
    p_vector.y = -p_vector.y;
    p_vector.z = -p_vector.z;
}

inline void Negated(Vector3& p_vector, const Vector3& p_source)
{
    p_vector.Set(p_source);
    Negate(p_vector);
}

// FUNCTION: RCRACERS 0x004253a0
void Vehicle::Tumble()
{
    Vector3 friction;

    Negated(friction, m_velocity);

    float gravity = ScaleGravity(-g_route.m_unk0x10f0);
    float length = Length(friction);
    float limit = g_route.m_frameTime;

    limit *= m_carType->m_slidingFriction;
    limit *= gravity;

    if (length > limit) {
        friction.Scale(limit / length);
    }

    Shift(m_velocity, friction);

    Vector3 axis;

    axis.x = m_velocity.y;
    axis.y = -m_velocity.x;
    axis.z = 0.0f;

    if (m_carType->m_unk0x1ac > 0.0f) {
        Divide(axis, m_carType->m_unk0x1ac);
    }

    Vector3 in;

    in.x = axis.x;
    in.y = axis.y;
    in.z = axis.z;

    Transform(in, m_matrix, axis);
    Subtract(axis, m_spin);
    Multiply(axis, 0.69f);
    Shift(m_spin, axis);

    Matrix3 matrix = m_matrix;
    Matrix3 rotation;

    rotation.SetRotation(m_spin);

    Multiply(matrix, rotation, m_matrix);

    // no local for the elapsed time: with one VC6 gives it the register that holds zero in the original
    if ((int) (g_raceClock.m_frames - m_flipFrame) >= g_route.m_recoverTime) {
        Set(m_velocity, 0.0f, 0.0f, 0.0f);
        Set(m_spin, 0.0f, 0.0f, 0.0f);

        Vector3 direction;

        direction.Set(g_route.GetPoint(m_waypoint, 0.0f));
        direction.x -= m_position.x;
        direction.y -= m_position.y;
        direction.z = 0.0f;
        Unk0x004231a0(direction);
        m_wheelAngle.Clear();
        m_unk0xc4 = (m_unk0xc4 & ~0x18) | 0x20;
    } else if ((int) (g_raceClock.m_frames - m_flipFrame) >= g_route.m_turnoverTime) {
        m_unk0xc4 |= 0x10;
        Set(m_velocity, 0.0f, 0.0f, 0.0f);
        Set(m_spin, 0.0f, 0.0f, 0.0f);
        m_position.z += 12.0f / (g_route.m_recoverTime - g_route.m_turnoverTime);

        Quaternion from;

        from.FromMatrix(m_matrix);

        Vector3 direction;

        direction.Set(g_route.GetPoint(m_waypoint, 0.0f));
        direction.x -= m_position.x;
        direction.y -= m_position.y;
        direction.z = 0.0f;
        Unk0x004231a0(direction);

        Quaternion to;

        to.FromMatrix(m_matrix);
        from.Slerp(from, to, 1.0f / (g_route.m_recoverTime - (int) (g_raceClock.m_frames - m_flipFrame)));
        from.ToMatrix(m_matrix);
    }

    m_velocity.z += Lighter(ScaleGravity(g_route.m_gravity), m_velocity.z);
    Shift(m_position, m_velocity);
}

inline int LimitSteps(int p_value, int p_min, int p_max)
{
    return p_value >= p_max ? p_max : (p_value <= p_min ? p_min : p_value);
}

// only over the ground, z stays
inline void NormalizeGround(Vector3& p_vector)
{
    float factor = 1.0f / (float) sqrt(p_vector.x * p_vector.x + p_vector.y * p_vector.y);

    ScaleValue(p_vector.x, factor);
    ScaleValue(p_vector.y, factor);
}

inline void Times(Vector3& p_result, const Vector3& p_vector, float p_factor)
{
    p_result.x = p_vector.x * p_factor;
    p_result.y = p_vector.y * p_factor;
    p_result.z = p_vector.z;
    p_result.z *= p_factor;
}

// copy first, then scale: the factor is loaded after the part, like in the original
inline void CopyScaled(Vector3& p_result, const Vector3& p_vector, float p_factor)
{
    p_result.x = p_vector.x;
    p_result.x *= p_factor;
    p_result.y = p_vector.y;
    p_result.y *= p_factor;
    p_result.z = p_vector.z;
    p_result.z *= p_factor;
}

inline void Increase(float& p_value, float p_change)
{
    p_value = p_change + p_value;
}

inline bool IsFlat(float p_x, float p_y, float p_z)
{
    return fabs(p_x) < 0.000001 && fabs(p_y) < 0.000001 && fabs(p_z) < 0.000001;
}

// Normalize for a vector with z = 0, the terms in the order of the original
inline void Flatten(Vector3& p_vector)
{
    double x = p_vector.x;
    double y = p_vector.y;
    double squared = x * x + y * y;

    squared += p_vector.z * p_vector.z;

    float factor = 1.0f / (float) sqrt(squared);

    p_vector.x *= factor;
    p_vector.y *= factor;
    p_vector.z *= factor;
}

// FUNCTION: RCRACERS 0x00425920
void Vehicle::Unk0x00425920()
{
    m_unk0xc4 &= ~8;

    Vector3 dir;

    GetColumn(m_matrix, 0, dir);

    float forward = dir.y * m_velocity.y + dir.z * m_velocity.z + dir.x * m_velocity.x;
    float speed = m_carType->m_motorTopSpeed[m_levels[2]] * m_carType->m_speed * g_route.m_frameTime;

    if ((g_cheats.m_flags & 0x20) == 0x20) {
        speed = speed + speed;
    }

    if ((GetData()->m_flags & 2) == 2) {
        bool behind = false;

        for (unsigned int i = 0; i < g_views.m_count; i++) {
            Vehicle* other = &g_vehicles.m_vehicles[i];

            unsigned int rank = other->m_rank;

            if (rank > GetData()->GetVehicle()->m_rank && other->GetData()->IsHuman()) {
                behind = true;
            }
        }

        if (behind == true) {
            if (!m_unk0x0c) {
                speed *= g_route.m_easyComputerSlowDown;
            } else {
                speed *= g_route.m_computerSlowDown;
            }
        }
    } else {
        bool ahead = false;

        for (unsigned int i = 0; i < g_views.m_count; i++) {
            Vehicle* other = &g_vehicles.m_vehicles[i];

            unsigned int rank = other->m_rank;

            if (rank < GetData()->GetVehicle()->m_rank && other->GetData()->IsHuman()) {
                ahead = true;
            }
        }

        if (ahead == true) {
            if (!m_unk0x0c) {
                speed *= g_route.m_easyHumanSpeedUp;
            } else {
                speed *= g_route.m_humanSpeedUp;
            }
        }
    }

    speed *= m_load.x;

    if (m_unk0x108) {
        if (speed < 0.0f) {
            m_unk0x108 = -m_unk0x108;
        }

        speed += m_carType->m_motorTopSpeed[m_levels[2]] * m_carType->m_speed * LimitSteps(m_unk0x108, -90, 90) *
                 g_route.m_frameTime * 0.01f;
    }

    float grip = m_carType->m_turning * 0.5f;
    float change = -(grip * m_load.y);

    if (!(m_unk0xc4 & 2)) {
        float limit = m_carType->m_motorTopSpeed[m_levels[2]] * m_carType->m_speed * g_route.m_frameTime * 0.02f;
        float squared = forward * forward;

        if (squared < limit) {
            change *= squared / limit;
        }
    }

    if (forward < 0.0f) {
        change = -change;
    }

    float most = grip * 0.06666667f;

    change -= m_spin.z;
    change = Limit(change, -most, most);
    Increase(m_spin.z, change);
    m_spin.x = 0.0f;
    m_spin.y = 0.0f;

    Matrix3 matrix = m_matrix;
    Matrix3 rotation;

    rotation.SetRotation(m_spin);

    Multiply(matrix, rotation, m_matrix);

    Vector3 along;
    Vector3 side;

    Times(along, dir, forward);
    Copy(side, m_velocity);
    Subtract(side, along);

    if (fabs(speed) < 0.000001) {
        ScaleValue(along.x, 0.99f);
        ScaleValue(along.y, 0.99f);
    } else {
        float accel = (1.0f - Limit((float) fabs(m_load.y), 0.0f, 1.0f) * 0.75f) *
                      m_carType->m_motorAccel[m_levels[2]] * m_carType->m_accel * g_route.m_frameTime * g_route.m_frameTime;

        if (speed > forward) {
            if (forward + accel > speed) {
                CopyScaled(along, dir, speed);
            } else {
                Times(along, dir, forward + accel);
            }
        } else {
            if (forward - accel < speed) {
                CopyScaled(along, dir, speed);
            } else {
                Times(along, dir, forward - accel);
            }
        }
    }

    float damping = m_carType->m_traction;

    if (m_unk0x104) {
        damping += m_carType->m_traction * LimitSteps(m_unk0x104, -90, 90) * 0.01f;
    }

    float keep = Limit(1.0f - damping, 0.0f, 0.99f);
    if (IsFlat(dir.x, dir.y, 0.0f)) {
        ScaleAxes(side, keep);
    } else {
        dir.z = 0.0f;
        Flatten(dir);
        float part = Dot(side, dir);
        ScaleAxes(dir, part);
        Subtract(side, dir);
        ScaleAxes(side, keep);
        Shift(side, dir);
    }

    Shift(side, along);
    Copy(m_velocity, side);
    Shift(m_position, m_velocity);
}

// a vector turned where it is
inline void Turn(Vector3& p_vector, const Matrix3& p_matrix)
{
    Vector3 in;

    Copy(in, p_vector);
    Transform(in, p_matrix, p_vector);
}

// how far p_value moves to the end of -1 to 1 that p_amount points to
inline float Toward(const float& p_value, const float& p_amount)
{
    return (p_amount >= 0.0f ? (1.0f - p_value) * p_amount : -((-1.0f - p_value) * p_amount)) + p_value;
}

// between -p_limit and p_limit
inline float Within(float p_value, const float& p_limit)
{
    return p_value >= p_limit ? p_limit : (p_value <= -p_limit ? -p_limit : p_value);
}

inline float AtLeast(float p_value, float p_min)
{
    return p_value < p_min ? p_min : p_value;
}

inline Vector3 Scaled(const Vector3& p_vector, float p_factor)
{
    return MakeVector(p_vector.x * p_factor, p_vector.y * p_factor, p_vector.z * p_factor);
}

// the length of a vector, the result named like in Distance3d
inline float Size(const Vector3& p_vector)
{
    float result = (float) sqrt(p_vector.x * p_vector.x + p_vector.y * p_vector.y + p_vector.z * p_vector.z);

    return result;
}

// Matrix3::SetRotation for a wheel: the original had used up its inline budget, SetIdentity stays a call
__forceinline void SetSteer(Matrix3& p_matrix, const Vector3& p_angles)
{
    int axes = p_angles.x != 0.0f ? 3 : p_angles.y != 0.0f ? 2 : p_angles.z != 0.0f ? 1 : 0;

    switch (axes) {
    case 0:
#pragma inline_depth(0)
        p_matrix.SetIdentity();
#pragma inline_depth()
        break;
    case 1:
        {
            float angle = p_angles.z;

            p_matrix.m[1] = (float) sin(angle);
            p_matrix.m[0] = (float) cos(angle);
            p_matrix.m[2] = -p_matrix.m[1];
            p_matrix.m[3] = p_matrix.m[0];
            p_matrix.m[4] = p_matrix.m[5] = p_matrix.m[6] = p_matrix.m[7] = 0.0f;
            p_matrix.m[8] = 1.0f;
        }
        break;
    case 2:
    case 3:
        {
            float sx;
            float cx;
            float sy;
            float cy;
            float sz;
            float cz;

            SinCos(p_angles.x, sx, cx);
            SinCos(p_angles.y, sy, cy);
            SinCos(p_angles.z, sz, cz);

            float czcy = cz * cy;
            float szcy = sz * cy;
            float czsy = cz * sy;
            float szsy = sz * sy;

            p_matrix.m[0] = czcy - szsy * sx;
            p_matrix.m[1] = czsy * sx + szcy;
            p_matrix.m[4] = -(sy * cx);
            p_matrix.m[2] = -(sz * cx);
            p_matrix.m[3] = cz * cx;
            p_matrix.m[5] = sx;
            p_matrix.m[6] = szcy * sx + czsy;
            p_matrix.m[7] = szsy - czcy * sx;
            p_matrix.m[8] = cy * cx;
        }
        break;
    }
}

// the middle of two corners over the ground
inline void Middle(Vector2& p_result, const Vector3& p_a, const Vector3& p_b)
{
    p_result.x = p_a.x + p_b.x;
    p_result.y = p_a.y + p_b.y;
    p_result.x *= 0.5f;
    p_result.y *= 0.5f;
}

// the length of the slip: y and z stay on the FPU
inline float SlipSize(const Vector3& p_vector)
{
    double z = p_vector.z;
    double y = p_vector.y;
    float result = (float) sqrt((y * y + z * z) + p_vector.x * p_vector.x);

    return result;
}

// the other way of driving: every wheel has its own speed and grip
// FUNCTION: RCRACERS 0x004260f0
void Vehicle::Unk0x004260f0()
{
    m_unk0xc4 &= ~8;

    float frameTime = g_route.m_frameTime;
    Vector3 corners[4];

    GetCorners(corners);

    float top = m_carType->m_motorTopSpeed[m_levels[2]] * m_carType->m_speed * frameTime;

    if ((g_cheats.m_flags & 0x20) == 0x20) {
        top = top + top;
    }

    if ((GetData()->m_flags & 2) == 2) {
        bool behind = false;

        for (unsigned int i = 0; i < g_views.m_count; i++) {
            Vehicle* other = &g_vehicles.m_vehicles[i];

            unsigned int rank = other->m_rank;

            if (rank > GetData()->GetVehicle()->m_rank && other->GetData()->IsHuman()) {
                behind = true;
            }
        }

        if (behind == true) {
            if (!m_unk0x0c) {
                top *= g_route.m_easyComputerSlowDown;
            } else {
                top *= g_route.m_computerSlowDown;
            }
        }
    } else {
        bool ahead = false;

        for (unsigned int i = 0; i < g_views.m_count; i++) {
            Vehicle* other = &g_vehicles.m_vehicles[i];

            unsigned int rank = other->m_rank;

            if (rank < GetData()->GetVehicle()->m_rank && other->GetData()->IsHuman()) {
                ahead = true;
            }
        }

        if (ahead == true) {
            if (!m_unk0x0c) {
                top *= g_route.m_easyHumanSpeedUp;
            } else {
                top *= g_route.m_humanSpeedUp;
            }
        }
    }

    float force = top * m_load.x;

    if (force < 0.0f) {
        force *= m_carType->m_reverseSpeed;
    }

    if ((m_unk0xc4 & 1) == 1) {
        force = top + top;
    }

    if (m_bubbleShockTime > 0) {
        force *= 0.5f;
    }

    if (m_redShockTime > 0) {
        force *= 0.1f;
    }

    if (m_shockTime > 0) {
        force *= 0.1f;
    }

    if (m_unk0x108) {
        force = (m_unk0x108 + 100.0f) * force * 0.01f;
    }

    float limit = m_carType->m_motorAccel[m_levels[2]] * m_carType->m_accel * frameTime * frameTime;
    m_speed = Within(force - m_speed, limit) + m_speed;

    float steering = (float) (m_carType->m_turningRating * (3.14159265358979323846 * 0.005));

    if (m_type == 2) {
        steering *= 0.5f;
    }

    steering *= m_load.y;

    float sideways = Toward(m_carType->m_balance.x, m_unk0x64.x);
    float lengthways = Toward(m_carType->m_balance.y, m_unk0x64.y);
    Matrix3 matrix = m_matrix;
    Matrix3 inverse = m_matrix;
    float shares[4];

    float atFront = (lengthways + 1.0f) * 0.5f;
    float atRight = (sideways + 1.0f) * 0.5f;

    shares[0] = atRight * atFront;

    float atBack = (1.0f - lengthways) * 0.5f;

    shares[1] = atBack * atRight;

    float atLeft = (1.0f - sideways) * 0.5f;

    shares[3] = atLeft * atFront;
    shares[2] = atLeft * atBack;
    shares[0] += 0.25f;
    shares[1] += 0.25f;
    shares[2] += 0.25f;
    shares[3] += 0.25f;
    shares[0] *= 0.5f;
    shares[1] *= 0.5f;
    shares[2] *= 0.5f;
    shares[3] *= 0.5f;

    SwapAxes(inverse);

    Matrix3 steer[4];
    Matrix3 back[4];
    Matrix3 toCar[4];
    Matrix3 fromCar[4];
    Matrix3 rotation;
    int i;

    for (i = 0; i < 4; i++) {
        if (m_carType->m_drives[i] == true) {
            if (i == 0 || i == 1) {
                SetSteer(steer[i], MakeVector(0.0f, 0.0f, -steering));
            } else {
                SetSteer(steer[i], MakeVector(0.0f, 0.0f, steering));
            }
        } else {
#pragma inline_depth(0)
            steer[i].SetIdentity();
#pragma inline_depth()
        }

        back[i] = steer[i];
        SwapAxes(back[i]);
        Multiply(m_carType->m_inverses[i], steer[i], toCar[i]);
        Multiply(back[i], m_carType->m_rotations[i], fromCar[i]);
    }

    Vector3 velocity;
    Vector3 speeds[4];
    Vector3 angles;
    Vector3 slip;
    Vector3 spray;

    Transform(m_velocity, matrix, velocity);

    for (i = 0; i < 4; i++) {
        Transform(velocity, m_carType->m_rotations[i], speeds[i]);
    }

    for (i = 0; i < 4; i++) {
        speeds[i].y -= Size(m_carType->m_wheels[i])
                       * m_carType->m_rotationalInertiaMultiplier * m_spin.z;
        speeds[i].y = Limit(speeds[i].y, top * -2.0f, top + top);
    }

    for (i = 0; i < 4; i++) {
        Turn(speeds[i], toCar[i]);
    }

    float gravity = ScaleGravity(-g_route.m_unk0x10f0);
    Vector3 forces[4];
    bool skids[4];

    for (i = 0; i < 4; i++) {
        Copy(slip, speeds[i]);
        Negate(slip);

        if (m_carType->m_steers[i] == true) {
            slip.x = m_speed - speeds[i].x;

            if (force >= 0.0f && slip.x < 0.0f && m_carType->m_coastingDuration != 0.0f) {
                slip.x /= m_carType->m_coastingDuration;
            }
        } else {
            slip.x = 0.0f;
        }

        float grip = gravity * shares[i] * frameTime;

        grip *= i == 0 || i == 1 ? m_carType->m_tiresFront[m_levels[0]] * m_carType->m_frontWheelTraction
                                 : m_carType->m_tiresRear[m_levels[0]] * m_carType->m_rearWheelTraction;

        if (m_spinTime > 0) {
            grip = 0.0f;
        }

        if ((g_cheats.m_flags & 8) == 8) {
            grip = gravity * frameTime * 5.0f;
        } else if ((g_cheats.m_flags & 0x10) == 0x10) {
            grip *= 0.2f;
        }

        if (SlipSize(slip) > grip) {
            Vector3 point;

            Transform(m_carType->m_corners[i], inverse, point);
            Shift(point, m_position);

            spray.x = -slip.x;
            spray.y = -slip.y;
            spray.z = -slip.z;

            float squared = spray.z * spray.z + spray.x * spray.x + spray.y * spray.y;

            spray.z = (g_effectRandom.Step() % 5 + 5.0f) * 0.1f * (float) sqrt(squared);
            ScaleAxes(spray, (g_effectRandom.Step() % 5 + 5.0f) * 0.1f);

            unsigned int first = g_effectRandom.Step() % 200;
            unsigned int second = g_effectRandom.Step() % 200;
            unsigned int third = g_effectRandom.Step() % 200;
            Set(angles, (150.0f - second) * 0.005f, (100.0f - first) * 0.005f, (100.0f - third) * 0.005f);

// the original calls these, its inline budget was used up by here
#pragma inline_depth(0)
            rotation.SetRotation(angles);
#pragma inline_depth()
            Turn(spray, rotation);
            Turn(spray, inverse);
            g_particles.Add(point, spray, g_dirtColor);
            slip.Scale(grip * m_carType->m_kineticFrictionAdjust / SlipSize(slip));
            skids[i] = true;
        } else {
            skids[i] = false;
        }

        Copy(forces[i], slip);
        Shift(speeds[i], slip);
    }

    Vector3 old = velocity;
    Vector3 total = velocity;
    Vector3 spin = m_spin;
    Vector3 moved = m_velocity;
    Vector3 other = m_spin;

    for (i = 0; i < 4; i++) {
        Turn(speeds[i], fromCar[i]);
        Turn(forces[i], fromCar[i]);
    }

    float inertia = m_carType->m_momentOfInertia * m_carType->m_weight;

    for (i = 0; i < 4; i++) {
        spin.z -= Size(m_carType->m_wheels[i])
                  * forces[i].y * frameTime / AtLeast(inertia, 0.1f);
    }

    for (i = 0; i < 4; i++) {
        Turn(speeds[i], m_carType->m_inverses[i]);
        Turn(forces[i], m_carType->m_inverses[i]);
    }

    for (i = 0; i < 4; i++) {
        Vector3 part = forces[i];

        ScaleAxes(part, frameTime);
        Shift(total, part);
    }

    for (i = 0; i < 4; i++) {
        Turn(speeds[i], inverse);
        Turn(forces[i], inverse);
    }

    Vector3 oldCenter;
    Vector3 newCenter;

    Set(oldCenter, 0.0f, 0.0f, 0.0f);
    Set(newCenter, 0.0f, 0.0f, 0.0f);

    Vector2 ahead;
    Vector2 behind;

    Middle(ahead, corners[0], corners[1]);
    Middle(behind, corners[2], corners[3]);

    Vector2 heading;

    heading.x = ahead.x - behind.x;
    heading.y = ahead.y - behind.y;

    float before = (float) atan2(heading.y, heading.x);
    for (i = 0; i < 4; i++) {
        Shift(oldCenter, corners[i]);
        Shift(corners[i], speeds[i]);
        Shift(newCenter, corners[i]);
    }

    ScaleAxes(oldCenter, 0.25f);
    ScaleAxes(newCenter, 0.25f);
    Middle(ahead, corners[0], corners[1]);
    Middle(behind, corners[2], corners[3]);

    heading.x = ahead.x - behind.x;
    heading.y = ahead.y - behind.y;
    moved.x = newCenter.x - oldCenter.x;
    moved.y = newCenter.y - oldCenter.y;
    Turn(moved, matrix);

    float turned = (float) fmod(before - (float) atan2(heading.y, heading.x), 6.283185307179586);

    turned = (float) fmod(turned + 6.2831855f, 6.283185307179586);

    if (turned > 3.141592653589793) {
        turned -= 6.2831855f;
    }

    float share = Limit(Size(m_velocity) / (top * 0.3f), 0.0f, 1.0f);

    velocity = Scaled(total, share);

    float rest = 1.0f - share;

    Shift(velocity, Scaled(moved, rest));
    other.z = turned;
    m_spin = Scaled(spin, share);
    Shift(m_spin, Scaled(other, rest));

    if (m_spinTime <= 0) {
        m_spin.z = m_carType->m_rotationalInertiaDecay * m_spin.z;

        bool forward = velocity.x >= 0.0f;
        bool same = (m_spin.z > 0.0f) == (m_load.y > 0.0f);

        if (forward == same) {
            m_spin.z *= 1.0f - Limit(m_carType->m_straightWheelForce, 0.0f, 1.0f);
        } else if (fabs(m_load.y) < m_carType->m_straightWheelThresh) {
            float straight = (m_carType->m_straightWheelThresh - (float) fabs(m_load.y)) * m_carType->m_straightWheelForce
                             / m_carType->m_straightWheelThresh;

            m_spin.z *= 1.0f - Limit(straight, 0.0f, 1.0f);
        }
    }

    Matrix3 orientation = m_matrix;

    if (m_spinTime > 0) {
        Vector3 whirl = MakeVector(m_spin.x, m_spin.y, m_spin.z * 4.0f);

#pragma inline_depth(0)
        rotation.SetRotation(whirl);
        Multiply(orientation, rotation, m_matrix);
    } else {
        rotation.SetRotation(m_spin);
        Multiply(orientation, rotation, m_matrix);
    }
#pragma inline_depth()

    Transform(velocity, inverse, m_velocity);
    m_velocity.z += Lighter(ScaleGravity(g_route.m_gravity), m_velocity.z);
    Shift(m_position, m_velocity);

    float accel = m_carType->m_motorAccel[m_levels[2]] * m_carType->m_accel * frameTime * frameTime;
    Vector3 pull;

    Difference(pull, old, velocity);
    Divide(pull, accel);

    float length = Size(pull);

    if (length > 1.0f) {
        ScaleAxes(pull, 1.0f / length);
    }

    m_sideAxis.x = -pull.y;
    m_sideAxis.y = -pull.x;
    Subtract(pull, m_unk0x64);
    length = Size(pull);

    if (length > m_carType->m_maxWeightShift) {
        ScaleAxes(pull, m_carType->m_maxWeightShift / length);
    }

    Shift(m_unk0x64, pull);
}

// SYNTHETIC: RCRACERS 0x00427a20
// Matrix3::SetColumn

// the way over the ground in the direction the matrix points to
inline float Along(const Matrix3& p_matrix, const Vector3& p_way)
{
    Vector3 dir;

    GetColumn(p_matrix, 0, dir);
    return dir.x * p_way.x + dir.y * p_way.y;
}

// FUNCTION: RCRACERS 0x00427a70
void Vehicle::Unk0x00427a70()
{
    m_unk0xd8 +=
        (m_unk0xc4 & 4) != 4 ? Along(m_matrix, m_velocity) : m_speed;

    float share = Magnitude(m_velocity.x, m_velocity.y, m_velocity.z) /
                  (m_carType->m_motorTopSpeed[m_levels[2]] * m_carType->m_speed * g_route.m_frameTime);

    // each break leaves before the wheels get their new random bits
    do {
        if (share < 1.0f) {
            if (share > 0.0f && share > 0.1f) {
                if (share <= 0.5f && !(g_raceClock.m_frames & 1)) {
                    break;
                }
            } else {
                for (int k = 0; k < 4; k++) {
                    m_unk0xf0[k] = 0;
                }
                break;
            }
        }

        for (int i = 0; i < 4; i++) {
            m_unk0xf0[i] = g_random.Step() & 1;
        }
    } while (0);
}
