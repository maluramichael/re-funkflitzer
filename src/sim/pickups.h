#ifndef PICKUPS_H
#define PICKUPS_H

struct BitmapSet;

// what can be picked up on the track, name invented
struct PickupType {
    int m_color;       // 0x00
    int m_duration;    // 0x04
    BitmapSet* m_icon; // 0x08, "<name>I.bmx"
};

// one pickup lying on the track, SIZE 0x18
struct Pickup {
    int m_type;           // 0x00, 0 = free
    char m_unk0x04[0x14]; // 0x04
};

// all pickups of a race, name invented
class Pickups {
public:
    void Clear();
    void Load();
    void Release();

    Pickup m_pickups[20];   // 0x00
    int m_unk0x1e0;         // 0x1e0
    unsigned int m_unk0x1e4; // 0x1e4
};

#endif
