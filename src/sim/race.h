#ifndef RACE_H
#define RACE_H

#include "chaos/input/controlmap.h"

// the running race: from loading the track to the finish
// name invented, the class has no RTTI
class Race {
public:
    void Start();
    void End();
    bool IsRunning();
    bool IsFinished();
    void Finish(int p_result);
    void Abort();
    static int GetResult();
    void Update();

    // state 1 and 5, not rebuilt yet
    void Load();
    void CheckFinish();

    int m_mode;            // 0x00, 1 = one of the laps counts depends on the players
    int m_unk0x04;         // 0x04
    int m_time;            // 0x08
    int m_laps;            // 0x0c
    unsigned char m_paused; // 0x10
    int m_state;           // 0x14, 0 = no race, 6 = finished
    ControlMap m_controls; // 0x18
};

// the objects of a race that get its messages, not rebuilt yet
struct Track {
    void Open();  // 0x41b9d0
    void Close(); // 0x41b710
};

struct Vehicles {
    bool AllStopped(); // 0x423010
    bool IsOver();     // 0x423040
};

struct Players {
    int GetLaps(); // 0x4287c0
};

// not rebuilt yet, their first byte stands for the whole object
extern Track g_track;            // 0x10d48a0
extern Vehicles g_vehicles;      // 0x10d7db0
extern Players g_players;        // 0x10d9218
extern char g_unk0x010d2e08;
extern char g_unk0x010d2978;

void CloseNetworkRace();         // 0x40c8a0
void CloseLocalRace();           // 0x40c940
void ShowMenu();                 // 0x4018b0
bool StartMusic(int p_unused);   // 0x40ca00

#endif
