// the vehicles of a race: loading, the start, the ranking and what is drawn on top of a view
#include "sim/controlfiles.h"
#include "chaos/common.h"
#include "chaos/graph/bitmap.h"
#include "chaos/graph/font.h"
#include "chaos/graph/palette.h"
#include "chaos/graph/surface.h"
#include "chaos/input/controlmap.h"
#include "chaos/input/gameinput.h"
#include "chaos/io/inifile.h"
#include "chaos/io/resource.h"
#include "chaos/misc/frameclock.h"
#include "chaos/misc/random.h"
#include "sim/cartype.h"
#include "sim/dirty.h"
#include "sim/grid.h"
#include "sim/messages.h"
#include "sim/pickups.h"
#include "sim/players.h"
#include "sim/race.h"
#include "sim/scriptmath.h"
#include "sim/sounds.h"
#include "sim/track.h"
#include "sim/vehicle.h"
#include "sim/view.h"
#include "sim/vmodel.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#undef DrawText // race.h brings in windows.h and its macro

#define SOURCE_FILE "c:\\rcracing\\Dev\\sim\\vehicle.cpp"

// defined in stubs.cpp: a global with a constructor would add initializers to this file
extern ControlMap g_controls[4];
extern IniFile g_gameIni;
extern FrameClock g_raceClock;
extern Race g_race;
extern int g_digitalInput;
extern int g_signNo;           // number of the start sign, 3 = "go"
extern char* g_startNames[3];
extern Font g_statusFont;      // 0x46ff18
extern Font g_nameFont;        // 0x46ff28
extern unsigned char g_backdropPixels[];
extern unsigned char g_vehicleColors[4];

void ReleaseResource(void* p_data);          // 0x414eb0
extern Font g_smallFont;

void SetForceA(float p_value);               // 0x44d190
void SetForceVector(const Vector3& p_force); // 0x44d1b0
void SetForceB(float p_value);               // 0x44d1c0
void SetForceC(float p_value);               // 0x44d1e0
void __fastcall LoadUpgrades(const char* p_name, int* p_levels, int p_normal); // 0x41d4b0

// not rebuilt yet, names invented
void StartEngineSound(int p_vehicle); // 0x40c520
void StopEngineSound(int p_vehicle);  // 0x40c530
void UpdateEngineSounds();            // 0x40c670
void ScrollTo(const Point* p_position); // 0x413410
void ShowSingleView(int p_view);      // 0x412b90

// GLOBAL: RCRACERS 0x010d9020
VModel* g_startSign;

// GLOBAL: RCRACERS 0x010d9024
bool g_running;

// GLOBAL: RCRACERS 0x010d9028
unsigned int g_stepFrame;

// GLOBAL: RCRACERS 0x010d902c
unsigned char g_passive;

// GLOBAL: RCRACERS 0x010d9030
View* g_view;

// GLOBAL: RCRACERS 0x010d9034
Vehicle* g_leader;

// GLOBAL: RCRACERS 0x010d9038
unsigned int g_camera;

// GLOBAL: RCRACERS 0x010d903c
int g_cameraTime;

// GLOBAL: RCRACERS 0x010d9040
unsigned int g_banners;

// GLOBAL: RCRACERS 0x010d905c
Cheats g_cheats;

// GLOBAL: RCRACERS 0x010d7398
BitmapSet* g_mapBitmaps;

// GLOBAL: RCRACERS 0x010d73a4
unsigned int g_scrollTime; // the mouse scrolls again then

// GLOBAL: RCRACERS 0x010da964
int g_swapStatus;

// GLOBAL: RCRACERS 0x010da984
int g_showNames;

// GLOBAL: RCRACERS 0x010da988
int g_showMap;

// GLOBAL: RCRACERS 0x010da99c
int g_showOverlay1;

// GLOBAL: RCRACERS 0x010da9a0
int g_showOverlay2;

// GLOBAL: RCRACERS 0x010da9a4
int g_showOverlay4;

// GLOBAL: RCRACERS 0x00463160
int g_leaderSounds[2] = {0xce6, 0xce7};

// GLOBAL: RCRACERS 0x00463168
int g_startSounds[3] = {0xc81, 0xc82, 0xc83};

// said when minutes are left, two for each number
// GLOBAL: RCRACERS 0x00463174
int g_minuteSounds[4][2] = {{0xc96, 0xc97}, {0xc94, 0xc95}, {0xc92, 0xc93}, {0xc90, 0xc91}};

// where the status of a view goes, negative counts from the right edge
struct StatusPosition {
    int x;
    int y;
};

// both of them, with one destructor for the pair
struct StatusPositions {
    StatusPositions()
    {
        m_entries[0].x = 5;
        m_entries[0].y = 5;
        m_entries[1].x = -5;
        m_entries[1].y = 5;
    }
    ~StatusPositions() {}

    StatusPosition m_entries[2];
};

// inline, so that the static variable has a public name
inline StatusPosition* GetStatusPositions()
{
    static StatusPositions positions;
    return positions.m_entries;
}

inline int ClampLevel(int p_value)
{
    if (p_value >= 4) {
        return 4;
    }

    return p_value > 0 ? p_value : 0;
}

// m_levels as an object
struct Levels {
    int m_value[3];

    void Fill(int p_value)
    {
        for (int i = 0; i < 3; i++) {
            m_value[i] = p_value;
        }
    }
};

