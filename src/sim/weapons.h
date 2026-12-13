#ifndef WEAPONS_H
#define WEAPONS_H

#include "math/vector3.h"

struct BitmapSet;

struct Vehicle;
class VModel;

// one point of a trail, the original calls an empty constructor for each
struct TrailPoint : public Vector3 {
    TrailPoint() {}
};

// where a puff of a trail is on screen, right and bottom inclusive; its empty constructor is folded
// into the one of TrailPoint in the original
struct TrailBox {
    TrailBox() {}
    int m_left;
    int m_top;
    int m_right;
    int m_bottom;
};

// the particle trail behind a weapon, name invented, SIZE 0x160; point 0 is where it starts
struct Trail {
    void Start(void* p_bitmap, float p_size);                                  // 0x40fec0
    void Add(const Vector3* p_position, const Vector3* p_velocity, unsigned char p_stipple); // 0x40fee0
    void Prepare();                                                            // 0x40ffb0
    void Draw();                                                               // 0x410100

    BitmapSet* m_bitmaps;           // 0x00
    float m_size;                   // 0x04
    TrailPoint m_positions[8];      // 0x08
    TrailPoint m_velocities[8];     // 0x68
    TrailBox m_boxes[8];            // 0xc8
    unsigned short m_depths[8];     // 0x148
    int m_visible;                  // 0x158, a bit per point
    int m_stippled;                 // 0x15c, a bit per point
};

// one animated picture at a point of the world, name invented, SIZE 0x0c
struct Billboard {
    void Set(BitmapSet* p_bitmaps, float p_size);                    // 0x40fd40
    void Draw(const Vector3& p_position, unsigned char p_stipple);   // 0x40fd60
    bool Next();                                                     // 0x40fe90

    BitmapSet* m_bitmaps; // 0x00
    float m_size;         // 0x04
    int m_frame;          // 0x08
};

// a vector with operators of its own, copied value by value; name invented
struct Coord : public Vector3 {
    Coord& operator=(const Vector3& p_vector)
    {
        x = p_vector.x;
        y = p_vector.y;
        z = p_vector.z;
        return *this;
    }

    Coord& operator*=(float p_factor)
    {
        x *= p_factor;
        y *= p_factor;
        z *= p_factor;
        return *this;
    }

    Coord& operator+=(const Vector3& p_vector)
    {
        x = p_vector.x + x;
        y = p_vector.y + y;
        z = p_vector.z + z;
        return *this;
    }
};

// one thing a vehicle has used: thrown, fired or switched on; name invented, SIZE 0x19c
struct Weapon {
    // thrown behind the vehicle
    void Drop();
    void UpdateDrop();
    void StartTurbo();
    void UpdateTurbo();
    void FireRocket();
    void UpdateRocket();
    void DrawRocket();
    void StartBubble();
    void UpdateBubble();
    void StartOil();
    void UpdateOil();
    void DrawOil();
    void StartOctopus();
    void UpdateOctopus();
    void DrawOctopus();
    bool Start(int p_vehicle, int p_type);
    void Stop();
    void Update();

    int m_vehicle;         // 0x00
    int m_type;            // 0x04, of g_pickupNames
    int m_state;           // 0x08
    int m_unk0x0c;         // 0x0c
    int m_timer;           // 0x10
    int m_sound;           // 0x14, the sound that loops while it is used
    Coord m_position;      // 0x18
    Coord m_velocity;      // 0x24
    VModel* m_model;       // 0x30
    Trail m_trail;         // 0x34
    Vehicle* m_target;     // 0x194
    unsigned int m_waypoint; // 0x198
};

// all weapons in use, name invented
struct WeaponList {
    void Init();
    void Release();
    void Clear();
    bool Use(int p_vehicle, int p_type);
    bool IsUsing(int p_vehicle);
    void Update();
    void Prepare();
    void Draw();

    Weapon m_weapons[16];
};

extern WeaponList g_weapons; // 0x10d2ea8

// p_sound of the explosion, the vehicle that caused it
void Explode(int p_sound, int p_vehicle, const Vector3& p_position); // 0x4193a0

// of the palette of the track
int GetTrackColor(int p_red, int p_green, int p_blue); // 0x4101d0

#endif
