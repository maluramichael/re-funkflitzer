// one vehicle of a race: input, rules of the race and drawing
#include "chaos/graph/bitmap.h"
#include "chaos/graph/palette.h"
#include "chaos/graph/surface.h"
#include "chaos/input/controlmap.h"
#include "chaos/io/inifile.h"
#include "chaos/misc/frameclock.h"
#include "chaos/misc/random.h"
#include "math/rotation.h"
#include "sim/cartype.h"
#include "sim/grid.h"
#include "sim/race.h"
#include "sim/scriptmath.h"
#include "sim/sounds.h"
#include "sim/track.h"
#include "sim/trackpart.h"
#include "sim/vehicle.h"
#include "sim/view.h"
#include "sim/vmodel.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

// defined in stubs.cpp: a global with a constructor would add initializers to this file
extern IniFile g_gameIni;
extern FrameClock g_raceClock;
extern Race g_race;
extern WeaponList g_weapons;
void UpdateEngineSound(int p_vehicle); // 0x40c540
void DoNothing(ModelData* p_model); // 0x4156b0
void SetForceVector(const Vector3& p_force); // 0x44d1b0

// GLOBAL: RCRACERS 0x010d73a8
ControlMap g_controls[4];

// SYNTHETIC: RCRACERS 0x0041dc40
// $E3

// SYNTHETIC: RCRACERS 0x0041dc50
// $E2

// behind g_controls, the loops over them end here; VC6 lays out .bss by a hash of the
// name, and this one lands there
// GLOBAL: RCRACERS 0x010d7da8
int g_signNo;

// GLOBAL: RCRACERS 0x010d7db0
Vehicles g_vehicles;

// SYNTHETIC: RCRACERS 0x0041dc70
// $E6

// SYNTHETIC: RCRACERS 0x0041dc80
// $E5

// GLOBAL: RCRACERS 0x010da94c
int g_drawVehicles;

// GLOBAL: RCRACERS 0x010da954
int g_forceFeedback;

// GLOBAL: RCRACERS 0x010da958
int g_digitalInput;

// debug views
// GLOBAL: RCRACERS 0x010da98c
int g_showBoxes;
// GLOBAL: RCRACERS 0x010da990
int g_showUnk0x010da990;
// GLOBAL: RCRACERS 0x010da994
int g_showControl;
// GLOBAL: RCRACERS 0x010da998
int g_showUnk0x010da998;

// GLOBAL: RCRACERS 0x010d7380
int g_openEnd; // not 0: the laps are only counted

// GLOBAL: RCRACERS 0x010d739c
unsigned int g_raceTime;

// GLOBAL: RCRACERS 0x010d73a0
int g_endDelay; // frames until the race ends

// the colours of the four vehicles, indices of g_fixedColorIndex
// GLOBAL: RCRACERS 0x0046a208
unsigned char g_vehicleColors[4] = {11, 15, 10, 12};

// GLOBAL: RCRACERS 0x0046a20c
char* g_rankNames[4] = {"first", "second", "third", "forth"};

// said to a player who has not moved for a while, defined at the end of the file
extern int g_lostSounds[2];

// what is said at the finish line
// GLOBAL: RCRACERS 0x00462f90
int g_badSounds[5] = {0xcdd, 0xcde, 0xcdf, 0xce0, 0xce1};
// GLOBAL: RCRACERS 0x00462fa4
int g_winSounds[8] = {0xccb, 0xccc, 0xccd, 0xcce, 0xccf, 0xcc8, 0xcc4, 0xcd0};
// GLOBAL: RCRACERS 0x00462fc4
int g_thirdSounds[5] = {0xcdd, 0xcde, 0xcdf, 0xce0, 0xce1};
// GLOBAL: RCRACERS 0x00462fd8
int g_lastSounds[3] = {0xce3, 0xce4, 0xce5};
// GLOBAL: RCRACERS 0x00462fe4
int g_closeSounds[2] = {0xcc9, 0xcca};
// GLOBAL: RCRACERS 0x00462fec
int g_firstSounds[8] = {0xccb, 0xccc, 0xccd, 0xcce, 0xccf, 0xcc8, 0xcc4, 0xcd0};

// what is said when few laps are left, the first entry is for the last one
struct LapSounds {
    unsigned int m_count;
    int m_sounds[4];
};

// GLOBAL: RCRACERS 0x0046300c
LapSounds g_lapSounds[7] = {
    {4, {0xc85, 0xc86, 0xc87, 0xc88}},
    {2, {0xc89, 0xc8a}},
    {1, {0xc8b}},
    {1, {0xc8c}},
    {1, {0xc8d}},
    {1, {0xc8e}},
    {1, {0xc8f}}
};

// a player with one of these names takes the lead under it
struct NameSounds {
    char* m_name;
    int m_sound;
    int m_other; // 0 = only one
};

// GLOBAL: RCRACERS 0x00463098
int g_leadSounds[2] = {0xca6, 0xcc5};

// GLOBAL: RCRACERS 0x004630a0
NameSounds g_nameSounds[] = {
    {"Jaz", 0xcab, 0xcac},
    {"Turlo", 0xcad, 0xcae},
    {"Cameron", 0xcaf},
    {"Rayla", 0xcb0},
    {"Ski", 0xcb1},
    {"Servo", 0xcb2, 0xcb3},
    {"Sarge", 0xcb4, 0xcb5},
    {"Ace", 0xcb6, 0xcb7},
    {"Cyberfish", 0xcb8},
    {"Racer XXL", 0xcb9},
    {"Endo", 0xcba, 0xcbb},
    {"Herb", 0xcbc},
    {"Louie", 0xcbd},
    {"Flash", 0xcbe},
    {"Tony", 0xcbf},
    {0}
};

// not a transpose: the pairs the original swaps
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

inline void Subtract(Vector2& p_result, const Vector2& p_vector)
{
    p_result.x -= p_vector.x;
    p_result.y -= p_vector.y;
}

inline void Add(Vector2& p_result, const Vector2& p_vector)
{
    p_result.x += p_vector.x;
    p_result.y += p_vector.y;
}