// FUNCTION: RCRACERS 0x00421010
void Vehicles::Init()
{
    InitCarTypes();

    Vehicle* vehicle = m_vehicles;

    for (int i = 0; i < 4; i++, vehicle++) {
        vehicle->m_type = 0;
        vehicle->m_unk0x0c = 0;
        vehicle->m_index = i;
        vehicle->m_unk0x08 = 1;
        ((Levels*) vehicle->m_levels)->Fill(0);

        char name[40];
        sprintf(name, "control%d.ini", vehicle->m_index + 1);

        if (!g_controls[i].Load(name)) {
            SetDefaultControls(vehicle->m_index);
            g_controls[i].Save(name);
        }
    }
}

// FUNCTION: RCRACERS 0x004210b0
void Vehicles::Load()
{
    g_cheats.Clear();

    if (g_passive) {
        return;
    }

    g_camera = 0;
    g_cameraTime = 600;
    g_leader = 0;
    g_running = 0;
    g_stepFrame = g_raceClock.m_frames + 30;
    g_signNo = -1;

    g_startSign = g_models.Add(0);
    g_startSign->m_flags |= 0xc;
    g_startSign->m_flags |= 2;
    g_startSign->m_transparentParts = -1;

    g_mapBitmaps = (BitmapSet*) g_track.LoadFile(-1, "map.bmx", 0);
    g_raceTime = 0;
    g_openEnd = g_race.m_time;
    g_endDelay = -1;
    g_banners = 0;

    void* dirt = g_track.LoadFile(-1, "dirtpoof.bmx", 0);
    void* splash = g_track.LoadFile(-1, "splash.bmx", 0);

    Vehicle* vehicle = m_vehicles;
    View* view = g_views.m_views;

    for (unsigned int i = 0; i < g_views.m_count; i++, view++, vehicle++) {
        vehicle->m_type = (view->m_unk0x10 - 1) & 3;
        vehicle->m_unk0x08 = view->m_unk0x14;
        vehicle->m_unk0x0c = view->m_unk0x18;

        if (g_race.m_mode != 2 && i == 0) {
            int minimum[3];
            minimum[0] = g_gameIni.GetInt("RaceComputer", "MinTires", 2);
            minimum[1] = g_gameIni.GetInt("RaceComputer", "MinShocks", 2);
            minimum[2] = g_gameIni.GetInt("RaceComputer", "MinMotor", 2);

            for (int k = 0; k < 3; k++) {
                vehicle->m_levels[k] = g_profile.m_levels[vehicle->m_type][k];

                if (!g_race.m_mode && vehicle->m_levels[k] < minimum[k]) {
                    vehicle->m_levels[k] = minimum[k];
                }

                vehicle->m_levels[k] = ClampLevel(vehicle->m_levels[k]);
            }
        } else {
            ((Levels*) vehicle->m_levels)->Fill(4);
        }

        vehicle->Setup();
        StartEngineSound(i);
        vehicle->m_pickup.Init(i);

        vehicle->m_picture = g_models.Add(0);
        vehicle->m_picture->m_flags |= 0xc;
        vehicle->m_picture->m_flags |= 2;
        vehicle->m_picture->m_transparentParts = -1;

        vehicle->m_unk0x134 = 0;
        vehicle->m_waypoint = 0;
        vehicle->m_previousWaypoint = 0;
        vehicle->m_lap = 0;
        vehicle->m_score = 0;
        vehicle->m_progress = 0;
        vehicle->m_rank = 0;
        vehicle->m_previousRank = 0;
        vehicle->m_rankFrame = 0;
        vehicle->m_progressFrame = 0;
        vehicle->m_driveFrame = 0;
        vehicle->m_horn = 0;

        for (int trail = 0; trail < 2; trail++) {
            vehicle->m_trails[trail].Start(dirt, 5.0f);
        }

        vehicle->m_splash.Set((BitmapSet*) splash, 8.0f);

        if (!vehicle->m_shadowModel) {
            char name[20];
            sprintf(name, "%s_.mod", g_carTypes[vehicle->m_type].m_name);
            vehicle->m_shadowModel = (ModelData*) g_resources.Find(name, 1);
        }

        if (!vehicle->m_texture) {
            char name[20];

            if ((view->m_flags & 2) == 2) {
                sprintf(name, "%s%c.bmx", g_carTypes[vehicle->m_type].m_name, vehicle->m_unk0x08 + 0x40);
            } else {
                sprintf(name, "%s%d.bmx", g_carTypes[vehicle->m_type].m_name, vehicle->m_unk0x08);
            }

            vehicle->m_texture = (BitmapSet*) g_track.LoadFile(-1, name, 1);

            if ((view->m_flags & 2) == 2) {
                sprintf(name, "sh%d_%c_.bmx", vehicle->m_type + 1, vehicle->m_unk0x08 + 0x40);
            } else {
                sprintf(name, "sh%d_%d_.bmx", vehicle->m_type + 1, vehicle->m_unk0x08);
            }

            vehicle->m_shadowTexture = (BitmapSet*) g_track.LoadFile(-1, name, 0);
        }

        if (!vehicle->m_texture) {
            Assert(SOURCE_FILE, 2446, "cannot load bmx", 1);
        }

        if ((view->m_flags & 2) == 2) {
            vehicle->m_control = 2;
            vehicle->LoadAI(0);
            LoadUpgrades(view->m_name, vehicle->m_levels, vehicle->m_unk0x0c);

            if (!vehicle->m_unk0x0c) {
                vehicle->m_aiDelay = g_gameIni.GetInt(view->m_name, "EasyAIDelay", 0);
                vehicle->m_aiThrottle = g_gameIni.GetFloat(view->m_name, "EasyAIThrottle", 1.0f);
            } else {
                vehicle->m_aiDelay = g_gameIni.GetInt(view->m_name, "AIDelay", 0);
                vehicle->m_aiThrottle = g_gameIni.GetFloat(view->m_name, "AIThrottle", 1.0f);
            }
        } else {
            vehicle->m_control = 0;

            if (g_controls[i].m_device == 1) {
                vehicle->m_control = 1;
            }
        }
    }
}

