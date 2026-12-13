#ifndef PLAYERS_H
#define PLAYERS_H

#include "sim/script.h"

struct TrackList;

// the signed in player, saved in the .ini of the game; name invented
struct Profile {
    void Load(int p_number); // 0x42e5e0, of the player p_number
    void Save(int p_number); // 0x42e630, p_number is unused

    char m_name[0x0c];  // 0x00
    int m_car;          // 0x0c, 1 to 4
    int m_colors[4];    // 0x10, of each car
    int m_levels[4][3]; // 0x20, by car type: tires, shocks and motor
    int m_credits;      // 0x50
    int m_difficulty;   // 0x54, 0 = easy
    int m_races;        // 0x58
    int m_wins;         // 0x5c
    int m_wonCup;       // 0x60
    int m_wonPlace;     // 0x64, in the finished cup m_wonCup, 0 = none
    // the cup under way, a Players from here to the end: m_active, m_mode and entry 0 of them
    unsigned char m_cupActive; // 0x68
    int m_cupMode;             // 0x6c
    char m_unk0x70[0x1188];
    int m_cupCar;              // 0x11f8, 1 to 4
    char m_unk0x11fc[0x334];

    void SetDefaultName(int p_number);                              // 0x42e1b0
    bool Read(const char* p_name);                                  // 0x42e270, from its file
    bool IsNameUsed(unsigned int p_number, const char* p_name);     // 0x42e6e0, by an earlier player
    bool Register(unsigned int p_number);                           // 0x42e790
};

// one of the sixteen players of a cup, name invented
struct PlayerEntry {
    char m_name[0x0c]; // 0x00
    int m_car;         // 0x0c
    int m_color;       // 0x10
    int m_credits;     // 0x14
    int m_points;      // 0x18
    int m_heat;        // 0x1c, of four players
    int m_position;    // 0x20, in the heat
    int m_time;        // 0x24, of the last race
    int m_laps;        // 0x28
    int m_prize;       // 0x2c, won in the last race
    int m_gain;        // 0x30, points of the last race
};

// the players and tracks of a cup: qualifying first, then heats of four; name invented
struct Players {
    bool Begin(int p_mode, TrackList* p_list); // 0x427df0
    void Clear();                              // 0x427eb0
    void StartTrack(int p_track);              // 0x427ed0
    bool NextTrack();                          // 0x428170
    void DrawHeats();                          // 0x428190, after the qualifying
    int GetPrize(int p_place);                 // 0x428230, -1 to -3 of the cup
    void Evaluate();                           // 0x428270, the race is over
    const char* GetName();                     // 0x428790, of the heat of the player
    int GetLaps();                             // 0x4287c0
    void SetupTrack();                         // 0x427cb0
    void SetupViews();                         // 0x427d30, the players of the own heat
    void Add(const char* p_name, int p_car, int p_color); // 0x427da0

    unsigned char m_active;  // 0x0000
    int m_mode;              // 0x0004, the cup
    ScriptInfo m_tracks[18]; // 0x0008
    int m_trackCount;        // 0x1178
    int m_current;           // 0x117c
    int m_inHeats;           // 0x1180
    PlayerEntry m_entries[16]; // 0x1184
    int m_count;             // 0x14c4
};

extern Profile g_profile; // 0x10d91b0
extern Players g_players; // 0x10d9218

#endif
