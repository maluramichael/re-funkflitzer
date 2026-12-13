// the way around the track and the settings that are loaded with it
#include "chaos/common.h"
#include "chaos/io/inifile.h"
#include "sim/race.h"
#include "sim/scriptmath.h"
#include "sim/track.h"
#include "sim/trackpart.h"
#include "sim/vmodel.h"

#include <string.h>

// defined in stubs.cpp: a global with a constructor would add initializers to this file
extern IniFile g_gameIni;
extern Race g_race;

// the surface of a part of the track, by the start of its name
struct SurfaceName {
    const char* m_name; // 0x00
    int m_surface;      // 0x04
};

// GLOBAL: RCRACERS 0x00462f10
extern const SurfaceName g_surfaceNames[] = {
    {"bo_", 0},     {"tp_", 1},     {"sh_", 2},    {"s_bark", 3}, {"s_dirt", 4}, {"s_grass", 5},
    {"s_water", 6}, {"s_wood", 7},  {"s_rock", 8}, {"s_sand", 9}, {0, 10},
};

// GLOBAL: RCRACERS 0x00469b48
char g_startName[] = "Start?";

// FUNCTION: RCRACERS 0x0041d4b0
void __fastcall LoadUpgrades(const char* p_name, int* p_levels, int p_normal)
{
    if (!p_normal) {
        p_levels[0] = g_gameIni.GetInt(p_name, "EasyTires", 4);
        p_levels[1] = g_gameIni.GetInt(p_name, "EasyShocks", 4);
        p_levels[2] = g_gameIni.GetInt(p_name, "EasyMotor", 4);
    } else {
        p_levels[0] = g_gameIni.GetInt(p_name, "Tires", 4);
        p_levels[1] = g_gameIni.GetInt(p_name, "Shocks", 4);
        p_levels[2] = g_gameIni.GetInt(p_name, "Motor", 4);
    }
}

inline int ClampPercent(int p_value)
{
    if (p_value >= 100) {
        return 100;
    }

    return p_value > 0 ? p_value : 0;
}

// FUNCTION: RCRACERS 0x0041d550
void Route::LoadPhysics()
{
    m_gravityPercent = g_gameIni.GetInt(g_track.m_info.m_name, "Gravity", 10);
    m_gravityPercent = ClampPercent(m_gravityPercent);

    m_frameTime = g_gameIni.GetFloat("Physics", "LogicTimeStep", 0.01667f);
    m_frameTime = g_gameIni.GetFloat(g_track.m_info.m_name, "LogicTimeStep", m_frameTime);

    m_unk0x10f0 = m_gravityPercent * -3.84f;
    m_gravity = m_unk0x10f0 * (m_frameTime * m_frameTime);

    m_turnoverTime = g_gameIni.GetInt("Physics", "TurnoverTime", 30);
    m_recoverTime = g_gameIni.GetInt("Physics", "RecoverTime", 60);
    m_humanMassMult = g_gameIni.GetFloat("Physics", "HumanMassMult", 1.0f);
    m_easyHumanMassMult = g_gameIni.GetFloat("Physics", "EasyHumanMassMult", 1.0f);
    m_computerExplosionMult = g_gameIni.GetFloat("Physics", "ComputerExplosionMult", 1.0f);
    m_easyComputerExplosionMult = g_gameIni.GetFloat("Physics", "EasyComputerExplosionMult", 1.0f);
    m_computerSlowDown = g_gameIni.GetFloat("Physics", "ComputerSlowDown", 1.0f);
    m_easyComputerSlowDown = g_gameIni.GetFloat("Physics", "EasyComputerSlowDown", 1.0f);
    m_humanSpeedUp = g_gameIni.GetFloat("Physics", "HumanSpeedUp", 1.0f);
    m_easyHumanSpeedUp = g_gameIni.GetFloat("Physics", "EasyHumanSpeedUp", 1.0f);

    int count = g_track.m_model->m_partCount;

    for (int i = 1; i <= count; i++) {
        const char* name = g_track.m_model->GetPart(i)->m_name;
        m_surfaces[i] = 10;

        for (int j = 0; g_surfaceNames[j].m_name; j++) {
            if (!memcmp(name, g_surfaceNames[j].m_name, strlen(g_surfaceNames[j].m_name))) {
                m_surfaces[i] = g_surfaceNames[j].m_surface;
                break;
            }
        }
    }
}