// FUNCTION: RCRACERS 0x00421590
void Vehicles::Release()
{
    Vehicle* vehicle = m_vehicles;

    for (unsigned int i = 0; i < g_views.m_count; i++, vehicle++) {
        DoNothing((ModelData*) &vehicle->m_pickup);
        vehicle->Release();
        StopEngineSound(i);
        vehicle->m_texture = 0;
        vehicle->m_shadowTexture = 0;

        if (vehicle->m_shadowModel) {
            ReleaseResource(vehicle->m_shadowModel);
            vehicle->m_shadowModel = 0;
        }
    }

    Vector3 force;
    force.x = 0.0f;
    force.y = 0.0f;
    force.z = 0.0f;
    SetForceVector(force);
    SetForceB(0.0f);
    SetForceC(0.0f);
    SetForceA(1.0f);
}

// FUNCTION: RCRACERS 0x00421630
void VehicleControls::Load()
{
    for (int i = 0; i < 4; i++) {
        char name[40];
        sprintf(name, "control%d.ini", i + 1);
        g_controls[i].Load(name);
    }
}

// FUNCTION: RCRACERS 0x00421670
void VehicleControls::Save()
{
    for (int i = 0; i < 4; i++) {
        char name[40];
        sprintf(name, "control%d.ini", i + 1);
        g_controls[i].Save(name);
    }
}

// FUNCTION: RCRACERS 0x004216b0
void Vehicles::SetDefaultControls(int p_player)
{
    ControlMap& controls = g_controls[p_player];

    controls.Clear();
    controls.m_device = 0;
    controls.AddAxis(1, 1, -1, 1);
    controls.AddAxis(1, 1, 1, 2);
    controls.AddAxis(1, 0, -1, 3);
    controls.AddAxis(1, 0, 1, 4);
    controls.AddButton(1, 0, 9);

    if (g_digitalInput) {
        controls.AddButton(2, 0, 1);
        controls.AddButton(2, 1, 2);
        controls.AddButton(2, 7, 9);
    } else {
        controls.AddAxis(2, 1, -1, 1);
        controls.AddAxis(2, 1, 1, 2);
        controls.AddButton(2, 0, 9);
    }

    controls.AddAxis(2, 0, -1, 3);
    controls.AddAxis(2, 0, 1, 4);

    switch (p_player) {
    case 0:
        controls.AddKey(0x26, 1);
        controls.AddKey(0x28, 2);
        controls.AddKey(0x25, 3);
        controls.AddKey(0x27, 4);
        controls.AddKey(0x20, 9);
        controls.AddKey(0x31, 10);
        controls.AddKey(0x11, 11);
        controls.AddKey(0x31, 11);
        break;
    case 1:
        controls.AddKey(0x57, 1);
        controls.AddKey(0x59, 2);
        controls.AddKey(0x41, 3);
        controls.AddKey(0x44, 4);
        controls.AddKey(0x46, 9);
        controls.AddKey(0x32, 10);
        controls.AddKey(0x11, 11);
        controls.AddKey(0x32, 11);
        break;
    case 2:
        controls.AddKey(0x49, 1);
        controls.AddKey(0x4b, 2);
        controls.AddKey(0x4a, 3);
        controls.AddKey(0x4c, 4);
        controls.AddKey(0x50, 9);
        controls.AddKey(0x33, 10);
        controls.AddKey(0x11, 11);
        controls.AddKey(0x33, 11);
        break;
    case 3:
        controls.AddKey(0x34, 10);
        controls.AddKey(0x11, 11);
        controls.AddKey(0x34, 11);
        break;
    }
}

inline void Include(DirtyRect& p_rect, const Projection& p_point)
{
    if (p_point.m_x < p_rect.min.x) {
        p_rect.min.x = p_point.m_x;
    }

    if (p_point.m_y < p_rect.min.y) {
        p_rect.min.y = p_point.m_y;
    }

    if (p_point.m_x > p_rect.max.x) {
        p_rect.max.x = p_point.m_x;
    }

    if (p_point.m_y > p_rect.max.y) {
        p_rect.max.y = p_point.m_y;
    }
}

