#ifndef RACE_H
#define RACE_H

#include "chaos/misc/simbase.h"
#include "chaos/input/controlmap.h"
#include "math/vector3.h"
#include "sim/selection.h"
#include "sim/sounds.h"
#include "sim/sprite.h"
#include "sim/vehicle.h"

class VModel;
struct View;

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
    int GetResult();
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
// names of the methods invented
// VTABLE: RCRACERS 0x00463198
struct Vehicles : public SimObject {
    virtual bool OnMessage(const Message& p_message); // 0x4227e0

    void Init();      // 0x421010, once at the start of the program
    void Load();      // 0x4210b0, when the script of the track starts the race
    void Release();   // 0x421590
    // the keys and the joystick of a player, used if there is no control<number>.ini
    void SetDefaultControls(int p_player); // 0x4216b0
    void SetView(unsigned int p_view);     // 0x4218f0, scrolls to its vehicle
    void Prepare();                        // 0x421ac0, before the models of a view are drawn
    void Draw();                           // 0x421c60
    void DrawNames();                      // 0x421c90
    void DrawStatus();                     // 0x421df0, name, lap and pickup of a view
    void DrawTime();                       // 0x422100
    void DrawMap();                        // 0x422370
    void DrawOverlay();                    // 0x422530, once per frame after the views
    void Forward(const Message& p_message); // 0x422820, to every vehicle that still takes part
    bool OnFrame(const Message& p_message); // 0x4228a0, message 0x1001
    void UpdateRanking();                   // 0x4228c0
    bool OnStep(const Message& p_message);  // 0x422df0, message 0x1002
    bool AllStopped();                      // 0x423010
    bool IsOver();                          // 0x423040

    Vehicle m_vehicles[4]; // 0x08
    Vehicle* m_current;    // 0x1268, the one scripts act for by default
    Vehicle* m_viewVehicle; // 0x126c
};

// globals of vehicle.cpp that follow g_vehicles in memory
extern VModel* g_startSign;   // 0x10d9020, "ready", "set", "go"
extern bool g_running;        // 0x10d9024, set once the race has started
extern unsigned int g_stepFrame; // 0x10d9028, of the next step of the start sign
extern unsigned char g_passive;  // 0x10d902c, the vehicles are not driven here
extern View* g_view;             // 0x10d9030, the one that is drawn
extern Vehicle* g_leader;        // 0x10d9034, the best human placed one
extern unsigned int g_camera;    // 0x10d9038, the view a demo shows
extern int g_cameraTime;         // 0x10d903c, frames until it changes
extern unsigned int g_banners;   // 0x10d9040, bits 1, 2 and 4: the pictures that are in the backdrop

// the cheats that are on, 0x200 and 0x400 change the gravity of particles
struct Cheats {
    void Clear();          // 0x427b60
    void Type(int p_key);  // 0x427b90, a key of a cheat code

    unsigned int m_flags; // 0x00
};

extern Cheats g_cheats; // 0x10d905c

extern int g_openEnd;           // 0x10d7380, not 0: frames that are left
extern unsigned int g_raceTime; // 0x10d739c
extern int g_endDelay;          // 0x10d73a0, frames until the race ends
extern unsigned int g_scrollTime; // 0x10d73a4, the mouse scrolls again then

// not rebuilt yet, their first byte stands for the whole object
extern Vehicles g_vehicles;          // 0x10d7db0

bool SelectView(unsigned int p_view); // 0x412f20
void FinishView(); // 0x413090
void Unk0x00413590();
void Unk0x004018f0(const char* p_title);
void StopMusicTrack();           // 0x40c8a0
bool PlayMenuMusic();            // 0x40c940
void ShowMenu();                 // 0x4018b0
bool StartMusic(int p_unused);   // 0x40ca00

#endif
