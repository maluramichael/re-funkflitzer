#include "sim/race.h"
#include "chaos/graph/font.h"
#include "chaos/graph/palette.h"
#include "chaos/misc/frameclock.h"
#include "sim/dirty.h"
#include "sim/messages.h"
#include "sim/particles.h"
#include "sim/script.h"
#include "sim/track.h"
#include "sim/view.h"
#include "sim/vmodel.h"

// defined in stubs.cpp: here their constructors would take over the $E names of later files
extern SimGroup g_simulation;
extern FrameClock g_raceClock;
extern Font g_font;

// GLOBAL: RCRACERS 0x010d1bd4
int g_raceResult;

// escape was pressed, J leaves the race
// GLOBAL: RCRACERS 0x010d1bd8
unsigned char g_quitAsked;

// GLOBAL: RCRACERS 0x010da970
int g_unk0x010da970;

// GLOBAL: RCRACERS 0x010da974
int g_lapCount;

// GLOBAL: RCRACERS 0x010dbf74
int g_pressedKey;

// FUNCTION: RCRACERS 0x00413800
void Race::Start()
{
    m_controls.Load("game.ini");

    if (!m_state) {
        g_raceResult = 0;

        if (g_unk0x010da970) {
            m_unk0x04 = 0;
        } else {
            m_unk0x04 = 1;
        }

        if (m_mode == 1) {
            m_laps = g_players.GetLaps();
        } else {
            m_laps = g_lapCount;
        }

        m_time = m_laps * 3600;
        g_input.ResetKeyQueue();
        ResetDirtyRects();
        g_raceClock.Reset();
        m_paused = 0;
        g_simulation.Clear();
        g_simulation.Add(&g_input);
        g_simulation.Add(&g_track);
        g_simulation.Add(&g_script);
        g_simulation.Add((SimObject*) &g_vehicles);
        g_simulation.Add(&g_messages);
        m_state = 1;
    }

    StartMusic(0);
}

// FUNCTION: RCRACERS 0x004138f0
void Race::End()
{
    if (m_state) {
        m_state = 0;

        if (g_raceResult == 1) {
            CloseNetworkRace();
        } else {
            CloseLocalRace();
        }

        g_track.Close();
        ResetDirtyRects();
        g_simulation.Clear();
        ShowMenu();
        StartMusic(0);
    }
}

// FUNCTION: RCRACERS 0x00413940
bool Race::IsRunning()
{
    return m_state != 0;
}

// FUNCTION: RCRACERS 0x00413950
bool Race::IsFinished()
{
    return m_state == 6;
}

// FUNCTION: RCRACERS 0x00413960
void Race::Finish(int p_result)
{
    if (m_state) {
        m_state = 6;
        g_raceResult = p_result;
    }
}

// FUNCTION: RCRACERS 0x00413980
void Race::Abort()
{
    if (m_state) {
        Finish(0);
    }
}

// FUNCTION: RCRACERS 0x00413990
int Race::GetResult()
{
    return g_raceResult;
}

// FUNCTION: RCRACERS 0x004139a0
void Race::Update()
{
    if (IsRunning()) {
        if (!m_paused && g_pressedKey == 0x1b) {
            if (m_mode == 1 || m_state == 5) {
                if (g_vehicles.AllStopped()) {
                    Finish(1);
                } else {
                    m_paused = 1;
                    g_quitAsked = 1;
                }
            } else {
                Abort();
            }
        } else if (m_paused && g_quitAsked) {
            switch (g_pressedKey) {
            case 0x1b:
            case 'N':
            case 'n':
                m_paused = 0;
                break;
            case 'J':
            case 'j':
                Abort();
                break;
            }
        }
    }

    ControlMessage* message;

    while ((message = m_controls.NextMessage()) != 0) {
        if (message->m_control == 0x23) {
            m_paused = !m_paused;
            g_quitAsked = 0;
        }
    }

    switch (m_state) {
    case 1:
        Load();
        break;
    case 2:
        if (g_track.m_model) {
            m_state = 4;
        }
        break;
    case 4:
        m_state = 5;
        break;
    case 5:
        if (g_vehicles.IsOver()) {
            CheckFinish();
        }
        break;
    }
}

// FUNCTION: RCRACERS 0x00413b20
void Race::Draw()
{
    Update();

    if (m_state > 1 && m_state < 6) {
        Message begin;
        begin.m_id = 0x1001;
        g_simulation.OnMessage(begin);

        while ((!m_paused || g_track.m_state) && g_raceClock.Tick()) {
            Message step;
            step.m_id = 0x1002;
            g_simulation.OnMessage(step);
        }

        g_screen.Lock();

        if (!g_track.m_state) {
            for (unsigned int i = 0; i < g_views.m_count; i++) {
                if (SelectView(i)) {
                    g_vehicles.SetView(i);
                    Unk0x00413590();
                    g_models.RestoreBackground();
                    g_unk0x010d2e38.Unk0x00418c50();
                    g_vehicles.Unk0x00421ac0();
                    g_unk0x010d2ea8.Unk0x0041ac20();
                    g_sprites.Prepare();
                    g_sprites.DrawBelow();
                    // the empty function of VModel::Load, here without its argument
                    ((void (*)()) DoNothing)();
                    g_models.DrawSolid();
                    g_unk0x010d2e38.Unk0x00418c80();
                    g_vehicles.Unk0x00421c60();
                    g_unk0x010d2ea8.Unk0x0041ac50();
                    g_particles.Draw();
                    g_sprites.DrawAbove();
                    g_models.DrawOverlay();
                    g_vehicles.Unk0x00421df0();
                    Unk0x00413090();
                }
            }

            g_vehicles.Unk0x00422530();
            g_messages.OnDraw(0);

            if (m_paused) {
                const char* text = "Angehalten";

                if (g_quitAsked) {
                    text = m_mode == 1 ? "Strecke verlassen? (J/N)" : "Rennen verlassen? (J/N)";
                }

                int width = g_font.GetTextWidth((const unsigned char*) text);
                int height = g_font.m_data->m_height;
                Rect box;

                box.x = (g_screen.m_first.m_width - width) / 2 - 10;
                box.y = (g_screen.m_first.m_height - height) / 2 - 10;
                box.right = (g_screen.m_first.m_width + width) / 2 + 10;
                box.bottom = (height + g_screen.m_first.m_height) / 2 + 10;

                g_screen.m_stipple = 1;
                g_screen.FillRect(&box, g_fixedColorIndex[0]);
                g_screen.m_stipple = 0;
                g_messages.Print(text, 0, 0, g_fixedColorIndex[16], &g_font);
            }
        } else {
            Message loading;
            loading.m_id = 0x1003;
            g_track.OnMessage(loading);
        }

        g_raceClock.EndFrame();
        g_screen.Unlock();
        g_screen.Flip();
    }
}

// FUNCTION: RCRACERS 0x00413da0
void Race::Restart()
{
    if (m_state == 5) {
        g_track.Close();
        g_track.Reload();
        m_state = 2;
    }
}

// FUNCTION: RCRACERS 0x00413dd0
void Race::Load()
{
    g_track.Open();
    m_state = 2;
}

// FUNCTION: RCRACERS 0x00413df0
void Race::CheckFinish()
{
    if (m_state == 5) {
        Finish(1);
    }
}