// FUNCTION: RCRACERS 0x004218f0
void Vehicles::SetView(unsigned int p_view)
{
    g_view = &g_views.m_views[p_view];
    m_viewVehicle = &m_vehicles[p_view];

    if (g_passive) {
        Point scroll;
        scroll.x = g_scrollX;
        scroll.y = g_scrollY;

        if (g_raceClock.m_now >= g_scrollTime && g_input.IsButtonDown(1, 0)) {
            Point mouse;
            mouse.x = g_input.m_mouse[0];
            mouse.y = g_input.m_mouse[1];
            mouse.x -= g_screen.m_first.m_width / 2;
            mouse.y -= g_screen.m_first.m_height / 2;
            scroll.x += mouse.x / 4;
            scroll.y += mouse.y / 4;
            g_scrollTime = g_raceClock.m_now + 33;
        }

        ScrollTo(&scroll);
        return;
    }

    if (!g_view) {
        return;
    }
    {
        Point scroll;
        scroll.x = g_scrollX;
        scroll.y = g_scrollY;

        LinePoint screen;
        Vehicle* vehicle = g_view->GetVehicle();
        g_track.m_camera.ProjectPoint(vehicle->m_position, &screen);

        int halfWidth = g_screen.m_first.m_width / 2;
        int halfHeight = g_screen.m_first.m_height / 2;
        Vector2 offset;
        offset.x = (float) (screen.x - halfWidth);
        offset.y = (float) (screen.y - halfHeight);
        float& x = offset.x;
        float& y = offset.y;
        float length = (float) sqrt(x * x + y * y);

        if (length > 20.0f) {
            length = 20.0f / length;
            x *= length;
            y *= length;
        }

        screen.x -= x;
        screen.y -= y;
        scroll.x += screen.x - halfWidth;
        scroll.y += screen.y - halfHeight;
        ScrollTo(&scroll);
    }
}

// FUNCTION: RCRACERS 0x00421ac0
void Vehicles::Prepare()
{
    if (g_passive) {
        return;
    }

    View* view = g_views.m_views;
    Vehicle* vehicle = g_vehicles.m_vehicles;

    for (unsigned int i = 0; i < g_views.m_count; i++, view++, vehicle++) {
        DirtyRect rect;
        rect.min.x = rect.min.y = 0x7fffffff;
        rect.max.x = rect.max.y = -0x7fffffff;

        Projection projection;

        if (g_track.m_camera.Project(vehicle->m_position, &projection, vehicle->m_radius)) {
            int radius = (int) -projection.m_size;
            projection.m_x += radius;
            projection.m_y += radius;
            Include(rect, projection);

            int diameter = (int) (projection.m_size + projection.m_size);
            projection.m_x += diameter;
            projection.m_y += diameter;
            Include(rect, projection);
        }

        UpdateDirtyRect(&rect);

        if (rect.max.x < 0 || rect.min.x >= g_screen.m_first.m_width && rect.max.y < 0 ||
            rect.min.y >= g_screen.m_first.m_height) {
            vehicle->m_unk0x134 |= 1;
        } else {
            vehicle->m_unk0x134 &= ~1;
        }

        if (view != g_view) {
            vehicle->m_picture->m_flags |= 2;
        } else {
            vehicle->m_picture->m_flags &= ~2;
        }

        for (int trail = 0; trail < 2; trail++) {
            vehicle->m_trails[trail].Prepare();
        }
    }
}

// FUNCTION: RCRACERS 0x00421c60
void Vehicles::Draw()
{
    if (!g_passive && g_race.m_state == 5) {
        Message message;
        message.m_id = 0x1003;
        Forward(message);
        UpdateEngineSounds();
    }
}

// FUNCTION: RCRACERS 0x00421c90
void Vehicles::DrawNames()
{
    if (!g_showNames) {
        return;
    }

    for (unsigned int i = 0; i < g_views.m_count; i++) {
        Vehicle* vehicle = &m_vehicles[i];

        if (!(vehicle->m_unk0x134 & 3)) {
            unsigned char blink = (unsigned char) (g_raceClock.m_frames >> 4) & 1;

            if (g_running || vehicle->GetData() != g_view || blink) {
                Projection projection;

                if (g_track.m_camera.Project(m_vehicles[i].m_position, &projection, 5.0f)) {
                    const char* name = vehicle->GetData()->m_name;
                    Point position;
                    position.x = (int) (projection.m_x + projection.m_size);
                    position.y = projection.m_y;
                    g_smallFont.DrawText(&position, name,
                                         g_fixedColorIndex[g_vehicleColors[vehicle->m_index]]);
                }
            }
        }
    }
}

// FUNCTION: RCRACERS 0x00421d70
Matrix3& Matrix3::Rotate(float p_sin, float p_cos)
{
    float x = m[0];
    m[0] = x * p_cos - p_sin * m[1];
    m[1] = x * p_sin + p_cos * m[1];

    x = m[2];
    m[2] = x * p_cos - p_sin * m[3];
    m[3] = x * p_sin + p_cos * m[3];

    x = m[6];
    m[6] = x * p_cos - p_sin * m[7];
    m[7] = x * p_sin + p_cos * m[7];

    return *this;
}

