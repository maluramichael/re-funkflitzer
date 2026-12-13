#ifndef TRACK_H
#define TRACK_H

#include "chaos/misc/simbase.h"
#include "math/vector3.h"

struct Grid;
struct LinePoint;
struct ModelData;

// a point of the world as it appears on screen
struct Projection {
    bool m_visible;  // 0x00
    int m_x;         // 0x04
    int m_y;         // 0x08
    int m_depth;     // 0x0c
    float m_size;    // 0x10, radius on screen
};

// not rebuilt yet, name invented
struct Camera {
    bool Project(const Vector3& p_position, Projection* p_result, float p_radius); // 0x410330
    bool ProjectPoint(const Vector3& p_position, LinePoint* p_result);            // 0x410230

    Vector3 m_position; // 0x00
    char m_unk0x0c[0x40];
};

// the way around the track, the script properties 104
struct Unk0x010d6258 {
    int Unk0x0041db50();             // 0x41db50
    void Unk0x0041db70(int p_value); // 0x41db70

    int m_unk0x00;       // 0x00
    int m_points[200];   // 0x04, parts of the track
    unsigned int m_count; // 0x324
    int m_loop;          // 0x328, where the next round starts
};

// the measures of one kind of car, SIZE 0x474
struct CarType {
    int m_unk0x00;
    float m_length; // 0x04
    char m_unk0x08[0x46c];
};

// the loaded track, name from the RTTI of the original; only what rebuilt code uses
class Track : public SimObject {
public:
    virtual bool OnMessage(const Message& p_message); // 0x41c7d0

    void Open();   // 0x41b9d0
    void Close();  // 0x41b710
    void Reload(); // 0x41b9f0
    // a file of the track directory, p_number > 0 selects "file_0001_<name>"
    void* LoadFile(int p_number, const char* p_name, int p_flags); // 0x41b8d0
    // the properties 800 to 803 of the scripts
    int GetValue(int p_id);                // 0x440e50, returns 0
    void SetValue(int p_id, int p_value);  // 0x41b640

    char m_name[0xf8]; // 0x08, of the track directory
    ModelData* m_model; // 0x100, track.mod
    Grid* m_grid;       // 0x104, track.grd
    Camera m_camera;    // 0x108
    char m_unk0x154[0x400];
    int m_state; // 0x554, 0 = ready
    char m_unk0x558[0x290];
    CarType m_carTypes[4];   // 0x7e8
    Unk0x010d6258 m_route;   // 0x19b8
    char m_unk0x1ce4[0x960];
    int m_surfaces[0x100];   // 0x2644, 0 = no way through
    char m_unk0x2a44[0x64];
    float m_unk0x2aa8;       // 0x2aa8
    float m_frameTime;       // 0x2aac
    float m_gravity;         // 0x2ab0, added to the speed of falling things
    char m_unk0x2ab4[0x10];
    float m_unk0x2ac4;       // 0x2ac4
    float m_unk0x2ac8;       // 0x2ac8
};

extern Track g_track; // 0x10d48a0

#endif