// the middle of a part of the track, the way leads through it
inline const Vector3& PartCenter(int p_part)
{
    return *(const Vector3*) &g_track.m_model->GetPart(p_part)->m_pivot;
}

inline void Subtract(Vector3& p_result, const Vector3& p_vector)
{
    p_result.x -= p_vector.x;
    p_result.y -= p_vector.y;
    p_result.z -= p_vector.z;
}

inline void Copy(Vector3& p_to, const Vector3& p_from)
{
    p_to.x = p_from.x;
    p_to.y = p_from.y;
    p_to.z = p_from.z;
}

// FUNCTION: RCRACERS 0x0041d7d0
void Route::Load()
{
    LoadPhysics();

    if (g_race.m_unk0x04 == 3) {
        m_scorePart = g_track.m_model->FindPart("Score");
    } else {
        m_scorePart = 0;
    }

    m_count = 0;
    m_loop = 0;

    if (g_race.m_unk0x04 == 0 || g_race.m_unk0x04 == 1) {
        int part = g_track.m_model->FindPart(Format("tp_%02d", 1));
        int part2 = g_track.m_model->FindPart(Format("tp2_%02d", m_count + 1));

        while (part) {
            m_points[m_count] = part;
            m_points2[m_count] = part2;
            Copy(m_positions[m_count], PartCenter(part));
            Copy(m_directions[m_count], PartCenter(part2));
            Subtract(m_directions[m_count], m_positions[m_count]);
            m_count++;
            part = g_track.m_model->FindPart(Format("tp_%02d", m_count + 1));
            part2 = g_track.m_model->FindPart(Format("tp2_%02d", m_count + 1));
        }

        part = g_track.m_model->FindPart("tp_finish");
        part2 = g_track.m_model->FindPart("tp2_finish");

        if (part) {
            m_points[m_count] = part;
            m_points2[m_count] = part2;
            Copy(m_positions[m_count], PartCenter(part));
            Copy(m_directions[m_count], PartCenter(part2));
            Subtract(m_directions[m_count], m_positions[m_count]);
        } else {
            m_points[m_count] = -1;
            m_points2[m_count] = -1;
        }

        m_count++;
    }

    for (int i = 0; i < 4; i++) {
        g_startName[5] = (char) (i + '1');
        int ahead = g_track.m_model->FindPart(g_startName);
        Copy(m_starts[i], *g_track.m_model->GetCenter(ahead));

        int look;

        if (g_race.m_unk0x04 == 3) {
            look = g_track.m_model->FindPart("Score");
        } else {
            look = g_track.m_model->FindPart("Start1");
            ahead = g_track.m_model->FindPart("Start3");
        }

        Copy(m_startDirections[i], *g_track.m_model->GetCenter(look));
        Subtract(m_startDirections[i], *g_track.m_model->GetCenter(ahead));
    }
}

// FUNCTION: RCRACERS 0x0041db50
int Route::GetStartPart()
{
    int part = 0;

    if (m_count > 0) {
        part = m_points[m_loop];
    }

    return part;
}

// FUNCTION: RCRACERS 0x0041db70
void Route::SetStartPart(int p_part)
{
    if (p_part > 0 && p_part <= g_trackParts.m_count) {
        TrackPart* part = &g_trackParts.m_parts[p_part];

        for (int i = 0; i < m_count; i++) {
            if (m_points[i] == part->m_part) {
                m_loop = i;
            }
        }
    }
}

// FUNCTION: RCRACERS 0x0041dbc0
Vector3 Route::GetPoint(int p_index, float p_part)
{
    const Vector3* direction = &m_directions[p_index];
    Vector3 point;
    point.x = direction->x;
    point.y = direction->y;
    point.z = direction->z;
    Multiply(point, p_part);
    Add(point, m_positions[p_index]);

    return point;
}
