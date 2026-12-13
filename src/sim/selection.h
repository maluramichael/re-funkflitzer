#ifndef SELECTION_H
#define SELECTION_H

#include "math/vector3.h"
#include "sim/slot.h"

// what the distances of the scripts are measured to, name invented
struct Target : public Slot {
    void Unk0x00423120(const Vector3* p_position); // 0x423120
    int Unk0x0041dd70(int p_id);                   // 0x41dd70
    void Unk0x0041de40(int p_id, int p_value);     // 0x41de40

    int m_type;         // 0x04, of the car types of the track
    int m_unk0x08;      // 0x08
    int m_unk0x0c;      // 0x0c
    char m_unk0x10[0xc];
    Vector3 m_position; // 0x1c
};

// not rebuilt yet, name invented
// one of the objects of the list, SIZE 0x24
struct Unk0x010d4888Entry {
    int Unk0x0041b2f0(int p_id);               // 0x41b2f0
    void Unk0x0041b330(int p_id, int p_value); // 0x41b330
    void Unk0x0041b340();                      // 0x41b340
    void Unk0x0041b380();                      // 0x41b380
    void Unk0x0041b3b0();                      // 0x41b3b0

    char m_unk0x00[0x24];
};

struct Unk0x010d4888 {
    void Unk0x0041b460();    // 0x41b460
    Target* Unk0x0041b490(); // 0x41b490

    Unk0x010d4888Entry* m_entries; // 0x00, numbered from 0, entry 0 is not used
    int m_count;                   // 0x04
    void* m_unk0x08;
};

extern Unk0x010d4888 g_unk0x010d4888; // 0x10d4888

#endif
