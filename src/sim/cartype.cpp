// the four kinds of car: their measures, their settings from the .ini and the ground mask
#define CARTYPE_CONSTRUCTORS
#include "chaos/graph/surface.h"
#include "chaos/io/inifile.h"
#include "math/rotation.h"
#include "sim/cartype.h"
#include "sim/grid.h"
#include "sim/race.h"
#include "sim/track.h"

#include <math.h>
#include <string.h>

// defined in stubs.cpp: a global with a constructor would add initializers to this file
extern IniFile g_gameIni;
extern Race g_race;

// g_route follows right behind (routeglobal.cpp), Track::Reload compares with the end of the array
// GLOBAL: RCRACERS 0x010d5088
CarType g_carTypes[4];

// SYNTHETIC: RCRACERS 0x0041c870
// $E3

// SYNTHETIC: RCRACERS 0x0041c880
// $E2

// FUNCTION: RCRACERS 0x0041c900
void InitCarTypes()
{
    g_carTypes[0].m_name = "buggy";
    g_carTypes[1].m_name = "stadium";
    g_carTypes[2].m_name = "monster";
    g_carTypes[3].m_name = "baja";

    for (int i = 0; i < 4; i++) {
        g_carTypes[i].m_steers[2] = 1;
        g_carTypes[i].m_steers[3] = 1;
        g_carTypes[i].m_drives[1] = 1;
        g_carTypes[i].m_drives[0] = 1;

        if (i == 2) {
            g_carTypes[i].m_steers[1] = 1;
            g_carTypes[i].m_steers[0] = 1;
            g_carTypes[i].m_drives[2] = 1;
            g_carTypes[i].m_drives[3] = 1;
        } else {
            g_carTypes[i].m_steers[1] = 0;
            g_carTypes[i].m_steers[0] = 0;
            g_carTypes[i].m_drives[2] = 0;
            g_carTypes[i].m_drives[3] = 0;
        }
    }
}

inline int ClampRating(int p_value)
{
    if (p_value >= 100) {
        return 100;
    }

    return p_value > 0 ? p_value : 0;
}

