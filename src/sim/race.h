#ifndef RACE_H
#define RACE_H

#include "chaos/input/controlmap.h"
#include "math/vector3.h"
#include "sim/selection.h"
#include "sim/sounds.h"
#include "sim/sprite.h"
#include "sim/vehicle.h"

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
    void Draw();
    void Restart();

    // states 1 and 5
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

// the other objects of a race, not rebuilt yet; only Vehicles has its name from the RTTI
struct Vehicles {
    bool AllStopped();                  // 0x423010
    bool IsOver();                      // 0x423040
    void SetView(unsigned int p_view);  // 0x4218f0
    void Unk0x00421ac0();
    void Unk0x00421c60();
    void Unk0x00421df0();
    void Unk0x00422530();
    void Unk0x004210b0();
    void Unk0x00421590();

    char m_unk0x00[8];
    Vehicle m_vehicles[4]; // 0x08
    Vehicle* m_current;    // 0x1268, the one scripts act for by default
    char m_unk0x126c[8];
    bool m_running;        // 0x1274, set once the race has started
    char m_unk0x1275[0xf];
    Vehicle* m_leader;     // 0x1284, the best human placed one
    char m_unk0x1288[0x20];
    int m_particleColor;   // 0x12a8
    unsigned int m_flags;  // 0x12ac, 0x200 and 0x400 change the gravity of particles
};

struct Players {
    int GetLaps();         // 0x4287c0
    const char* GetName(); // 0x428790
};

// not rebuilt yet, their first byte stands for the whole object
extern Vehicles g_vehicles;          // 0x10d7db0
extern Players g_players;            // 0x10d9218

bool SelectView(unsigned int p_view); // 0x412f20
void Unk0x00413090();
void Unk0x00413590();
void Unk0x004018f0(const char* p_title);
void CloseNetworkRace();         // 0x40c8a0
void CloseLocalRace();           // 0x40c940
void ShowMenu();                 // 0x4018b0
bool StartMusic(int p_unused);   // 0x40ca00

#endif