// FUNCTION: RCRACERS 0x00421df0
void Vehicles::DrawStatus()
{
    if (!g_view) {
        return;
    }

    if (g_startSign && g_race.m_mode != 2) {
        g_startSign->Draw();
    }

    StatusPosition* positions = GetStatusPositions();

    Vehicle* vehicle = g_view->GetVehicle();
    View* view = g_view;
    int index = vehicle->m_index;
    int side = index & 1;

    if (g_swapStatus) {
        side = side ^ 1;
    }

    if (g_race.m_mode == 4) {
        side = 0;
    }

    StatusPosition* position = &positions[side];
    int y = position->y;
    int color = g_fixedColorIndex[g_vehicleColors[index]];
    int lineHeight = g_nameFont.m_data->m_height - 2;
    int nameY, lapY;

    if (y < 0) {
        nameY = y - lineHeight;
        lapY = y;
    } else {
        lapY = y + lineHeight;
        nameY = y;
    }
    g_messages.Print(view->m_name, position->x, nameY, color, &g_nameFont);

    if (!view->IsFinished()) {
        const char* text;

        switch (g_race.m_unk0x04) {
        default:
            text = Format("Punkte: %d", vehicle->m_score);
            break;
        case 1:
            if (g_views.m_count == 1) {
                text = Format("Runde: %d/%d", vehicle->m_lap + 1, g_race.m_laps);
            } else {
                text = Format("Runde: %d/%d  Pos.: %d/%d", vehicle->m_lap + 1, g_race.m_laps, vehicle->m_rank,
                              g_views.m_count);
            }
            break;
        case 0:
            if (g_views.m_count == 1) {
                text = Format("Runde: %d", vehicle->m_lap + 1);
            } else {
                text = Format("Runde: %d  Pos.: %d/%d", vehicle->m_lap + 1, vehicle->m_rank, g_views.m_count);
            }
            break;
        }

        g_messages.Print(text, position->x, lapY, color, &g_statusFont);
    }

    Bitmap* icon = vehicle->m_pickup.GetIcon();

    if (icon) {
        nameY += 5;
        int x;

        if (position->x < 0) {
            x = g_screen.m_first.m_width + position->x -
                g_nameFont.GetTextWidth((const unsigned char*) view->m_name) - 37;
        } else {
            x = g_nameFont.GetTextWidth((const unsigned char*) view->m_name) + position->x + 5;
        }

        Size size;
        size.width = 32;
        size.height = 32;

        LinePoint at;
        at.x = x;
        at.y = nameY;
        icon->Draw((Point&) at, &size);

        int count = vehicle->m_pickup.GetCount();

        if (count > 1) {
            g_screen.FillBox(x, nameY, 10, 10, g_fixedColorIndex[0]);

            char number[20];
            sprintf(number, "%d", count);
            int width = g_smallFont.GetTextWidth((const unsigned char*) number);
            g_messages.Print(number, (10 - width) / 2 + x + 2, (10 - g_smallFont.m_data->m_height) / 2 + nameY,
                             color, &g_smallFont);
        }
    }

    DrawNames();
}

// p_time in frames
inline const char* FormatTime(unsigned int p_time, const char* p_long, const char* p_short)
{
    unsigned int hundredths = p_time % 60 * 100 / 60;
    unsigned int seconds = p_time / 60;
    unsigned int minutes = seconds / 60;
    seconds %= 60;

    if (minutes) {
        return Format(p_long, minutes, seconds, hundredths);
    }

    return Format(p_short, seconds, hundredths);
}



// FUNCTION: RCRACERS 0x00422100
void Vehicles::DrawTime()
{
    unsigned char blink = (unsigned char) (g_raceClock.m_frames >> 4) & 1;

    if (g_race.m_unk0x04 == 1) {
        const char* text = FormatTime(g_raceTime, "Zeit: %d:%02d:%02d", "Zeit: %d:%02d");
        int width = g_statusFont.GetTextWidth((const unsigned char*) "Time: 00:00");
        g_messages.Print(text, (g_screen.m_first.m_width - width) / 2 + 7, 5, g_fixedColorIndex[16], &g_statusFont);

        if (blink) {
            unsigned char last = 0;
            View* view = g_views.m_views;
            Vehicle* vehicle = g_vehicles.m_vehicles;

            for (unsigned int i = 0; !last && i < g_views.m_count; i++, view++, vehicle++) {
                if (view->IsHuman() && vehicle->m_lap == g_race.m_laps - 1) {
                    last = 1;
                }
            }

            if (last) {
                int width = g_statusFont.GetTextWidth((const unsigned char*) "Letzte Runde");
                g_messages.Print("Letzte Runde", (g_screen.m_first.m_width - width) / 2, g_statusFont.m_data->m_height + 6,
                                 g_fixedColorIndex[16], &g_statusFont);
            }
        }
    } else if ((unsigned int) g_openEnd > 1800 || blink) {
        const char* text =
            FormatTime(g_openEnd, "Verbleibende Zeit: %d:%02d:%02d", "Verbleibende Zeit: %d:%02d");
        int width = g_statusFont.GetTextWidth((const unsigned char*) "Time Left: 00:00");
        g_messages.Print(text, (g_screen.m_first.m_width - width) / 2, 5, g_fixedColorIndex[16], &g_statusFont);

        if (!g_openEnd) {
            int width = g_statusFont.GetTextWidth((const unsigned char*) "Runde beenden");
            g_messages.Print("Runde beenden", (g_screen.m_first.m_width - width) / 2, g_statusFont.m_data->m_height + 6,
                             g_fixedColorIndex[16], &g_statusFont);
        }
    }
}

// one line of a dot on the map, from the lowest bit of p_mask
inline void DrawDotRow(unsigned char*& p_pixel, int p_mask, int p_edge, int p_color)
{
    do {
        *p_pixel++ = (p_mask & 1) ? p_edge : p_color;
        p_mask >>= 1;
    } while (p_mask);
}

inline void SetPoint(LinePoint& p_point, int p_x, int p_y)
{
    p_point.x = p_x;
    p_point.y = p_y;
    p_point.z = 0;
}

