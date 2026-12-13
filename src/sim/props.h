#ifndef PROPS_H
#define PROPS_H

#include "math/vector3.h"

struct BitmapSet;
struct ModelData;

// an animated model the scripts place in the world, name invented, SIZE 0x60
struct Prop {
    void Load();    // 0x417f30
    void Release(); // 0x417f80
    void MarkDirty();
    void Draw();
    // the properties 900 to 913 of the scripts
    int GetValue(int p_id);
    void SetValue(int p_id, int p_value);
    void SetFrame(int p_frame);
    void NextFrame();
    void Init();
    void SetPosition(const Vector3* p_position); // 0x418820
    void SetRotation(const Vector3* p_rotation); // 0x418840

    unsigned int m_flags;   // 0x00, 1 = shown
    int m_number;           // 0x04, of the files in the track directory
    unsigned int m_frame;   // 0x08, from 1, 0 = hidden
    int m_frameCount;       // 0x0c
    Vector3 m_position;     // 0x10
    Vector3 m_rotation;     // 0x1c
    Matrix3 m_matrix;       // 0x28
    int m_part;             // 0x4c, of the track parts it is fixed to, 0 = none
    int m_unk0x50[2];       // 0x50
    ModelData* m_model;     // 0x58, "mod"
    BitmapSet* m_bitmaps;   // 0x5c, "bmx"
};

// all props of a track, name invented
struct PropList {
    void Init();
    void Release();
    void MarkDirty(); // only the shown ones
    void Draw();      // only the shown ones
    Prop* Get(int p_number); // 0x418bc0

    Prop* m_entries; // 0x00, numbered from 1
    int m_count;     // 0x04
};

extern PropList g_props;      // 0x10d2e38
extern int g_shownPropCount;  // 0x10d2e30
extern Prop* g_shownProps[10]; // 0x10d2e40

void CollectShownProps(); // 0x4187d0

#endif
