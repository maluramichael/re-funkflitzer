#ifndef PICKUPS_H
#define PICKUPS_H

#include "math/vector3.h"

struct Bitmap;
struct BitmapSet;
class VModel;

// what can be picked up on the track, name invented
struct PickupType {
    int m_color;       // 0x00
    int m_duration;    // 0x04
    BitmapSet* m_icon; // 0x08, "<name>I.bmx"
};

// one pickup lying on the track, SIZE 0x18
struct Pickup {
    int m_type;         // 0x00, 0 = free
    int m_time;         // 0x04, frames until it can be picked up again
    Vector3 m_position; // 0x08
    VModel* m_model;    // 0x14
};

// all pickups of a race, name invented
class Pickups {
public:
    void Clear();
    void Update();
    void Load();
    void Release();
// only for the script functions: one more declaration here changes the code of Track::OnLoading
#ifdef PICKUPS_ADD
    Pickups() {} // builds nothing, as in the original
    bool Add(const Vector3* p_position, int p_type); // 0x416710, false = no room
#endif

    Pickup m_pickups[20];   // 0x00
    int m_frame;              // 0x1e0, of the animation
    unsigned int m_nextFrame; // 0x1e4, time of the next one
};

extern Pickups g_pickups; // 0x10d2bd0
extern const char* g_pickupNames[8]; // 0x469818

// what a vehicle has picked up, name invented
struct PickupSlot {
    void Init(int p_vehicle);
    Bitmap* GetIcon();
    int GetType();
    int GetCount();
    // p_fire: the key is pressed
    void Use(bool p_fire);
    // takes the pickup at p_position
    void Collect(const Vector3* p_position);
    void Set(int p_type);
    void Fill(int p_type)
    {
        m_count = 1;
        m_type = p_type;
        m_cooldown = 0;
    }

    int m_vehicle;  // 0x00
    int m_type;     // 0x04, 0 = empty
    int m_cooldown; // 0x08, frames until it can be used again
    int m_count;    // 0x0c
};

#endif