// FUNCTION: RCRACERS 0x0041dcc0
Vehicle::Vehicle()
{
    m_texture = 0;
    m_shadowTexture = 0;
    m_shadowModel = 0;
    m_unk0x464 = 0;
    m_unk0x470 = 0;
    m_unk0x474 = 0;
    m_throttleBleedWheelThresh = 1.0f;
    m_throttleBleedWheelAmount = 0.0f;
    m_maxThrottleAccel = 1.0f;
    m_dirToWheelRatio = 1.0f;
    m_cornerCutAmount = 0.0f;
    m_control = 0;
}

// FUNCTION: RCRACERS 0x0041dd70
int Vehicle::GetValue(int p_id)
{
    switch (p_id) {
    case 300:
        return m_index + 1;
    case 301:
        return GetData()->m_unk0x10;
    case 302:
        return m_lap;
    case 303:
        return GetData()->IsFinished();
    case 304:
        return (m_unk0x134 & 2) == 2;
    case 305:
        return (m_unk0x134 & 8) == 8;
    case 324:
        return m_rank;
    default:
        return Target::GetValue(p_id);
    }
}

// FUNCTION: RCRACERS 0x0041de40
void Vehicle::SetValue(int p_id, int p_value)
{
    switch (p_id) {
    case 304:
        if (p_value) {
            m_unk0x134 |= 2;
        } else {
            m_unk0x134 &= ~2;
        }
        break;
    case 305:
        if (p_value) {
            m_unk0x134 |= 8;
        } else {
            m_unk0x134 &= ~8;
        }
        break;
    default:
        Target::SetValue(p_id, p_value);
    }
}

// the winner of a lap race hears whether somebody is about to cross the line as well
inline int WinnerSound()
{
    for (unsigned int i = 0; i < g_views.m_count; i++) {
        Vehicle* other = &g_vehicles.m_vehicles[i];

        if (!other->GetData()->IsFinished() && other->m_lap == g_race.m_laps - 1
            && other->m_waypoint == g_route.m_count - 1) {
            return g_closeSounds[g_random.Step() & 1];
        }
    }

    return g_firstSounds[g_random.Step() & 7];
}

// FUNCTION: RCRACERS 0x0041deb0
void Vehicle::Finish()
{
    View* view = GetData();

    if (view->IsFinished()) {
        return;
    }

    unsigned int rank = 1;

    for (unsigned int i = 0; i < g_views.m_count; i++) {
        if (i != m_index) {
            Vehicle* other = &g_vehicles.m_vehicles[i];
            View* place = other->GetData();

            if (place->IsFinished()) {
                if (g_race.m_unk0x04 == 3 && place->m_unk0x20 > m_score) {
                    rank++;
                } else if (place->m_unk0x24 > m_lap
                    || (place->m_unk0x24 == m_lap && (unsigned int) place->m_unk0x20 < g_raceTime)) {
                    rank++;
                } else if (other->m_index < m_index && place->m_unk0x24 == m_lap && place->m_unk0x20 == g_raceTime) {
                    rank++;
                }
            } else if (g_race.m_unk0x04 == 0 && other->m_lap >= m_lap) {
                rank++;
            }
        }
    }

    if (m_rank != rank) {
        m_rank = rank;
    }

    view->m_flags |= 1;
    view->m_unk0x1c = m_rank;
    m_unk0x134 &= ~0x40;

    m_picture->m_poseFrame = 0;
    Set(m_picture->m_rotation, 0.0f, 0.0f, 0.0f);
    Set(m_picture->m_position, 0.0f, 0.0f, 0.0f);
    m_picture->m_flags |= 4;
    m_picture->Load("finish", g_rankNames[m_rank - 1], 0);

    switch (g_race.m_unk0x04) {
    case 3:
        view->m_unk0x20 = m_score;
        break;
    case 1:
        view->m_unk0x20 = g_raceTime;
        view->m_unk0x24 = g_race.m_laps;

        if (view->IsHuman()) {
            int sound = 0;

            if (m_rank > 1) {
                int gap = 0;

                Vehicle* other = g_vehicles.m_vehicles;

                for (unsigned int i = 0; i < g_views.m_count; i++, other++) {
                    if (other->m_rank == m_rank - 1) {
                        gap = view->m_unk0x20 - other->GetData()->m_unk0x20;
                        break;
                    }
                }

                if (m_rank == 3) {
                    if (g_random.Step() % 100 < 50) {
                        sound = g_thirdSounds[g_random.Step() % 5];
                    }
                } else if (m_rank == 4 && gap >= 180) {
                    if (g_random.Step() % 100 < 50) {
                        sound = g_lastSounds[g_random.Step() % 3];
                    }
                }
            } else {
                sound = WinnerSound();
            }

            StartSound(sound, 0);
            g_endDelay = 180;
        } else if (g_race.m_mode == 4) {
            g_endDelay = 180;
        }
        break;
    case 0:
        view->m_unk0x20 = g_raceTime;
        view->m_unk0x24 = m_lap;

        if (view->IsHuman()) {
            int sound = 0;

            if (m_rank > 1) {
                if (m_rank >= 3 && g_random.Step() % 100 < 50) {
                    sound = g_badSounds[g_random.Step() % 5];
                }
            } else {
                sound = g_winSounds[g_random.Step() & 7];
            }

            StartSound(sound, 0);
            g_endDelay = 180;
        }
        break;
    }
}

