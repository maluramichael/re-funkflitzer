// The engine and tyre sounds of the vehicles
// NO-EH

#include "math/vector3.h"
#include "sim/cartype.h"
#include "sim/race.h"
#include "sim/sounds.h"
#include "sim/track.h"

#include <math.h>

#define LIMIT(value, low, high) ((value) >= (high) ? (high) : (value) <= (low) ? (low) : (value))
// a at 0, b at 1
#define BLEND(x, a, b) ((x) <= 0.0f ? (a) : (x) >= 1.0f ? (b) : (a) - (int) ((x) * (float) ((a) - (b))))

extern int g_engineVolume; // 0x10da938, percent, 0 = no engine sounds

// the sound of one vehicle, name invented, SIZE 0x28
struct EngineSound {
    EngineSound() {}

    int Start();
    int Stop();
    void SetPosition(const Vector3& p_position);
    // all three return the value that is played now
    float SetRpm(float p_rpm);
    float SetSideLoad(float p_load);
    float SetPush(float p_push);
    void Update();

    char m_unk0x00;
    bool m_running;     // 0x01
    Vector3 m_position; // 0x04
    float m_rpm;        // 0x10, -1 to 1
    float m_sideLoad;   // 0x14, -1 to 1
    float m_push;       // 0x18, forward load
    float m_nextRpm;    // 0x1c
    float m_nextSideLoad; // 0x20
    float m_nextPush;   // 0x24
};

extern SoundParams g_singleSound; // 0x4691f0, in shell/soundfx.cpp

// GLOBAL: RCRACERS 0x00471a68
EngineSound g_engineSounds[4];

// SYNTHETIC: RCRACERS 0x0040c2f0
// $E3

// SYNTHETIC: RCRACERS 0x0040c300
// $E2

// SYNTHETIC: RCRACERS 0x0040c310
// `vector constructor iterator'

// FUNCTION: RCRACERS 0x0040c340
int EngineSound::Start()
{
    m_running = true;
    Update();
    return 1;
}

// FUNCTION: RCRACERS 0x0040c350
int EngineSound::Stop()
{
    m_running = false;
    StopSound(0xbda);
    StopSound(0xbd9);
    StopSound(0xbdd);
    return 1;
}

// FUNCTION: RCRACERS 0x0040c380
void EngineSound::SetPosition(const Vector3& p_position)
{
    m_position.x = p_position.x;
    m_position.y = p_position.y;
    m_position.z = p_position.z;
}

// FUNCTION: RCRACERS 0x0040c3a0
float EngineSound::SetRpm(float p_rpm)
{
    m_nextRpm = LIMIT(p_rpm, -1.0f, 1.0f);
    return m_rpm;
}

// FUNCTION: RCRACERS 0x0040c3f0
float EngineSound::SetSideLoad(float p_load)
{
    m_nextSideLoad = LIMIT(p_load, -1.0f, 1.0f);
    return m_sideLoad;
}

// FUNCTION: RCRACERS 0x0040c440
float EngineSound::SetPush(float p_push)
{
    m_nextPush = p_push;
    return m_push;
}

// FUNCTION: RCRACERS 0x0040c450
void EngineSound::Update()
{
    if (m_running && g_engineVolume) {
        float change = m_nextPush - m_push;
        float push = m_nextPush;
        m_push = push;
        m_rpm = m_nextRpm;
        m_sideLoad = m_nextSideLoad;
        if (fabs(change) >= 0.2f && fabs(push) >= 0.2f && IsSoundIdle(0xbdd)) {
            int volume = (int) (GetLoudness(m_position) * 0.7f);
            if (volume > 0) {
                SoundParams params = g_singleSound;
                params.m_volume = volume;
                StartSound(0xbdd, &params);
            }
        }
    }
}

// FUNCTION: RCRACERS 0x0040c520
void StartEngineSound(int p_vehicle)
{
    g_engineSounds[p_vehicle].Start();
}

// FUNCTION: RCRACERS 0x0040c530
void StopEngineSound(int p_vehicle)
{
    g_engineSounds[p_vehicle].Stop();
}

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

inline float Dot(const Vector3& p_a, const Vector3& p_b)
{
    return p_a.x * p_b.x + p_a.y * p_b.y + p_a.z * p_b.z;
}

// FUNCTION: RCRACERS 0x0040c540
void UpdateEngineSound(int p_vehicle)
{
    EngineSound* sound = &g_engineSounds[p_vehicle];
    Vehicle* vehicle = &g_vehicles.m_vehicles[p_vehicle];
    const CarType* carType = &g_carTypes[vehicle->m_type];
    Vector3 forward;
    GetColumn(vehicle->m_matrix, 0, forward);
    float rpm = Dot(forward, vehicle->m_velocity)
        / (carType->m_motorTopSpeed[vehicle->m_levels[2]] * carType->m_speed * g_route.m_frameTime);
    rpm = LIMIT(rpm, -1.0f, 1.0f);
    float load = vehicle->m_load.x;
    float sideLoad = LIMIT(load, -1.0f, 1.0f);

    sound->SetRpm(rpm * 0.9);
    sound->SetSideLoad(sideLoad);
    float push = vehicle->m_load.y;
    sound->SetPush(push);
    sound->SetPosition(vehicle->m_position);
    sound->Update();
}

// FUNCTION: RCRACERS 0x0040c670
void UpdateEngineSounds()
{
    if (g_engineVolume) {
        float loudest = 0.0f;
        EngineSound* sound = g_engineSounds;
        for (int i = 0; i < 4; i++, sound++) {
            if (fabs(sound->m_sideLoad) >= 0.05f) {
                int loudness = GetLoudness(sound->m_position);
                float level = fabs(sound->m_rpm) * loudness * 0.01f;
                if (level > loudest) {
                    loudest = level;
                }
            }
        }

        // the volumes of the two engine loops
        int high;
        int low;
        if (loudest >= 0.15f) {
            high = BLEND(loudest, 75, 100);
            low = 0;
        } else {
            high = 0;
            low = 75;
        }

        SoundParams params = g_defaultSound;
        params.m_volume = high;
        UpdateSound(0xbda, &params);
        params.m_volume = low;
        UpdateSound(0xbd9, &params);
    }
}
