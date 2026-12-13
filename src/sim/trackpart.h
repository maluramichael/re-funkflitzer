#ifndef TRACKPART_H
#define TRACKPART_H

#include "math/vector3.h"

// name invented, SIZE 0x2c
struct TrackPart {
    // the properties 200 to 210 of the scripts
    int GetValue(int p_id);
    void SetValue(int p_id, int p_value);
    // moves the part to where the frame of the model has it
    void SetFrame(int p_frame);
    void NextFrame();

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

// all parts of a track that the scripts control, name invented
struct TrackPartList {
    // 0 if the scripts do not control the part p_part of the track model
    TrackPart* Get(int p_part);
    // the part of the track model at p_position, 0 if there is none
    int FindAt(const Vector3& p_position);
    void MapParts();

    TrackPart* m_parts; // 0x00, numbered from 1
    int m_count;        // 0x04
};

extern TrackPartList g_trackParts; // 0x10d29f8

#endif