// SYNTHETIC: RCRACERS 0x004220f0
// `GetStatusPositions'::`2'::positions

// FUNCTION: RCRACERS 0x00422370
void Vehicles::DrawMap()
{
    if (!g_mapBitmaps) {
        return;
    }

    Bitmap* map = g_mapBitmaps->GetFrame(0);

    LinePoint point;
    SetPoint(point, g_screen.m_first.m_width + map->m_originX - 133,
             g_screen.m_first.m_height + map->m_originY - 101);

    g_screen.m_stipple = 1;
    map->Draw((Point&) point, 0);
    g_screen.m_stipple = 0;

    Vehicle* vehicle = g_vehicles.m_vehicles;

    for (unsigned int i = 0; i < g_views.m_count; i++, vehicle++) {
        if (g_track.m_camera.ProjectPoint(vehicle->m_position, &point)) {
            point.x = (g_scrollX + point.x) * 128 / g_backdropPitch + g_screen.m_first.m_width - 133;
            point.y = (point.y + g_scrollY) * 96 / g_backdropHeight + g_screen.m_first.m_height - 101;
            int color = g_fixedColorIndex[g_vehicleColors[vehicle->m_index]];

            if (point.x - 2 >= 0 && point.x + 2 < g_screen.m_first.m_width && point.y - 2 >= 0 &&
                point.y + 2 < g_screen.m_first.m_height) {
                unsigned char* pixel = g_screen.m_first.m_pixels + g_screen.m_first.m_lines[point.y - 2] + point.x - 2;
                const int edge = g_fixedColorIndex[0];

                DrawDotRow(pixel, 0x1f, edge, color);
                pixel += g_screen.m_first.m_pitch - 5;

                for (int row = 0; row < 3; row++) {
                    DrawDotRow(pixel, 0x11, edge, color);
                    pixel += g_screen.m_first.m_pitch - 5;
                }

                DrawDotRow(pixel, 0x1f, edge, color);
            }
        }
    }
}

// makes the screen functions draw into the backdrop
inline void BeginBackdrop()
{
    g_screen.m_first.m_pixels = g_backdropPixels;
    g_screen.Create(g_backdropPitch, g_backdropHeight, 0);
    g_scrollX = 0;
    g_scrollY = 0;
}


// FUNCTION: RCRACERS 0x00422530
void Vehicles::DrawOverlay()
{
    if (g_startSign && g_race.m_mode == 2) {
        g_startSign->Draw();
    }

    DrawTime();

    if (g_showMap) {
        DrawMap();
    }

    unsigned char* pixels = g_screen.m_first.m_pixels;
    int width = g_screen.m_first.m_width;
    int height = g_screen.m_first.m_height;
    int pitch = g_screen.m_first.m_pitch;

    Point scroll;
    scroll.x = g_scrollX;
    scroll.y = g_scrollY;
    if (g_showOverlay2) {
        if (!(g_banners & 2)) {
            BeginBackdrop();
            DoNothing((ModelData*) this);
            g_screen.m_first.m_pixels = pixels;
            g_screen.Create(width, height, pitch);
            g_scrollX = scroll.x;
            g_scrollY = scroll.y;

            g_banners |= 2;

            if (g_showOverlay1) {
                g_banners &= ~1;
            }

            if (g_showOverlay4) {
                g_banners &= ~4;
            }
        }
    } else if ((g_banners & 2) == 2) {
        LoadBackdrop();
        g_banners = 0;
    }

    if (g_showOverlay1) {
        if (!(g_banners & 1)) {
            BeginBackdrop();
            DoNothing((ModelData*) this);
            g_screen.m_first.m_pixels = pixels;
            g_screen.Create(width, height, pitch);
            g_scrollX = scroll.x;
            g_scrollY = scroll.y;

            g_banners |= 1;

            if (g_showOverlay4) {
                g_banners &= ~4;
            }
        }
    } else if ((g_banners & 1) == 1) {
        LoadBackdrop();
        g_banners = 0;
    }

    if (g_showOverlay4) {
        if (!(g_banners & 4)) {
            BeginBackdrop();
            DoNothing((ModelData*) this);
            g_screen.m_first.m_pixels = pixels;
            g_screen.Create(width, height, pitch);
            g_scrollX = scroll.x;
            g_scrollY = scroll.y;

            g_banners |= 4;
        }
    } else if ((g_banners & 4) == 4) {
        LoadBackdrop();
        g_banners = 0;
    }

    if (g_showOverlay1 || g_showOverlay2 || g_showOverlay4) {
        for (unsigned int i = 0; i < g_views.m_count; i++) {
            DoNothing((ModelData*) &m_vehicles[i]);
        }
    }
}

// FUNCTION: RCRACERS 0x004227e0
bool Vehicles::OnMessage(const Message& p_message)
{
    if (g_passive) {
        return false;
    }

    switch (p_message.m_id) {
    case 0x1001:
        return OnFrame(p_message);
    case 0x1002:
        return OnStep(p_message);
    }

    return false;
}

// FUNCTION: RCRACERS 0x00422820
void Vehicles::Forward(const Message& p_message)
{
    Vehicle* vehicle = m_vehicles;

    for (unsigned int i = 0; i < g_views.m_count; i++, vehicle++) {
        if ((vehicle->m_unk0x134 & 2) != 2) {
            m_current = vehicle;

            switch (p_message.m_id) {
            case 0x1001:
                vehicle->OnInput(*(const Message*) 0);
                break;
            case 0x1002:
                vehicle->OnStep(*(const Message*) 0);
                break;
            case 0x1003:
                vehicle->OnDraw(*(const Message*) 0);
                break;
            }

            m_current = 0;
        }
    }
}