// FUNCTION: RCRACERS 0x0041e2b0
void Vehicle::CountLap()
{
    View* view = GetData();

    if (view->IsFinished()) {
        return;
    }

    m_lap++;

    if (g_race.m_unk0x04 == 1) {
        if (m_lap >= g_race.m_laps) {
            Finish();
        } else if ((view->m_flags & 2) == 2) {
            StartSoundAt(0xbb9, m_position, 0);
        } else {
            int left = g_race.m_laps - m_lap;

            m_picture->m_poseFrame = 0;
            Set(m_picture->m_rotation, 0.0f, 0.0f, 0.0f);
            Set(m_picture->m_position, 0.0f, 0.0f, 0.0f);
            m_picture->m_flags |= 4;

            if (left == 1) {
                m_picture->Load("lap", "lap_fin", 0);
            } else {
                char name[20];

                if (m_lap + 1 <= 10) {
                    sprintf(name, "lap_%02d", m_lap + 1);
                } else {
                    strcpy(name, "lap");
                }

                m_picture->Load("lap", name, 0);
            }

            StartSound(left == 1 ? 0xbbb : 0xbb9, 0);

            if ((left == 1 || m_lap == g_race.m_laps / 3 || m_lap == g_race.m_laps / 2) && left >= 1 && left <= 7) {
                LapSounds* sounds = &g_lapSounds[left - 1];
                unsigned int count = sounds->m_count;
                StartSound(sounds->m_sounds[g_random.Step() % count], 0);
            }
        }
    } else if (g_race.m_unk0x04 == 0) {
        if (g_openEnd == 0) {
            Finish();
        } else if ((view->m_flags & 2) == 2) {
            StartSoundAt(0xbb9, m_position, 0);
        } else {
            StartSound(0xbb9, 0);
        }
    }

    if (view->IsHuman() && g_race.m_mode != 2) {
        Vehicle* leader = view->GetVehicle();

        Vehicle* other = g_vehicles.m_vehicles;

        for (unsigned int i = 0; i < g_views.m_count; i++, other++) {
            if (other->GetData()->IsFinished()) {
                leader = 0;
                goto done;
            }

            if (other->m_rank < leader->m_rank) {
                leader = other;
            }
        }

        if (leader && leader != g_leader) {
            if (leader == this) {
                StartSound(g_leadSounds[g_random.Step() & 1], 0);
            } else {
                View* place = leader->GetData();

                for (int i = 0; g_nameSounds[i].m_name; i++) {
                    if (_strcmpi(place->m_name, g_nameSounds[i].m_name) == 0) {
                        if ((g_random.Step() & 1) && g_nameSounds[i].m_other) {
                            StartSound(g_nameSounds[i].m_other, 0);
                        } else {
                            StartSound(g_nameSounds[i].m_sound, 0);
                        }

                        break;
                    }
                }
            }

        }

    done:
        g_leader = leader;
    }
}

// FUNCTION: RCRACERS 0x0041e5e0
void Vehicle::EnterPart(int p_part)
{
    TrackPart* part = g_trackParts.Get(p_part);

    if (part && part->m_unk0x14) {
        g_tasks.m_tasks[part->m_unk0x14].Start();
    }

    switch (g_race.m_unk0x04) {
    case 3:
        if (p_part == g_route.m_scorePart) {
            m_unk0x134 |= 4;
        }
        break;
    case 0:
    case 1:
        if (p_part == g_route.m_points[m_waypoint]) {
            if ((m_unk0x134 & 0x40) == 0x40) {
                m_unk0x134 &= ~0x40;
                m_picture->Clear();
            }

            m_progressFrame = g_raceClock.m_frames;
            m_driveFrame = g_raceClock.m_frames;
            m_previousWaypoint = m_waypoint;
            m_waypoint++;

            if ((unsigned int) m_waypoint >= (unsigned int) g_route.m_count) {
                m_waypoint = g_route.m_loop;
                CountLap();
            }
        }
        break;
    }
}

// FUNCTION: RCRACERS 0x0041e6d0
void Vehicle::LoadAI(int p_unused)
{
    m_aiThrottle = g_gameIni.GetFloat("AI", "AIThrottle", 1.0f);
    m_aiDelay = g_gameIni.GetInt("AI", "AIDelay", 0);
    m_unk0x464 = 0;
    m_unk0x470 = 0;
    m_unk0x474 = 0;
    LoadDriving(&g_gameIni, "AI");
}

// FUNCTION: RCRACERS 0x0041e750
void Vehicle::LoadDriving(IniFile* p_ini, const char* p_section)
{
    m_throttleBleedWheelThresh =
        p_ini->GetFloat(p_section, "ThrottleBleedWheelThresh", m_throttleBleedWheelThresh);
    m_throttleBleedWheelAmount =
        p_ini->GetFloat(p_section, "ThrottleBleedWheelAmount", m_throttleBleedWheelAmount);
    m_maxThrottleAccel = p_ini->GetFloat(p_section, "MaxThrottleAccel", m_maxThrottleAccel);
    m_dirToWheelRatio = p_ini->GetFloat(p_section, "DirToWheelRatio", m_dirToWheelRatio);
    m_cornerCutAmount = p_ini->GetFloat(p_section, "CornerCutAmount", m_cornerCutAmount);
}

// FUNCTION: RCRACERS 0x0041e7f0
bool Vehicle::OnInput(const Message& p_message)
{
    GetData();
    m_unk0x134 &= ~0x10;

    ControlMessage* message;

    while ((message = g_controls[m_index].NextMessage()) != 0) {
        switch (message->m_control) {
        case 1:
            if (g_digitalInput) {
                m_throttle = (float) (message->m_value > 0.1f ? 1 : 0);
            } else {
                m_throttle = message->m_value;
            }
            break;
        case 2:
            if (g_digitalInput) {
                m_throttle = (float) (message->m_value > 0.1f ? -1 : 0);
            } else {
                m_throttle = -message->m_value;
            }
            break;
        case 3:
            if (g_digitalInput) {
                m_wheel = (float) (message->m_value > 0.1f ? -1 : 0);
            } else {
                m_wheel = -message->m_value;
            }
            break;
        case 4:
            if (g_digitalInput) {
                m_wheel = (float) (message->m_value > 0.1f ? 1 : 0);
            } else {
                m_wheel = message->m_value;
            }
            break;
        case 8:
            if (message->m_value == 1.0f) {
                Reset();
            }
            break;
        case 9:
            if (message->m_value == 1.0f) {
                m_unk0x134 |= 0x10;
            }
            break;
        case 10:
            if (message->m_value == 1.0f) {
                m_control = m_control == 0;
            }
            break;
        case 11:
            if (message->m_value == 1.0f) {
                m_control = 2;
            }
            break;
        }
    }

    return false;
}

inline void Copy(Vector2& p_to, const Vector3& p_from)
{
    p_to.x = p_from.x;
    p_to.y = p_from.y;
}

inline void Subtract(Vector2& p_to, const Vector3& p_from)
{
    p_to.x -= p_from.x;
    p_to.y -= p_from.y;
}

inline Vector2 Direction(const Vector3& p_to, const Vector3& p_from)
{
    Vector2 delta;
    delta.x = p_to.x;
    delta.y = p_to.y;
    delta.x -= p_from.x;
    delta.y -= p_from.y;
    return delta;
}

inline double Heading(const Vector3& p_to, const Vector3& p_from)
{
    return atan2(p_to.y - p_from.y, p_to.x - p_from.x);
}

inline double Heading2(Vector3 p_to, const Vector3& p_from)
{
    return atan2(p_to.y - p_from.y, p_to.x - p_from.x);
}

