#ifndef SELECTION_H
#define SELECTION_H

#include "math/vector3.h"

// what the distances of the scripts are measured to, name invented
struct Target {
    char m_unk0x00[0x1c];
    Vector3 m_position; // 0x1c
};

// not rebuilt yet, name invented
struct Unk0x010d4888 {
    Target* Unk0x0041b490(); // 0x41b490

    int m_unk0x00; // 0x00
    int m_count;   // 0x04
    void* m_unk0x08;
};

extern Unk0x010d4888 g_unk0x010d4888; // 0x10d4888

#endif
