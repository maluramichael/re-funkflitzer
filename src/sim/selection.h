#ifndef SELECTION_H
#define SELECTION_H

#include "math/vector3.h"
#include "sim/slot.h"
#include "sim/task.h"

// what the distances of the scripts are measured to, name invented
struct Target : public Slot {
    Target();                                      // 0x4230a0
    void Unk0x00423120(const Vector3* p_position); // 0x423120
    // the properties of the scripts that every kind of vehicle has
    void Release();                       // 0x4238b0, frees the model
    int GetValue(int p_id);               // 0x4238d0
    void SetValue(int p_id, int p_value); // 0x423a60

    int m_type;         // 0x04, of the car types of the track
    int m_unk0x08;      // 0x08
    int m_unk0x0c;      // 0x0c
    int m_levels[3];    // 0x10, of the upgrades: tires, shocks and motor
    Vector3 m_position; // 0x1c
};

#endif