// FUNCTION: RCRACERS 0x004228a0
bool Vehicles::OnFrame(const Message& p_message)
{
    if (g_race.m_state == 5) {
        Forward(p_message);
    }

    return false;
}

inline Vector2 Flat(const Vector3& p_point)
{
    Vector2 flat;
    flat.x = p_point.x;
    flat.y = p_point.y;
    return flat;
}

inline float Len(float p_x, float p_y)
{
    return (float) sqrt(p_x * p_x + p_y * p_y);
}

inline float Sqr(float p_v)
{
    return p_v * p_v;
}

// FUNCTION: RCRACERS 0x004228c0
void Vehicles::UpdateRanking()
{
    if (g_race.m_unk0x04 == 3 && !g_openEnd) {
        g_endDelay = 0;
    } else if (g_endDelay > 0) {
        g_endDelay--;
    }

    if ((g_cheats.m_flags & 2) == 2 && !_stricmp(g_profile.m_name, "i cheat")) {
        unsigned char done = 0;
        View* view = g_views.m_views;

        for (unsigned int i = 0; !done && i < g_views.m_count; i++, view++) {
            if (view->IsFinished()) {
                done = 1;
            }
        }


        if (!done && g_running) {
            Vehicle* first = g_views.m_views[0].GetVehicle();
            first->m_rank = 1;
            first->Finish();
            g_endDelay = 0;
        }

        g_cheats.m_flags &= ~2;
    }

    char taken[5];
    memset(&taken[1], 0, 4);
    Vehicle* order[4];
    unsigned int sorted = 0;

    Vehicle* vehicle = m_vehicles;

    for (unsigned int i = 0; i < g_views.m_count; i++, vehicle++) {
        View* view = vehicle->GetData();

        if (view->IsFinished()) {
            taken[vehicle->m_rank] = 1;
        } else {
            if (g_race.m_unk0x04 == 3) {
                vehicle->m_progress = (float) vehicle->m_score;
            } else {
                vehicle->UpdateProgress();
            }

            unsigned int k;

            for (k = 0; k < sorted; k++) {
                if (vehicle->m_progress > order[k]->m_progress) {
                    for (unsigned int j = sorted; j > k; j--) {
                        order[j] = order[j - 1];
                    }

                    break;
                }
            }

            sorted++;
            order[k] = vehicle;
        }
    }

    int rank = 1;

    for (unsigned int k = 0; k < sorted; k++) {
        while (taken[rank]) {
            rank++;
        }

        Vehicle* placed = order[k];
        placed->m_rank = rank;
        rank++;

        View* view = placed->GetData();

        if (!g_endDelay && (view->m_flags & 2) == 2 && !view->IsFinished()) {
            placed->Finish();

            if (g_route.m_count > 1) {
                float total = 0.0f;
                float left = 0.0f;

                unsigned int point = 0;

                if (placed->m_lap > 0) {
                    point = g_route.m_loop;
                }

                for (; (int) point < g_route.m_count; point++) {
                    Vector2 from = Flat(g_route.GetPoint(point, 0.0f));
                    int next = point + 1;

                    if (next >= g_route.m_count) {
                        next = g_route.m_loop;
                    }

                    Vector2 to = Flat(g_route.GetPoint(next, 0.0f));
                    Vector2 delta;
                    delta.x = to.x - from.x;
                    delta.y = to.y - from.y;
                    float x = delta.x;
                    float y = delta.y;
                    total += (float) sqrt(Sqr(x) + Sqr(y));

                    if (point == placed->m_waypoint - 1) {
                        float restY = to.y - placed->m_position.y;
                        float restX = to.x - placed->m_position.x;
                        left = sqrtf(restX * restX + restY * restY);
                        float length = (float) sqrt((double) x * x + (double) y * y);

                        if (left >= length) {
                            left = length;
                        } else if (left <= 0.0f) {
                            left = 0.0f;
                        }
                    } else if (point >= (unsigned int) placed->m_waypoint) {
                        left += Len(x, y);
                    }
                }

                float progress = 1.0f - left / total;

                if (progress >= 1.0f) {
                    progress = 1.0f;
                } else if (progress <= 0.0f) {
                    progress = 0.0f;
                }

                float laps = progress + placed->m_lap;

                if (laps > 0.0f) {
                    if (g_race.m_unk0x04 == 0) {
                        view->m_unk0x24 = placed->m_lap + 1;
                    } else {
                        view->m_unk0x24 = g_race.m_laps;
                    }

                    view->m_unk0x20 = (int) ((float) ((unsigned int) view->m_unk0x24 * g_raceTime) / laps);
                }
            }
        }
    }

    if (g_race.m_mode == 4) {
        if (--g_cameraTime <= 0) {
            g_camera = (g_camera + 1) % g_views.m_count;
            ShowSingleView(g_camera);
            g_cameraTime = 600;
        }
    }

    vehicle = m_vehicles;

    for (unsigned int n = 0; n < g_views.m_count; n++, vehicle++) {
        View* view = vehicle->GetData();

        if (view->IsHuman()) {
            if (vehicle->m_rank != vehicle->m_previousRank) {
                unsigned int flags;

                if (vehicle->m_rank == 1 && vehicle->m_rankFrame &&
                    g_raceClock.m_frames > vehicle->m_rankFrame + 180) {
                    flags = vehicle->m_unk0x134 | 0x200;
                } else {
                    flags = vehicle->m_unk0x134 & ~0x200;
                }

                vehicle->m_unk0x134 = flags;

                vehicle->m_previousRank = vehicle->m_rank;
                vehicle->m_rankFrame = g_raceClock.m_frames;
            } else if ((vehicle->m_unk0x134 & 0x200) == 0x200) {
                if (g_raceClock.m_frames == vehicle->m_rankFrame + 60) {
                    StartSound(g_leaderSounds[g_random.Step() & 1], 0);
                }
            }
        }
    }
}


