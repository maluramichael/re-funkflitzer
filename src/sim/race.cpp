#include "sim/race.h"
#include "chaos/misc/frameclock.h"
#include "sim/dirty.h"

// defined in stubs.cpp: here their constructors would take over the $E names of later files
extern SimGroup g_simulation;
extern FrameClock g_raceClock;

// GLOBAL: RCRACERS 0x010d1bd4
int g_raceResult;

// escape was pressed, J leaves the race
// GLOBAL: RCRACERS 0x010d1bd8
unsigned char g_quitAsked;

// GLOBAL: RCRACERS 0x010d49a0
int g_unk0x010d49a0;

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
        g_simulation.Add((SimObject*) &g_track);
        g_simulation.Add((SimObject*) &g_unk0x010d2e08);
        g_simulation.Add((SimObject*) &g_vehicles);
        g_simulation.Add((SimObject*) &g_unk0x010d2978);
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
        if (g_unk0x010d49a0) {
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
