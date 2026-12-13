#ifndef VMODEL_H
#define VMODEL_H

#include "math/vector3.h"

struct BitmapSet;

// bounding box of a part
struct ModelPart {
    char m_unk0x00[0x28];
    Vector3 m_min; // 0x28
    Vector3 m_max; // 0x34
};

// where a model is drawn
struct ModelTransform {
    int m_unk0x00;      // 0x00
    Vector3 m_position; // 0x04
    Matrix3 m_rotation; // 0x10
    int m_shadow;       // 0x34
    float m_scale;      // 0x38
};

// the same for one part that turns on its own
struct PartTransform {
    Vector3 m_offset;   // 0x00
    Matrix3 m_rotation; // 0x0c
    int m_unk0x30[3];   // never written, the original leaves room for them
};

struct ModelData;

// 0x4156b0: an empty function; the linker of the original folded all empty functions into this one
void DoNothing(ModelData* p_model);

// a .mod file, the parts are numbered from 1
struct ModelData {
    void DrawPart(int p_part, const ModelTransform* p_transform, const PartTransform* p_partTransform); // 0x415070

    char m_unk0x00[0x24];
    int m_partCount;      // 0x24
    int m_partOffsets[1]; // 0x28
};

// an object in the race view: a vehicle or a thing on the track
class VModel {
public:
    void Load(const char* p_name, const char* p_textureName, const char* p_otherName);
    void Clear();
    void Draw();

    unsigned int m_flags;       // 0x00, 1 = in use, 4 = fixed to the screen, 8 = does not write depth
    unsigned int m_stippleParts;     // 0x04, one bit per part
    unsigned int m_transparentParts; // 0x08
    unsigned int m_frame;            // 0x0c, of the animated textures
    float m_scale;                   // 0x10
    Vector3 m_position;              // 0x14
    Vector3 m_rotation;              // 0x20
    int m_ownPart;                   // 0x2c, part with its own rotation, 0 = none
    Vector3 m_partRotation;          // 0x30
    int m_unk0x3c;
    float m_partScale;       // 0x40
    ModelData* m_model;      // 0x44, "<name>.mod"
    ModelData* m_shadow;     // 0x48, "<name>_.mod"
    BitmapSet* m_texture;    // 0x4c, "<texture>.bmx"
    BitmapSet* m_shadowTexture; // 0x50
    float m_radius;          // 0x54
};

// all objects of a race, name invented
class VModelList {
public:
    void Clear();
    VModel* Add(const char* p_name);
    void Remove(VModel* p_model);
    void RestoreBackground();
    void DrawSolid();
    void DrawOverlay();

    VModel m_models[32];
};

extern VModelList g_models; // 0x10d1e78

// set while a model is drawn
extern unsigned char g_drawingModel;

#endif
