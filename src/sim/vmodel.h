#ifndef VMODEL_H
#define VMODEL_H

#include "math/vector3.h"

struct BitmapSet;

// a face of a mesh, three corners
struct Face {
    unsigned short m_unk0x00;
    unsigned short m_vertex[3]; // 0x02
    Vector3 m_normal;           // 0x08
    int m_unk0x14;              // 0x14
};

// the texture corners of a face, in 1/256 of the texture; DrawPart reads them from +2 on
struct FaceTexture {
    unsigned char m_unk0x00[2];
    unsigned char m_uv[3][2]; // 0x02
};

// the geometry of a part, or of one frame of it; the offsets count from the start of the file
struct Mesh {
    int m_faces;                // 0x00
    unsigned int m_faceCount;   // 0x04
    int m_textures;             // 0x08, one FaceTexture per face, 0 = none
    int m_unk0x0c;              // 0x0c
    int m_vertices;             // 0x10
    unsigned int m_vertexCount; // 0x14
};

struct ModelPart : public Mesh {
    int m_keys;               // 0x18, offset of one PartTransform per frame
    unsigned int m_keyCount;  // 0x1c
    int m_meshes;             // 0x20, offset of one Mesh per frame
    unsigned int m_meshCount; // 0x24
    Vector3 m_min;            // 0x28
    Vector3 m_max;            // 0x34
    Vector3 m_pivot;          // 0x40
    int m_unk0x4c;
    char m_name[1];           // 0x50
};

// where a model is drawn
struct ModelTransform {
    int m_frame;        // 0x00, of the key frames and meshes, 0 = the part itself
    Vector3 m_position; // 0x04
    Matrix3 m_rotation; // 0x10
    int m_shadow;       // 0x34
    int m_color;        // 0x38, of models without faces
};

// the same for one part that turns on its own, also the key frames of a part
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
    // the part whose name is p_name, 0 if there is none
    int FindPart(const char* p_name);
    // middle of the bounding box, overwritten by the next call
    Vector3* GetCenter(int p_part);
    // p_position inside the box of the part, seen from above
    int IsInside(int p_part, unsigned int p_frame, const Vector3& p_position);
    void DrawPart(int p_part, const ModelTransform* p_transform, const PartTransform* p_partTransform); // 0x415070
    unsigned int GetFrameCount(int p_part);
    // 0 if the part has no key frames or p_frame is 0, frames are numbered from 1
    PartTransform* GetKey(int p_part, unsigned int p_frame);
    Mesh* GetMesh(int p_part, unsigned int p_frame);

    ModelPart* GetPart(int p_part) { return (ModelPart*) ((char*) this + m_partOffsets[p_part]); }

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
    int m_color;                     // 0x10
    Vector3 m_position;              // 0x14
    Vector3 m_rotation;              // 0x20
    int m_ownPart;                   // 0x2c, part with its own rotation, 0 = none
    Vector3 m_partRotation;          // 0x30
    int m_poseFrame;         // 0x3c
    int m_partColor;         // 0x40
    ModelData* m_model;      // 0x44, "<name>.mod"
    ModelData* m_shadow;     // 0x48, "<name>_.mod"
    BitmapSet* m_texture;    // 0x4c, "<texture>.bmx"
    BitmapSet* m_shadowTexture; // 0x50
    float m_radius;          // 0x54
};

// all objects of a race, name invented
class VModelList {
public:
    VModelList() {} // the original builds the object with a constructor that does nothing
    void Clear();
    void Reset(); // only clears
    VModel* Add(const char* p_name);
    VModel* Add(const char* p_name, const Vector3* p_position); // 0x414760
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