// FUNCTION: RCRACERS 0x0041e9f0
bool Vehicle::OnStep(const Message& p_message)
{
    bool wasOn = (m_unk0x134 & 4) == 4;

    if ((g_cheats.m_flags & 0x80) == 0x80) {
        m_unk0x134 |= 0x20;
        m_horn = true;
    } else if (m_horn == true) {
        m_unk0x134 &= ~0x20;
        m_horn = false;
    }

    m_unk0x134 &= ~4;

    float throttle = 0.0f;
    float wheel = 0.0f;
    bool fire = false;

    switch (m_control) {
    case 2:
        Think(&throttle, &wheel, &fire);

        if (fire == true) {
            m_unk0x134 |= 0x10;
        }
        break;
    case 1: {
        float length = (float) sqrt(m_wheel * m_wheel + m_throttle * m_throttle);
        if (length >= 1.0f) {
            length = 1.0f;
        } else if (length <= 0.0f) {
            length = 0.0f;
        }
        throttle = length;

        float angle = (float) asin(m_matrix.m[5]);
        float heading;

        if (!(fabs(angle - 90.0f) < 1e-6) && !(fabs(angle - -90.0f) < 1e-6)) {
            heading = atan2(m_matrix.m[3], -m_matrix.m[2]);
        } else {
            heading = atan2(m_matrix.m[0], m_matrix.m[1]);
        }

        float turn = atan2(m_wheel, -m_throttle) - heading;

        while (turn > 3.141592653589793) {
            turn -= 6.2831855f;
        }

        while (turn < -3.141592653589793) {
            turn += 6.2831855f;
        }

        turn = turn * 0.5f / m_carType->m_turning;

        if (turn >= 1.0f) {
            wheel = 1.0f;
        } else if (turn <= -1.0f) {
            wheel = -1.0f;
        } else {
            wheel = (float) turn;
        }
        break;
    }
    case 0:
        throttle = m_throttle;
        wheel = -m_wheel;
        break;
    }

    SetThrottle(throttle);
    SetWheel(wheel);

    if (!(m_unk0x134 & 8) && g_running) {
        Unk0x004234b0(0);
        UpdateEngineSound(m_index);
    } else {
        m_driveFrame = g_raceClock.m_frames;
    }

    m_pickup.Use((m_unk0x134 & 0x10) == 0x10);

    if (m_pickup.GetType() == 0 && (g_cheats.m_flags & 0x40) == 0x40 && !g_weapons.IsUsing(m_index)) {
        m_pickup.Set(2);
    }

    UpdateSway();
    UpdateEffects();

    if ((m_unk0x134 & 0x80) == 0x80 && (g_raceClock.m_flags & 8) && m_splash.Next()) {
        m_unk0x134 &= ~0x80;
    }

    View* view = GetData();

    if (!(m_unk0x134 & 0x40)) {
        if (!g_running) {
            m_progressFrame = g_raceClock.m_frames;
        }

        if (view->IsHuman() && !view->IsFinished() && g_raceClock.m_frames > m_progressFrame + 180) {
            m_picture->m_flags &= ~4;
            m_picture->m_poseFrame = 0;
            Set(m_picture->m_rotation, 0.0f, 0.0f, 0.0f);
            Set(m_picture->m_position, 0.0f, 0.0f, 0.0f);
            m_picture->Load("arrow", 0, 0);
            m_unk0x134 |= 0x40;
        }
    }

    if ((m_unk0x134 & 0x40) == 0x40) {
        if (g_raceClock.m_frames == m_progressFrame + 360 && m_load.x > 0.1f) {
            StartSound(g_lostSounds[g_random.Step() & 1], 0);
        }

        const Vector3* next = &g_route.GetPoint(m_waypoint, 0.0f);
        float ny = next->y;
        float x = next->x - m_position.x;
        float y = ny - m_position.y;
        double angle = atan2(y, x);

        Set(m_picture->m_rotation, 0.0f, 0.0f, (float) -angle);
        m_picture->m_position = m_position;
        m_picture->m_position.x += (float) cos(angle) * 4.0f;
        m_picture->m_position.y += (float) sin(angle) * 4.0f;
        m_picture->m_position.z += 3.0f;
    }

    if (m_picture->m_model) {
        unsigned int count = m_picture->m_model->GetFrameCount(1);

        if (g_raceClock.m_flags & 0x10) {
            m_picture->m_poseFrame++;

            if ((unsigned int) m_picture->m_poseFrame >= count) {
                if (view->IsFinished()) {
                    m_picture->m_poseFrame = 0x13;
                } else if ((m_unk0x134 & 0x40) == 0x40) {
                    m_picture->m_poseFrame = 1;
                } else {
                    m_picture->Clear();
                }
            }
        }
    }

    int part = g_trackParts.FindAt(m_position);

    if (part) {
        EnterPart(part);
    }

    m_pickup.Collect(&m_position);

    if (g_race.m_unk0x04 == 3) {
        if (wasOn) {
            if (!(m_unk0x134 & 4)) {
                StartSoundAt(0xbb9, m_position, 0);
                m_score -= 50;
            }
        } else {
            if (g_track.m_grid->GetType(m_position) == g_route.m_scorePart) {
                m_unk0x134 |= 4;
            } else {
                m_unk0x134 &= ~4;
            }
        }

        if (g_raceClock.m_frames % 60 == 0) {
            if ((m_unk0x134 & 4) == 4) {
                m_score += 10;
            } else {
                m_score--;
            }
        }
    }

    if (g_forceFeedback) {
        UpdateForces();
    }

    return false;
}

// The rear wheels get their own copies of Matrix3::SetRotation: the original had used up its inline budget here, so
// SetIdentity stays a call, and the two copies multiply the last element the other way round.
__forceinline void RotationButLast(Matrix3& p_matrix, const Vector3& p_angles, float& p_cy, float& p_cx)
{
    float sx;
    float sy;
    float sz;
    float cz;

    SinCos(p_angles.x, sx, p_cx);
    SinCos(p_angles.y, sy, p_cy);
    SinCos(p_angles.z, sz, cz);

    float czcy = cz * p_cy;
    float szcy = sz * p_cy;
    float czsy = cz * sy;
    float szsy = sz * sy;

    p_matrix.m[0] = czcy - szsy * sx;
    p_matrix.m[1] = czsy * sx + szcy;
    p_matrix.m[4] = -(sy * p_cx);
    p_matrix.m[2] = -(sz * p_cx);
    p_matrix.m[3] = cz * p_cx;
    p_matrix.m[5] = sx;
    p_matrix.m[6] = szcy * sx + czsy;
    p_matrix.m[7] = szsy - czcy * sx;
}

