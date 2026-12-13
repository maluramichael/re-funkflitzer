#ifndef TRACK_H
#define TRACK_H

#include "chaos/misc/simbase.h"
#include "math/vector3.h"
#include "sim/cartype.h"
#include "sim/script.h"

struct Grid;
struct LinePoint;
struct tagPALETTEENTRY;
struct ModelData;

// a point of the world as it appears on screen
struct Projection {
    bool m_visible;  // 0x00
    int m_x;         // 0x04
    int m_y;         // 0x08
    int m_depth;     // 0x0c
    float m_size;    // 0x10, radius on screen
};

// the eye of the race view, name invented, SIZE 0x4c
struct Camera {
    bool Project(const Vector3& p_position, Projection* p_result, float p_radius); // 0x410330
    bool ProjectPoint(const Vector3& p_position, LinePoint* p_result);            // 0x410230
    void SetModel(const void* p_data);                                            // 0x410450

    Vector3 m_position; // 0x00
    Vector3 m_target;   // 0x0c, looked at
    float m_fov;        // 0x18, degrees from the middle to the side
    Matrix3 m_rotation; // 0x1c, into right, depth and up of the screen
    float m_zoom;       // 0x40
    int m_center[2];    // 0x44, on the backdrop
};

// the way around the track, the script properties 104, together with the other settings of the
// track; name invented. The original has one object here, rebuilt code also names parts of it
// as globals of their own.
struct Route {
#ifdef ROUTE_CONSTRUCTOR
    Route() {}
#endif
    int GetStartPart();              // 0x41db50
    void SetStartPart(int p_part);   // 0x41db70
    void Load();                     // 0x41d7d0, the way and the start places
    void LoadPhysics();              // 0x41d550, from the .ini files
    // from the point p_index towards the next one, p_part 0 to 1 across the way
    Vector3 GetPoint(int p_index, float p_part); // 0x41dbc0

    int m_scorePart;              // 0x000, the goal of the score mode
    int m_points[100];            // 0x004, parts of the track
    int m_points2[100];           // 0x194, the other edge of the way
    int m_count;                  // 0x324
    int m_loop;                   // 0x328, where the next round starts
    Vector3 m_positions[100];     // 0x32c
    Vector3 m_directions[100];    // 0x7dc, to the other edge
    int m_surfaces[0x100];        // 0xc8c, by part of the track model, 0 = no way through
    Vector3 m_starts[4];          // 0x108c
    Vector3 m_startDirections[4]; // 0x10bc
    int m_gravityPercent;         // 0x10ec
    float m_unk0x10f0;            // 0x10f0
    float m_frameTime;            // 0x10f4
    float m_gravity;              // 0x10f8
    int m_turnoverTime;           // 0x10fc
    int m_recoverTime;            // 0x1100
    float m_humanMassMult;                   // 0x1104
    float m_easyHumanMassMult;               // 0x1108
    float m_computerExplosionMult;           // 0x110c
    float m_easyComputerExplosionMult;       // 0x1110
    float m_computerSlowDown;                // 0x1114
    float m_easyComputerSlowDown;            // 0x1118
    float m_humanSpeedUp;                    // 0x111c
    float m_easyHumanSpeedUp;                // 0x1120
};

// the loaded track, name from the RTTI of the original; only what rebuilt code uses
// VTABLE: RCRACERS 0x00462ef4
class Track : public SimObject {
public:
    Track();  // 0x41b610
    ~Track(); // 0x41b630
    virtual bool OnMessage(const Message& p_message); // 0x41c7d0

    // the three parts of OnMessage
    bool OnFrame(const Message& p_message);   // 0x41bbe0, copies the track
    bool OnStep(const Message& p_message);    // 0x41c0e0
    bool OnLoading(const Message& p_message); // 0x41c100, the screens before the race

    void Open();         // 0x41b9d0
    void Close();        // 0x41b710
    void Reload();       // 0x41b9f0
    void Refresh();      // 0x41c810, shows the loading screen again
    void LoadPalette();  // 0x41bae0, "load<number>.plx"
    void ApplyPalette(); // 0x41bb40, with the brightness of the options
    tagPALETTEENTRY* GetPalette(); // 0x41bb30
    void SetInfo(const ScriptInfo* p_info); // 0x41b980
    // a file of the track directory, p_number > 0 selects "file_0001_<name>"
    void* LoadFile(int p_number, const char* p_name, int p_flags); // 0x41b8d0
    // the properties 800 to 803 of the scripts
    int GetValue(int p_id);               // 0x440e50, returns 0
    void SetValue(int p_id, int p_value); // 0x41b640

    ScriptInfo m_info;  // 0x08, m_name is the track directory
    ModelData* m_model; // 0x100, track.mod
    Grid* m_grid;       // 0x104, track.grd
    Camera m_camera;    // 0x108
    unsigned char m_palette[0x400]; // 0x154, 256 PALETTEENTRY
    int m_state; // 0x554, 0 = ready
};

// called for every track that has a script
typedef void(__fastcall* TrackCallback)(int p_number, const ScriptInfo* p_info, void* p_param);

int FindTracks(TrackCallback p_callback, void* p_param); // 0x41b770, returns their number
void LoadBackdrop();      // 0x41b930, track.bmx
bool OpenTrackCopy();     // 0x41bca0
bool CopyTrackChunk();    // 0x41bff0
void LoadBackdropDepth(); // 0x41c4b0, track.zbx
void DrawLoadingBar();    // 0x41c500
void DrawRaceTitle();     // 0x41c5b0
void RemoveSwapFile();    // 0x41c830

extern Track g_track; // 0x10d48a0

// globals of the loaded track that follow g_track in memory
extern CarType g_carTypes[4];   // 0x10d5088
extern Route g_route;           // 0x10d6258
extern int g_surfaces[0x100];   // 0x10d6ee4, 0 = no way through
extern float g_unk0x010d7348;   // 0x10d7348
extern float g_frameTime;       // 0x10d734c
extern float g_gravity;         // 0x10d7350, added to the speed of falling things
extern float g_unk0x010d7364;   // 0x10d7364
extern float g_unk0x010d7368;   // 0x10d7368

// called by the loading of a track
// not rebuilt yet, names invented
void StopAllSounds();                                                         // 0x40c9d0
bool IsSoundStarted();                                                        // 0x40cdc0
bool StartTrackMusic(const char* p_name, int p_unused);                       // 0x40c910
void SetBackdropSize(int p_width, int p_height);                              // 0x4133f0
void OpenViews();                                                             // 0x412d60
void DrawBackdropPart(int p_x, int p_y, int p_width, int p_height);           // 0x4134e0
int GetTrackNumber(const char* p_name);                                       // 0x430eb0, 0 = not one of the game
void SetDisplayPalette(tagPALETTEENTRY* p_palette, int p_first, int p_count); // 0x401910

#ifndef SHELL_GAMESCREEN_H // shell/gamescreen.h has the full class
// not rebuilt yet, its first byte stands for the whole object
struct Unk0x0046ff80 {
    void Unk0x00409c60();
};
#endif

extern Unk0x0046ff80 g_unk0x0046ff80; // 0x46ff80

#endif
