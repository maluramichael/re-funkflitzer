#ifndef TRACKPART_H
#define TRACKPART_H

#include "math/vector3.h"

// name invented
struct TrackPart {
    // the properties 200 to 210 of the scripts
    int GetValue(int p_id);

    unsigned int m_flags; // 0x00, 1 = active
    int m_part;           // 0x04, of the track model
    int m_unk0x08;        // 0x08
    int m_unk0x0c;        // 0x0c
    int m_unk0x10;        // 0x10
    int m_unk0x14;        // 0x14
    Vector3 m_position;   // 0x18
    int m_frame;          // 0x24
    int m_frameCount;     // 0x28
};

#endif