__forceinline void SetRearRotation(Matrix3& p_matrix, const Vector3& p_angles)
{
    int axes = p_angles.x != 0.0f ? 3 : p_angles.y != 0.0f ? 2 : p_angles.z != 0.0f ? 1 : 0;

    switch (axes) {
    case 0:
#pragma inline_depth(0)
        p_matrix.SetIdentity();
#pragma inline_depth()
        break;
    case 1:
        RotationZ(p_matrix, p_angles.z);
        break;
    case 2:
    case 3: {
        float cy;
        float cx;

        RotationButLast(p_matrix, p_angles, cy, cx);
        p_matrix.m[8] = cy * cx;
        break;
    }
    }
}

__forceinline void SetRollRotation(Matrix3& p_matrix, const Vector3& p_angles)
{
    int axes = p_angles.x != 0.0f ? 3 : p_angles.y != 0.0f ? 2 : p_angles.z != 0.0f ? 1 : 0;

    switch (axes) {
    case 0:
#pragma inline_depth(0)
        p_matrix.SetIdentity();
#pragma inline_depth()
        break;
    case 1:
        RotationZ(p_matrix, p_angles.z);
        break;
    case 2:
    case 3: {
        float cy;
        float cx;

        RotationButLast(p_matrix, p_angles, cy, cx);
        p_matrix.m[8] = cx;
        p_matrix.m[8] *= cy;
        break;
    }
    }
}

// FUNCTION: RCRACERS 0x0041efa0
bool Vehicle::OnDraw(const Message& p_message)
{
    if ((m_unk0x134 & 1) != 1 && (m_unk0x134 & 2) != 2) {
        bool visible = true;

        // with the horn on, a vehicle flickers
        if ((m_unk0x134 & 0x20) == 0x20 && (g_random.Step() & 1) && ((m_index + g_raceClock.m_frames) & 3) == 3) {
            visible = false;
        } else {
            DrawShadow();
        }

        for (int t = 0; t < 2; t++) {
            m_trails[t].Draw();
        }

        if ((m_unk0x134 & 0x80) == 0x80) {
            m_splash.Draw(m_splashPosition, 1);
        }

        if (visible && g_drawVehicles) {
            ModelTransform transform;
            transform.m_frame = 0;
            transform.m_position.x = m_position.x;
            transform.m_position.y = m_position.y;
            transform.m_position.z = m_position.z;
            transform.m_rotation = m_matrix;
            SwapAxes(transform.m_rotation);
            transform.m_shadow = 0;
            transform.m_color = g_fixedColorIndex[16];

            float up = m_matrix.m[8];

            if (up < 0.0f) {
                transform.m_position.z -= up * m_carType->m_unk0x1ac;
            }

            if ((m_unk0x134 & 0x20) == 0x20) {
                g_screen.m_stipple = 1;
            }

            g_screen.SetTexture((m_unk0x134 & 0x100) == 0x100 && m_shadowTexture ? m_shadowTexture->GetFrame(0)
                                                                              : m_texture->GetFrame(0));

            Vector3 steering;
            GetSteering(&steering);

            int count = m_model->m_partCount;

            for (int i = 1; i <= count; i++) {
                if (m_steeringPart == i) {
                    float angle = (float) atan2(m_sway.y, m_sway.x);

                    PartTransform part;
                    Set(part.m_offset, 0.0f, 0.0f, 0.0f);

                    Vector3 angles;
                    Set(angles, 0.0f, 0.0f, angle);
                    part.m_rotation.SetRotation(angles);

                    unsigned int frames = m_model->GetFrameCount(i);
                    float length = (float) sqrt(m_sway.x * m_sway.x + m_sway.y * m_sway.y);
                    int frame = Clamp((int) (fabs(length) * frames + 0.5), frames);
                    transform.m_frame = frame;
                    m_model->DrawPart(i, &transform, &part);
                    transform.m_frame = 0;
                } else if (m_wheelParts[0] == i || m_wheelParts[1] == i) {
                    PartTransform part;
                    GetWheelOffset(m_wheelParts[0] != i, &part.m_offset);

                    Vector3 angles;
                    Set(angles, steering.x, steering.y, steering.z);
                    part.m_rotation.SetRotation(angles);
                    m_model->DrawPart(i, &transform, &part);
                } else if (m_wheelParts[3] == i || m_wheelParts[2] == i) {
                    PartTransform part;
                    GetWheelOffset((m_wheelParts[3] == i) + 2, &part.m_offset);

                    if (m_type == 2) {
                        Vector3 angles;
                        Set(angles, steering.x, steering.y, -steering.z);
                        SetRearRotation(part.m_rotation, angles);
                    } else {
                        Vector3 angles;
                        Set(angles, 0.0f, steering.y, 0.0f);
                        SetRollRotation(part.m_rotation, angles);
                    }

                    m_model->DrawPart(i, &transform, &part);
                } else {
                    m_model->DrawPart(i, &transform, 0);
                }
            }

            g_screen.SetTexture(0);
            g_screen.m_stipple = 0;
        }

        if (m_control == 1) {
            Vector3 from;
            Set(from, m_wheel, m_throttle, 0.0f);
            Add(from, m_position);

            Vector3 to;
            Set(to, m_wheel, m_throttle, 0.0f);
            to.Scale(10.0f);
            to.Add(m_position);

            LinePoint start;
            LinePoint end;
            g_track.m_camera.ProjectPoint(from, &start);
            g_track.m_camera.ProjectPoint(to, &end);
            g_screen.DrawLine(*(Point*) &start, *(Point*) &end, g_fixedColorIndex[16]);
        }

        if (g_showBoxes) {
            DrawDebugBox();
        }

        // two empty functions of the original, folded into one by its linker
        if (g_showUnk0x010da990) {
            DoNothing((ModelData*) this);
        }

        if (g_showControl) {
            DrawDebugControl();
        }

        if (g_showUnk0x010da998) {
            DoNothing((ModelData*) this);
        }
    }

    return false;
}

