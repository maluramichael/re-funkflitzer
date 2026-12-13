#ifndef SELECTION_H
#define SELECTION_H

#include "math/vector3.h"
#include "sim/slot.h"
#include "sim/task.h"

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

#endif