// FUNCTION: RCRACERS 0x00422df0
bool Vehicles::OnStep(const Message& p_message)
{
    if (g_race.m_state == 5) {
        g_pickups.Update();
        Forward(p_message);
    }

    if (g_startSign) {
        if (g_startSign->m_model && (g_raceClock.m_flags & 0x10)) {
            unsigned int count = 0x15;

            if (g_signNo == 3) {
                count = g_startSign->m_model->GetFrameCount(1) - 1;
            }

            if ((unsigned int) g_startSign->m_poseFrame < count) {
                g_startSign->m_poseFrame++;
            }
        }

        if (g_raceClock.m_frames >= g_stepFrame && IsSoundStarted()) {
            g_signNo++;

            if (g_signNo >= 4) {
                g_models.Remove(g_startSign);
                g_startSign = 0;
            } else if (g_signNo <= 0) {
                StartSound(0xc84, 0);
                g_stepFrame = g_raceClock.m_frames + 90;
            } else {
                g_startSign->Load("start", g_startNames[g_signNo - 1], 0);
                g_startSign->m_poseFrame = 0xb;
                StartSound(g_startSounds[g_signNo - 1], 0);
                g_stepFrame = g_raceClock.m_frames + 90;

                if (g_signNo == 3) {
                    g_running = 1;
                    StartSound(0xbba, 0);
                }
            }
        }
    }

    if (g_running) {
        g_raceTime++;

        if ((unsigned int) g_openEnd > 0) {
            g_openEnd--;

            if (!g_race.m_unk0x04) {
                if (!g_openEnd) {
                    StartSound(0xbbb, 0);
                }

                if ((unsigned int) g_openEnd > 0 && (unsigned int) g_openEnd % 3600 == 0) {
                    unsigned int minutes = (unsigned int) g_openEnd / 3600;

                    if (minutes == g_race.m_time / 10800 || minutes == g_race.m_time / 7200) {
                        if (minutes >= 1 && minutes <= 4) {
                            StartSound(g_minuteSounds[minutes - 1][g_random.Step() & 1], 0);
                        }
                    }
                }
            }
        }
    }

    UpdateRanking();
    return false;
}

// FUNCTION: RCRACERS 0x00423010
bool Vehicles::AllStopped()
{
    bool stopped = true;
    View* view = g_views.m_views;

    for (unsigned int i = 0; i < g_views.m_count; i++, view++) {
        if (!view->IsFinished()) {
            stopped = false;
            break;
        }
    }

    return stopped;
}

// FUNCTION: RCRACERS 0x00423040
bool Vehicles::IsOver()
{
    return AllStopped() && !g_endDelay && IsSoundStarted();
}

// FUNCTION: RCRACERS 0x00423070
Vector3& Vector3::Add(const Vector3& p_vector)
{
    x = p_vector.x + x;
    y = p_vector.y + y;
    z = p_vector.z + z;
    return *this;
}

// FUNCTION: RCRACERS 0x004230a0
Target::Target()
{
    ((Vehicle*) this)->m_model = 0;
}

// a Vector3 with a destructor of its own
struct Direction : public Vector3 {
    ~Direction() {}
};

// inline, so that the static variable has a public name
inline Direction* DirectionBuffer()
{
    static Direction direction;
    return &direction;
}

// FUNCTION: RCRACERS 0x004230c0
Vector3* Vehicle::GetDirection()
{
    Direction* direction = DirectionBuffer();

    direction->x = m_matrix.m[0];
    direction->y = m_matrix.m[2];
    direction->z = m_matrix.m[6];

    return direction;
}

// SYNTHETIC: RCRACERS 0x00423110
// `DirectionBuffer'::`2'::direction

// FUNCTION: RCRACERS 0x00423120
void Target::Unk0x00423120(const Vector3* p_position)
{
    Vehicle* vehicle = (Vehicle*) this;

    float* to = &m_position.x;
    const float* from = &p_position->x;
    to[0] = from[0];
    to[1] = from[1];
    to[2] = from[2];
    m_position.z = g_track.m_grid->GetHeight(m_position);
    vehicle->m_unk0xc4 &= ~0xf;
    vehicle->m_load.x = 0.0f;
    vehicle->m_load.y = 0.0f;
    *(int*) &vehicle->m_unk0xd8 = 0;
    Set(vehicle->m_velocity, 0.0f, 0.0f, 0.0f);
    Set(vehicle->m_spin, 0.0f, 0.0f, 0.0f);
    vehicle->m_wheelContact = 0;
    vehicle->m_wheelAngle.Clear();
}