// the way still to go to the next waypoint, as a share of the leg
inline float LegShare(const Vector3& p_position, const Vector2& p_from, const Vector3& p_next)
{
    float nextX = p_next.x;
    float nextY = p_next.y;
    float y = nextY - p_position.y;
    float x = nextX - p_position.x;
    float legY = nextY - p_from.y;
    float legX = nextX - p_from.x;
    return (float) sqrt(x * x + y * y) / (float) sqrt(legX * legX + legY * legY);
}

// FUNCTION: RCRACERS 0x0041fb90
void Vehicle::UpdateProgress()
{
    m_progress = m_lap * 1000.0f + (unsigned int) m_waypoint;

    if (g_route.m_count > 1) {
        int previous = m_waypoint - 1;

        if (previous < 0) {
            previous = g_route.m_count - 1;
        }

        const Vector2* last = (const Vector2*) &g_route.GetPoint(previous, 0.0f);
        Vector2 from = *last;
        float ratio = LegShare(m_position, from, g_route.GetPoint(m_waypoint, 0.0f));

        if (ratio >= 1.0f) {
            ratio = 1.0f;
        } else if (ratio <= 0.0f) {
            ratio = 0.0f;
        }

        m_progress += 1.0f - ratio;
    }
}

// FUNCTION: RCRACERS 0x0041fcc0
void Vehicle::DrawShadow()
{
    Matrix3 matrix;
    GetMatrix(&matrix);

    ModelTransform transform;
    transform.m_frame = 0;
    Set(transform.m_position, m_position.x, m_position.y, g_track.m_grid->GetHeight(m_position) + 0.1f);
    transform.m_rotation = matrix;
    SwapAxes(transform.m_rotation);
    transform.m_shadow = 1;

    int count = m_shadowModel->m_partCount;

    for (int i = 1; i <= count; i++) {
        m_shadowModel->DrawPart(i, &transform, 0);
    }
}

inline float Square(float p_value)
{
    float value = p_value;
    return value * value;
}

// FUNCTION: RCRACERS 0x0041fd80
void Vehicle::UpdateSway()
{
    Vector2 push;

    if ((m_unk0xc4 & 4) != 4 && g_running) {
        float side = m_load.x;
        double angle = atan2(-side, -m_load.y) + 1.5707963267948966;
        push.x = (float) cos(angle);
        push.y = (float) sin(angle);
        float length = (float) fabs(side);
        push.x *= length;
        float across = push.y;
        push.y = across * length;
    }
    else {
        push.x = 0.0f;
        push.y = 0.0f;
    }

    Subtract(push, m_sway);
    Subtract(push, m_swayVelocity);

    if (!(fabs(push.x) < 1e-6 && fabs(push.y) < 1e-6)) {
        float rawY = push.y;
        float pushX = push.x;
        float pushY = rawY;
        float scale = 0.04f / (float) sqrt(pushY * pushY + pushX * pushX);
        push.x *= scale;
        float y = push.y;
        push.y = y * scale;
    }

    Add(m_swayVelocity, push);
    Add(m_sway, m_swayVelocity);
}

// Multiply with a factor of double precision: the original keeps it on the FPU that way
inline void Scale(Vector3& p_vector, double p_factor)
{
    p_vector.x *= p_factor;
    p_vector.y *= p_factor;
    p_vector.z *= p_factor;
}

// FUNCTION: RCRACERS 0x0041fea0
void Vehicle::UpdateEffects()
{
    int surface = g_surfaces[g_track.m_grid->GetType(m_position)];

    if (surface == 2) {
        m_unk0x134 |= 0x100;
    } else {
        m_unk0x134 &= ~0x100;
    }

    if ((m_unk0xc4 & 4) != 4 && surface == 6) {
        float level = g_track.m_grid->GetHeight(g_track.m_grid->GetIndex(m_position)) + 2.0f;

        if (m_position.z < level) {
            if (!(m_unk0x134 & 0x80)) {
                if (GetData()->IsHuman()) {
                    StartSound(0xbea, 0);

                    if (g_random.Step() % 100 < 10) {
                        StartSound(0xcff, 0);
                    }
                }

                m_unk0x134 |= 0x80;
                Set(m_splashPosition, m_position.x, m_position.y, level);
                m_splash.m_frame = 0;
            }

            Sink(0x78);
        }
    }

    if (!(g_raceClock.m_frames & 1)) {
        if ((m_unk0x134 & 8) != 8 && (unsigned char) IsMoving() && m_wheelParts[3] && m_wheelParts[2]) {
            Matrix3 matrix = m_matrix;
            SwapAxes(matrix);

            Vector3 wheels[2];
            Transform(*m_model->GetCenter(m_wheelParts[3]), matrix, wheels[0]);
            Add(wheels[0], m_position);
            Transform(*m_model->GetCenter(m_wheelParts[2]), matrix, wheels[1]);
            Add(wheels[1], m_position);

            if (surface == 4 || surface == 3 || surface == 9) {
                Vector3 velocity;
                Set(velocity, 0.0f, 0.0f, 0.0f);

                if (g_running) {
                    velocity.x = m_matrix.m[0];
                    velocity.y = m_matrix.m[2];
                    velocity.z = m_matrix.m[6];
                    Scale(velocity, (g_random.Step() % 5) * -0.1f);
                }

                for (int i = 0; i < 2; i++) {
                    m_trails[i].Add(&wheels[i], &velocity, 1);
                }

                return;
            }
        }

        for (int i = 0; i < 2; i++) {
            m_trails[i].Add(0, 0, 1);
        }
    }
}

