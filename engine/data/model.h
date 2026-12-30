#pragma once
// Models (.mod): parts with vertices, triangles, texture corners, key frames and mesh frames. Layout: ModelData,
// ModelPart, Mesh, Face, FaceTexture and PartTransform in src/sim/vmodel.h, use in src/sim/model.cpp. Every offset in
// the file counts from the start of the entry. Only reading, no drawing.
#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "data/blob.h"

namespace funk {

struct Vec3 {
    float x = 0;
    float y = 0;
    float z = 0;
};

// A triangle: corner indices into the vertices of its mesh.
struct ModelFace {
    std::uint16_t unknown = 0;  // +0x00, not used by the drawing code
    std::array<std::uint16_t, 3> vertex{};
    Vec3 normal;
    std::int32_t unknown2 = 0;  // +0x14
};

// Texture corners of a face in 1/256 of the texture (FaceTexture, bytes +2 to +7 of the 8-byte entry).
struct ModelTexture {
    std::array<std::array<std::uint8_t, 2>, 3> uv{};  // per corner u, v
};

// The geometry of a part or of one animation frame of it.
struct ModelMesh {
    std::vector<ModelFace> faces;
    std::vector<ModelTexture> textures;  // one per face, empty if the mesh has no texture
    std::int32_t unknown = 0;            // +0x0c
    std::vector<Vec3> vertices;
};

// How a part is turned and moved in one key frame (PartTransform, 0x3c bytes of which the last 12 are unused).
struct ModelKey {
    Vec3 offset;
    std::array<float, 9> rotation{};  // 3 x 3, row by row
};

struct ModelPart {
    std::string name;
    ModelMesh mesh;  // the part itself, drawn when there is no frame mesh
    Vec3 min;
    Vec3 max;
    Vec3 pivot;
    std::vector<ModelKey> keys;
    std::vector<ModelMesh> frames;  // one mesh per animation frame, may be empty
};

struct Model {
    std::uint32_t magic = 0;    // 0xbaaabaaa in all files
    std::uint32_t version = 0;  // +0x04, 0x70 in all files
    // +0x08 to +0x23, a CameraSetup (src/sim/camera.cpp): only the track model has it, all zero elsewhere
    Vec3 camera_position;
    Vec3 camera_target;
    float camera_fov = 0;
    std::vector<ModelPart> parts;  // part 0 spans the whole model, the drawn parts are 1 to size() - 1
};

bool read_model(Blob mod, Model& out, std::string& error);

// ModelData::GetKey (0x004155c0): key frame `frame` of a part (from 1, clamped to the last), none for frame 0.
const ModelKey* key_of(const ModelPart& part, int frame);

}  // namespace funk