// FUNCTION: RCRACERS 0x0041c9a0
void CarType::LoadSettings()
{
    m_speedRating = g_gameIni.GetInt(m_name, "Speed", 50);
    m_accelRating = g_gameIni.GetInt(m_name, "Accel", 50);
    m_turningRating = g_gameIni.GetInt(m_name, "Turning", 50);
    m_shocksRating = g_gameIni.GetInt(m_name, "Shocks", 50);
    m_weightRating = g_gameIni.GetInt(m_name, "Weight", 50);
    m_tractionRating = g_gameIni.GetInt(m_name, "Traction", 50);

    int* rating = &m_speedRating;

    for (int i = 0; i < 6; i++) {
        rating[i] = ClampRating(rating[i]);
    }

    m_speed = m_speedRating * 0.876f;
    m_accel = m_accelRating * 3.96f;
    m_turning = m_turningRating * 0.0021f;
    m_shocks = m_shocksRating * 0.01f;
    m_weight = m_weightRating * 0.0075f + 0.25f;
    m_traction = m_tractionRating * 0.01f;

    if (g_race.m_mode == 2) {
        m_speed = g_gameIni.GetFloat("Physics", "RaceFriendSlowDown", 0.8f) * m_speed;
    }

    m_frontWheelTraction = g_gameIni.GetFloat(m_name, "FrontWheelTraction", 1.0f);
    m_rearWheelTraction = g_gameIni.GetFloat(m_name, "RearWheelTraction", 1.0f);
    m_momentOfInertia = g_gameIni.GetFloat(m_name, "MomentOfInertia", 5.0f);
    m_maxWeightShift = g_gameIni.GetFloat(m_name, "MaxWeightShift", 0.1f);
    m_kineticFrictionAdjust = g_gameIni.GetFloat(m_name, "KineticFrictionAdjust", 0.69f);
    m_rotationalInertiaMultiplier = g_gameIni.GetFloat(m_name, "RotationalInertiaMultiplier", 1.0f);
    m_rotationalInertiaDecay = g_gameIni.GetFloat(m_name, "RotationalInertiaDecay", 1.0f);
    m_coastingDuration = g_gameIni.GetFloat(m_name, "CoastingDuration", 100.0f);
    m_straightWheelThresh = g_gameIni.GetFloat(m_name, "StraightWheelThresh", 0.1f);
    m_straightWheelForce = g_gameIni.GetFloat(m_name, "StraightWheelForce", 0.1f);
    m_reverseSpeed = g_gameIni.GetFloat(m_name, "ReverseSpeed", 0.25f);
    m_vehicleCollideCor = g_gameIni.GetFloat(m_name, "VehicleCollideCOR", 0.5f);
    m_vehicleCollideXRoll = g_gameIni.GetFloat(m_name, "VehicleCollideXRoll", 2.0f);
    m_vehicleCollideYRoll = g_gameIni.GetFloat(m_name, "VehicleCollideYRoll", 2.0f);
    m_wallCollideCor = g_gameIni.GetFloat(m_name, "WallCollideCOR", 0.5f);
    m_wallCollideXRoll = g_gameIni.GetFloat(m_name, "WallCollideXRoll", 2.0f);
    m_wallCollideYRoll = g_gameIni.GetFloat(m_name, "WallCollideYRoll", 2.0f);
    m_landingCor = g_gameIni.GetFloat(m_name, "LandingCOR", 0.5f);
    m_landingXRotMult = g_gameIni.GetFloat(m_name, "LandingXRotMult", 1.0f);
    m_landingYRotMult = g_gameIni.GetFloat(m_name, "LandingYRotMult", 1.0f);
    m_slidingFriction = g_gameIni.GetFloat(m_name, "SlidingFriction", 0.7f);
    m_maxThrottleDelta = g_gameIni.GetFloat(m_name, "MaxThrottleDelta", 0.1f);
    m_maxWheelDelta = g_gameIni.GetFloat(m_name, "MaxWheelDelta", 0.1f);
    m_tiresFront[0] = g_gameIni.GetFloat(m_name, "TiresUpgrade0FrontTractionMult", 0.8f);
    m_tiresFront[1] = g_gameIni.GetFloat(m_name, "TiresUpgrade1FrontTractionMult", 0.85f);
    m_tiresFront[2] = g_gameIni.GetFloat(m_name, "TiresUpgrade2FrontTractionMult", 0.9f);
    m_tiresFront[3] = g_gameIni.GetFloat(m_name, "TiresUpgrade3FrontTractionMult", 0.95f);
    m_tiresFront[4] = g_gameIni.GetFloat(m_name, "TiresUpgrade4FrontTractionMult", 1.0f);
    m_tiresRear[0] = g_gameIni.GetFloat(m_name, "TiresUpgrade0RearTractionMult", 0.8f);
    m_tiresRear[1] = g_gameIni.GetFloat(m_name, "TiresUpgrade1RearTractionMult", 0.85f);
    m_tiresRear[2] = g_gameIni.GetFloat(m_name, "TiresUpgrade2RearTractionMult", 0.9f);
    m_tiresRear[3] = g_gameIni.GetFloat(m_name, "TiresUpgrade3RearTractionMult", 0.95f);
    m_tiresRear[4] = g_gameIni.GetFloat(m_name, "TiresUpgrade4RearTractionMult", 1.0f);
    m_shocksShock[0] = g_gameIni.GetFloat(m_name, "ShocksUpgrade0ShockMult", 0.8f);
    m_shocksShock[1] = g_gameIni.GetFloat(m_name, "ShocksUpgrade1ShockMult", 0.85f);
    m_shocksShock[2] = g_gameIni.GetFloat(m_name, "ShocksUpgrade2ShockMult", 0.9f);
    m_shocksShock[3] = g_gameIni.GetFloat(m_name, "ShocksUpgrade3ShockMult", 0.95f);
    m_shocksShock[4] = g_gameIni.GetFloat(m_name, "ShocksUpgrade4ShockMult", 1.0f);
    m_shocksCor[0] = g_gameIni.GetFloat(m_name, "ShocksUpgrade0CORMult", 1.0f);
    m_shocksCor[1] = g_gameIni.GetFloat(m_name, "ShocksUpgrade1CORMult", 0.9f);
    m_shocksCor[2] = g_gameIni.GetFloat(m_name, "ShocksUpgrade2CORMult", 0.8f);
    m_shocksCor[3] = g_gameIni.GetFloat(m_name, "ShocksUpgrade3CORMult", 0.7f);
    m_shocksCor[4] = g_gameIni.GetFloat(m_name, "ShocksUpgrade4CORMult", 0.6f);
    m_motorTopSpeed[0] = g_gameIni.GetFloat(m_name, "MotorUpgrade0TopSpeedMult", 0.8f);
    m_motorTopSpeed[1] = g_gameIni.GetFloat(m_name, "MotorUpgrade1TopSpeedMult", 0.85f);
    m_motorTopSpeed[2] = g_gameIni.GetFloat(m_name, "MotorUpgrade2TopSpeedMult", 0.9f);
    m_motorTopSpeed[3] = g_gameIni.GetFloat(m_name, "MotorUpgrade3TopSpeedMult", 0.95f);
    m_motorTopSpeed[4] = g_gameIni.GetFloat(m_name, "MotorUpgrade4TopSpeedMult", 1.0f);
    m_motorAccel[0] = g_gameIni.GetFloat(m_name, "MotorUpgrade0AccelMult", 0.8f);
    m_motorAccel[1] = g_gameIni.GetFloat(m_name, "MotorUpgrade1AccelMult", 0.85f);
    m_motorAccel[2] = g_gameIni.GetFloat(m_name, "MotorUpgrade2AccelMult", 0.9f);
    m_motorAccel[3] = g_gameIni.GetFloat(m_name, "MotorUpgrade3AccelMult", 0.95f);
    m_motorAccel[4] = g_gameIni.GetFloat(m_name, "MotorUpgrade4AccelMult", 1.0f);
}