// FUNCTION: RCRACERS 0x004201b0
void Vehicle::DrawDebugBox()
{
    Vector3 ground;
    Vector3& position = m_position;
    ground.x = position.x;
    ground.y = position.y;
    ground.z = position.z;
    ground.z = g_track.m_grid->GetHeight(ground);

    LinePoint center;
    LinePoint low;
    g_track.m_camera.ProjectPoint(m_position, &center);
    g_track.m_camera.ProjectPoint(ground, &low);

    Vector3 corners[4];
    GetCorners(corners);

    int color = g_fixedColorIndex[g_vehicleColors[m_index]];
    LinePoint points[4];
    int i;

    for (i = 0; i < 4; i++) {
        g_track.m_camera.ProjectPoint(corners[i], &points[i]);
        g_screen.DrawLine(*(Point*) &center, *(Point*) &points[i], color);
    }

    Vector3 direction;
    direction.x = m_matrix.m[4];
    direction.y = m_matrix.m[5];
    direction.z = m_matrix.m[8];
    Multiply(direction, 5.0f);
    Add(direction, m_position);

    LinePoint tip;
    g_track.m_camera.ProjectPoint(direction, &tip);
    g_screen.DrawLine(*(Point*) &center, *(Point*) &tip, color);

    color = g_fixedColorIndex[16];

    for (i = 0; i < 4; i++) {
        corners[i].z = g_track.m_grid->GetHeight(corners[i]);
        g_track.m_camera.ProjectPoint(corners[i], &points[i]);
        g_screen.DrawLine(*(Point*) &low, *(Point*) &points[i], color);
    }

    Vector3 normal;
    g_track.m_grid->GetNormal(m_position, &normal);
    Multiply(normal, 10.0f);
    Add(normal, ground);
    LinePoint up;
    g_track.m_camera.ProjectPoint(normal, &up);
    g_screen.DrawLine(*(Point*) &low, *(Point*) &up, color);
}

// FUNCTION: RCRACERS 0x004203c0
void Vehicle::DrawDebugControl()
{
    if (m_control == 0) {
        Matrix3 matrix = m_matrix;
        SwapAxes(matrix);

        Vector3 input;
        Set(input, m_throttle, -m_wheel, 0.0f);

        Vector3 from;
        Vector3 to;
        Transform(input, matrix, from);
        Transform(input, matrix, to);
        Add(from, m_position);
        Multiply(to, 10.0f);
        Add(to, m_position);

        LinePoint start;
        LinePoint end;
        g_track.m_camera.ProjectPoint(from, &start);
        g_track.m_camera.ProjectPoint(to, &end);
        g_screen.DrawLine(*(Point*) &start, *(Point*) &end, g_fixedColorIndex[4]);
    } else if (m_control == 2) {
        m_aim.z = g_track.m_grid->GetHeight(m_aim);

        LinePoint start;
        LinePoint end;
        g_track.m_camera.ProjectPoint(m_position, &start);
        g_track.m_camera.ProjectPoint(m_aim, &end);
        g_screen.DrawLine(*(Point*) &start, *(Point*) &end, g_fixedColorIndex[10]);
    }
}

inline void Turn(Matrix3& p_matrix, float p_angle)
{
    p_matrix.Rotate((float) sin(p_angle), (float) cos(p_angle));
}

inline void Subtract(Vector3& p_result, const Vector3& p_vector)
{
    p_result.x -= p_vector.x;
    p_result.y -= p_vector.y;
    p_result.z -= p_vector.z;
}

inline void Copy(Vector3& p_result, const Vector3& p_vector)
{
    p_result.x = p_vector.x;
    p_result.y = p_vector.y;
    p_result.z = p_vector.z;
}

inline void TransformInPlace(Vector3& p_vector, const Matrix3& p_matrix)
{
    Vector3 in;
    Copy(in, p_vector);
    Transform(in, p_matrix, p_vector);
}

inline void Difference(Vector3& p_result, const Vector3& p_from, const Vector3& p_vector)
{
    Copy(p_result, p_from);
    p_result.x -= p_vector.x;
    p_result.y -= p_vector.y;
    p_result.z -= p_vector.z;
}

// unlike Square without a local: the code differs
inline float Sq(float p_value)
{
    return p_value * p_value;
}

// length, the order of the terms is the one of the original
inline float Magnitude(const Vector3& p_vector)
{
    double y = p_vector.y;
    double z = p_vector.z;
    return (float) sqrt(Sq(y) + Sq(z) + Sq(p_vector.x));
}

// length over the ground
inline float Length2d(const Vector2& p_vector)
{
    double y = p_vector.y;
    return (float) sqrt(Sq(y) + Sq(p_vector.x));
}

// the throttle the body is pushed with at the moment
inline float PushedThrottle(const Vector2& p_load)
{
    return p_load.x;
}

// is the offset shorter than the way between the two points
inline bool Nearer(const Vector3& p_offset, const Vector3& p_from, const Vector3& p_to)
{
    float distance = Distance(p_from, p_to);
    return Magnitude(p_offset) < distance;
}

