#ifndef RACE_H
#define RACE_H

#include "chaos/input/controlmap.h"
#include "math/vector3.h"
#include "sim/selection.h"
#include "sim/sprite.h"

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

// one vehicle, not rebuilt yet
struct Vehicle : public Target {
    // the way it looks, overwritten by the next call
    Vector3* GetDirection(); // 0x4230c0

    char m_unk0x28[0x30];
    Vector3 m_spin;          // 0x58
    char m_unk0x64[0x30];
    int m_waypoint;          // 0x94
    char m_unk0x98[0x2c];
    int m_unk0xc4;           // 0xc4, 1 = turbo
    char m_unk0xc8[0x6c];
    int m_unk0x134;          // 0x134
    char m_unk0x138[0x308];
    unsigned int m_rank;     // 0x440
    char m_unk0x444[0x20];
    int m_unk0x464;          // 0x464
    char m_unk0x468[8];
    int m_unk0x470;          // 0x470
    int m_unk0x474;          // 0x474
    char m_unk0x478[0x20];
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

    char m_unk0x00[8];
    Vehicle m_vehicles[4]; // 0x08
    char m_unk0x1268[0x40];
    int m_particleColor;   // 0x12a8
    unsigned int m_flags;  // 0x12ac, 0x200 and 0x400 change the gravity of particles
};

struct Players {
    int GetLaps(); // 0x4287c0
};

// one of the objects of the list at 0x10d4878, SIZE 0x1c
struct Unk0x010d4878Entry {
    int Unk0x0041adf0(int p_id);               // 0x41adf0
    void Unk0x0041ae60(int p_id, int p_value); // 0x41ae60
    void Unk0x0041af20(int p_value);           // 0x41af20
    void Unk0x0041b050(int p_value);           // 0x41b050
    void Unk0x0041b1a0();                      // 0x41b1a0

    char m_unk0x00[0x1c];
};

struct Unk0x010d4878 {
    void Unk0x0041b200();
    void Unk0x0041b210(); // 0x41b210

    Unk0x010d4878Entry* m_entries; // 0x00
    int m_count;                   // 0x04
};

struct Unk0x010d2ea8 {
    void Unk0x0041ab80(int p_vehicle, int p_type);
    void Unk0x0041abe0();
    void Unk0x0041ac20();
    void Unk0x0041ac50();
    void Unk0x0041aa40();
    void Unk0x0041ab40();
};

// not rebuilt yet, their first byte stands for the whole object
extern Vehicles g_vehicles;          // 0x10d7db0
extern Players g_players;            // 0x10d9218
extern Unk0x010d2ea8 g_unk0x010d2ea8;
extern Unk0x010d4878 g_unk0x010d4878; // 0x10d4878

bool SelectView(unsigned int p_view); // 0x412f20
void Unk0x00413090();
void Unk0x00413590();
void Unk0x004018f0(const char* p_title);
// sound p_sound of the game, p_params 0 = defaults
int StartSound(int p_sound, const void* p_params);               // 0x40cc80
int StartSoundAt(int p_sound, const Vector3& p_position, const void* p_params); // 0x40cca0

void CloseNetworkRace();         // 0x40c8a0
void CloseLocalRace();           // 0x40c940
void ShowMenu();                 // 0x4018b0
bool StartMusic(int p_unused);   // 0x40ca00

#endif