inline void Set(Vector3& p_vector, float p_x, float p_y, float p_z)
{
    p_vector.x = p_x;
    p_vector.y = p_y;
    p_vector.z = p_z;
}

inline void Subtract(Vector3& p_result, const Vector3& p_vector)
{
    p_result.x -= p_vector.x;
    p_result.y -= p_vector.y;
    p_result.z -= p_vector.z;
}

// not a transpose: the pairs the original swaps
inline void SwapAxes(Matrix3& p_matrix)
{
    float v;
    v = p_matrix.m[1];
    p_matrix.m[1] = p_matrix.m[2];
    p_matrix.m[2] = v;
    v = p_matrix.m[4];
    p_matrix.m[4] = p_matrix.m[6];
    p_matrix.m[6] = v;
    v = p_matrix.m[5];
    p_matrix.m[5] = p_matrix.m[7];
    p_matrix.m[7] = v;
}

inline void Copy(Vector3& p_to, const Vector3& p_from)
{
    p_to.x = p_from.x;
    p_to.y = p_from.y;
    p_to.z = p_from.z;
}

// FUNCTION: RCRACERS 0x0041d110
void CarType::Init()
{
    m_length = 4.2836f;
    m_width = 3.9799f;
    Set(m_corners[0], 2.2927f, 2.0194f, 0.0f);
    Set(m_corners[1], 2.2927f, -1.9605f, 0.0f);
    Set(m_corners[3], -1.9909f, 2.0194f, 0.0f);
    Set(m_corners[2], -1.9909f, -1.9605f, 0.0f);

    int i;

    for (i = 0; i < 4; i++) {
        Vector3& corner = m_corners[i];
        corner.x *= 0.75f;
        corner.y *= 0.75f;
        corner.z *= 0.75f;
    }

    Set(m_balance, -0.5f, 0.0f, 0.25f);
    m_center.x = (m_corners[1].x - m_corners[2].x) * ((m_balance.x + 1.0f) * 0.5f) + m_corners[2].x;
    float width = m_corners[3].y - m_corners[2].y;
    m_center.y = ((m_balance.y + 1.0f) * 0.5f) * width + m_corners[2].y;
    m_center.z = (float) fabs(width) * m_balance.z;

    for (i = 0; i < 4; i++) {
        Copy(m_wheels[i], m_corners[i]);
        Subtract(m_wheels[i], m_center);
    }

    for (i = 0; i < 4; i++) {
        Vector3 angles;
        angles.x = angles.y = 0.0f;
        angles.z = (float) -atan2(m_wheels[i].y, m_wheels[i].x);
        m_inverses[i] = m_rotations[i].SetRotation(angles);
        SwapAxes(m_inverses[i]);
    }

    m_unk0x1ac = 2.3927f;

    int radius = (int) (g_track.m_grid->m_scale * 2.3927f);
    m_maskSize = radius * 2 + 1;

    if (m_maskSize > 21) {
        radius = 10;
        m_maskSize = 21;
    }

    unsigned char* pixels = g_screen.m_first.m_pixels;
    int screenWidth = g_screen.m_first.m_width;
    int height = g_screen.m_first.m_height;
    int pitch = g_screen.m_first.m_pitch;

    memset(m_mask, 0, sizeof(m_mask));
    g_screen.m_first.m_pixels = m_mask;
    g_screen.Create(m_maskSize, m_maskSize, m_maskSize);
    g_screen.FillCircle(radius, radius, radius, 1);
    g_screen.m_first.m_pixels = pixels;
    g_screen.Create(screenWidth, height, pitch);

    LoadSettings();
}