// FUNCTION: RCRACERS 0x00420570
void Vehicle::Think(float* p_throttle, float* p_wheel, bool* p_fire)
{
    if (!g_running) {
        return;
    }

    *p_fire = false;

    // how far across the way the vehicle aims
    float part = m_aiDelay * 0.05f;

    if (m_unk0x0c == 0) {
        if (part >= 1.0f) {
            part = 1.0f;
        } else if (part <= 0.0f) {
            part = 0.0f;
        }
    } else {
        if (part >= 0.5f) {
            part = 0.5f;
        } else if (part <= 0.0f) {
            part = 0.0f;
        }
    }

    Vector2 aim = *(Vector2*) &g_route.GetPoint(m_waypoint, part);

    // no progress for a while: put back on the way
    if (g_raceClock.m_frames - m_driveFrame > 600) {
        Vector3 from;
        Copy(from, g_route.GetPoint(m_previousWaypoint, part));
        from.z = g_track.m_grid->GetHeight(from);
        from.z += 12.0f;

        if (m_previousWaypoint == m_waypoint) {
            aim = *(Vector2*) &g_route.GetPoint(m_previousWaypoint + 1, part);
        }

        Unk0x00423120(&from);
        Set(from, aim.x - from.x, aim.y - from.y, 0.0f);
        Unk0x004231a0(from);
        m_driveFrame = g_raceClock.m_frames;
    }

    aim.x -= m_position.x;
    aim.y -= m_position.y;
    float heading = (float) atan2(aim.x, -aim.y);

    // a vehicle in the way
    if (m_unk0x0c == 0 || (g_cheats.m_flags & 0x100) == 0x100) {
        Vehicle* nearest = 0;
        Matrix3 matrix;
        matrix.SetIdentity();
        Turn(matrix, 1.5707964f);
        Turn(matrix, -heading);

        for (unsigned int i = 0; i < g_views.m_count; i++) {
            if (i != m_index) {
                Vehicle* other = &g_vehicles.m_vehicles[i];

                if (other->GetData()->IsHuman()) {
                    Vector3 offset;
Difference(offset, other->m_position, m_position);

                    if (Magnitude(offset) < 36.0f) {
                        TransformInPlace(offset, matrix);

                        if (offset.x > fabs(offset.y) && fabs(offset.y) < 3.6000001f
                            && (!nearest
                                || Nearer(offset, m_position, nearest->m_position))) {
                            nearest = other;
                        }
                    }
                }
            }
        }

        if (nearest) {
            Vector3 offset;
Difference(offset, nearest->m_position, m_position);
            TransformInPlace(offset, matrix);

            // go around it
            if ((g_cheats.m_flags & 0x100) != 0x100) {
                if (offset.x < 3.6000001f) {
                    offset.y = offset.y > 0.0f ? offset.y - offset.x : offset.y + offset.x;
                } else {
                    offset.y = offset.y > 0.0f ? offset.y - 3.6000001f : offset.y + 3.6000001f;
                }
            }

            Matrix3 inverse = matrix;
            SwapAxes(inverse);
            Transform(*(Vector2*) &offset, inverse, aim);
            heading = (float) atan2(aim.x, -aim.y);
        }
    }

    m_aim.x = aim.x;
    m_aim.y = aim.y;
    m_aim.z = 0.0f;
    Add(m_aim, m_position);

    float angle = (float) asin(m_matrix.m[5]);
    float own;

    if (!(fabs(angle - 90.0f) < 1e-6) && !(fabs(angle - -90.0f) < 1e-6)) {
        own = (float) atan2(m_matrix.m[3], -m_matrix.m[2]);
    } else {
        own = (float) atan2(m_matrix.m[0], m_matrix.m[1]);
    }

    float turn = heading - own;

    while (turn > 3.141592653589793) {
        turn -= 6.2831855f;
    }

    while (turn < -3.141592653589793) {
        turn += 6.2831855f;
    }

    if (m_unk0x474 != 0.0f && (m_unk0x474 > 0.0f) != (turn > 0.0f)) {
        m_unk0x474 = 0;
    }

    if (--m_unk0x464 <= 0) {
        float throttle = m_aiThrottle;
        m_unk0x470 = throttle;
        m_unk0x464 = m_aiDelay;
        m_unk0x474 = turn * m_dirToWheelRatio / m_carType->m_turning;

        if (m_aiDelay > 0) {
            m_unk0x474 /= m_aiDelay + 1;
        }

        float wheel = m_unk0x474;

        if (wheel >= 1.0f) {
            wheel = 1.0f;
        } else if (wheel <= -1.0f) {
            wheel = -1.0f;
        }

        m_unk0x474 = wheel;

        // slower through sharp bends
        if (fabs(m_unk0x474) > m_throttleBleedWheelThresh) {
            m_unk0x470 = (float) ((1.0 - (fabs(m_unk0x474) - m_throttleBleedWheelThresh) * m_throttleBleedWheelAmount
                                             / (1.0f - m_throttleBleedWheelThresh))
                                  * throttle);
        }

        m_unk0x470 = m_unk0x470 - PushedThrottle(m_load);
        m_unk0x470 = PushedThrottle(m_load) + min(m_unk0x470, m_maxThrottleAccel);

        switch (m_pickup.GetType()) {
        case 1:
            if (fabs(m_unk0x474) < 0.2f && Length2d(aim) > 60.0f) {
                *p_fire = true;
            }
            break;
        case 2:
            if (m_rank > 1) {
                Vehicle* ahead = this;

                for (unsigned int i = 0; i < g_views.m_count; i++) {
                    if (g_vehicles.m_vehicles[i].m_rank < m_rank) {
                        ahead = &g_vehicles.m_vehicles[i];
                    }
                }

                if (fabs(m_unk0x474) < 0.2f && Distance(m_position, ahead->m_position) > 24.0f) {
                    *p_fire = true;
                }
            }
            break;
        case 3: {
            for (unsigned int i = 0; i < g_views.m_count; i++) {
                if (g_views.m_views[i].m_vehicle != m_index) {
                    Vector3 offset;
Difference(offset, g_vehicles.m_vehicles[i].m_position, m_position);
                    TransformInPlace(offset, m_matrix);

                    if (offset.x < -fabs(offset.y)) {
                        // Magnitude written out: here the original adds the terms in another order
                        double y = offset.y;
                        double z = offset.z;
                        double sum = z * z;
                        sum += offset.x * offset.x;
                        sum += y * y;
                        float distance = (float) sqrt(sum);

                        if (distance > 24.0f && distance < 120.0f) {
                            *p_fire = true;
                        }
                    }
                }
            }
            break;
        }
        case 4:
            if (fabs(m_unk0x474) > 0.5) {
                *p_fire = true;
            }
            break;
        case 5:
            if ((m_unk0x134 & 0x20) != 0x20) {
                *p_fire = true;
            }
            break;
        case 7: {
            for (unsigned int i = 0; i < g_views.m_count; i++) {
                if (g_views.m_views[i].m_vehicle != m_index
                    && Distance(g_vehicles.m_vehicles[i].m_position, m_position) < 25.0f) {
                    *p_fire = true;
                }
            }
            break;
        }
        }
    }

    *p_throttle = m_unk0x470;
    *p_wheel = m_unk0x474;
}

// FUNCTION: RCRACERS 0x00420f50
void Vehicle::UpdateForces()
{
    if (m_index == 0) {
        float sideX = m_sideAxis.x * m_sideForce;
        Vector3 force;
        Set(force, sideX, m_sideForce * m_sideAxis.y, 0.0f);
        float length;
        force.x = force.x + (m_forwardForce * m_forwardAxis.x);
        force.y = force.y + (m_forwardForce * m_forwardAxis.y);
        float sumY = force.y;
        float forceY = sumY;
        length = (float) sqrt(force.x * force.x + forceY * forceY);

        if (length > 1.0f) {
            float scale = 1.0f / length;
            force.x *= scale;
            force.y *= scale;
            force.z = 0.0f;
        }

        SetForceVector(force);
    }
}

// at the end, so that the alignment of the tables above stays as in the original
// said to a player who has not moved for a while
// GLOBAL: RCRACERS 0x0046a21c
int g_lostSounds[2] = {0xcf0, 0xcf1};

// the pictures of the start sign, the step counts from 1; here because it follows g_lostSounds
// GLOBAL: RCRACERS 0x0046a224
char* g_startNames[3] = {"ready", "set", "go"};
