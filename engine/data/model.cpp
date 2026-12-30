#include "data/model.h"

#include <algorithm>
#include <cstring>

namespace funk {
namespace {

constexpr std::uint32_t kMagic = 0xbaaabaaa;
constexpr std::size_t kHeader = 0x28;      // up to the part count, then the part offsets
constexpr std::size_t kPartHeader = 0x50;  // Mesh (0x18), keys, meshes, box, pivot, 4 bytes, then the name
constexpr std::size_t kMeshHeader = 0x18;
constexpr std::size_t kFaceSize = 0x18;
constexpr std::size_t kTextureSize = 8;
constexpr std::size_t kVertexSize = 12;
constexpr std::size_t kKeySize = 0x3c;
// Parts and frames may share data. The models of the game use each byte less than 1.5 times on average; far more is a
// broken file whose tables all point at the same place, and would fill the memory.
constexpr std::size_t kMaxSharing = 16;

// Bounds-checked reader over the entry.
class Reader {
public:
    explicit Reader(Blob blob) : blob_(blob), left_(blob.size * kMaxSharing) {}

    bool has(std::size_t at, std::size_t count, std::size_t size) const {
        return at <= blob_.size && size != 0 && count <= (blob_.size - at) / size;
    }
    // Like has(), for data that is copied out: also false when the file gives far more than it holds.
    bool take(std::size_t at, std::size_t count, std::size_t size) {
        if (!has(at, count, size) || count * size > left_) return false;
        left_ -= count * size;
        return true;
    }
    template <class T>
    T get(std::size_t at) const {
        T v{};
        std::memcpy(&v, blob_.data + at, sizeof(v));
        return v;
    }
    Vec3 vec(std::size_t at) const { return {get<float>(at), get<float>(at + 4), get<float>(at + 8)}; }
    const std::uint8_t* at(std::size_t offset) const { return blob_.data + offset; }
    std::size_t size() const { return blob_.size; }

private:
    Blob blob_;
    std::size_t left_;  // bytes that may still be taken
};

// A Mesh header at `at`: offsets of faces, textures and vertices, with their counts.
bool read_mesh(Reader& r, std::size_t at, ModelMesh& mesh, std::string& error) {
    if (!r.has(at, 1, kMeshHeader)) {
        error = "mesh header beyond the end";
        return false;
    }
    const std::size_t faces = r.get<std::uint32_t>(at);
    const std::size_t face_count = r.get<std::uint32_t>(at + 4);
    const std::size_t textures = r.get<std::uint32_t>(at + 8);
    mesh.unknown = r.get<std::int32_t>(at + 0x0c);
    const std::size_t vertices = r.get<std::uint32_t>(at + 0x10);
    const std::size_t vertex_count = r.get<std::uint32_t>(at + 0x14);
    if (!r.take(faces, face_count, kFaceSize) || !r.take(vertices, vertex_count, kVertexSize) ||
        (textures != 0 && !r.take(textures, face_count, kTextureSize))) {
        error = "faces, textures or vertices beyond the end";
        return false;
    }
    mesh.vertices.resize(vertex_count);
    for (std::size_t i = 0; i < vertex_count; ++i) mesh.vertices[i] = r.vec(vertices + i * kVertexSize);
    mesh.faces.resize(face_count);
    for (std::size_t i = 0; i < face_count; ++i) {
        const std::size_t f = faces + i * kFaceSize;
        ModelFace& face = mesh.faces[i];
        face.unknown = r.get<std::uint16_t>(f);
        for (std::size_t c = 0; c < 3; ++c) {
            face.vertex[c] = r.get<std::uint16_t>(f + 2 + c * 2);
            if (face.vertex[c] >= vertex_count) {
                error = "face corner outside the vertices";
                return false;
            }
        }
        face.normal = r.vec(f + 8);
        face.unknown2 = r.get<std::int32_t>(f + 0x14);
    }
    mesh.textures.clear();
    if (textures != 0) {
        mesh.textures.resize(face_count);
        for (std::size_t i = 0; i < face_count; ++i) {
            const std::uint8_t* t = r.at(textures + i * kTextureSize) + 2;  // bytes 0 and 1 are not used
            for (std::size_t c = 0; c < 3; ++c) mesh.textures[i].uv[c] = {t[c * 2], t[c * 2 + 1]};
        }
    }
    return true;
}

bool read_part(Reader& r, std::size_t at, ModelPart& part, std::string& error) {
    if (!r.has(at, 1, kPartHeader)) {
        error = "part header beyond the end";
        return false;
    }
    if (!read_mesh(r, at, part.mesh, error)) return false;
    const std::size_t keys = r.get<std::uint32_t>(at + 0x18);
    const std::size_t key_count = r.get<std::uint32_t>(at + 0x1c);
    const std::size_t meshes = r.get<std::uint32_t>(at + 0x20);
    const std::size_t mesh_count = r.get<std::uint32_t>(at + 0x24);
    part.min = r.vec(at + 0x28);
    part.max = r.vec(at + 0x34);
    part.pivot = r.vec(at + 0x40);
    if (!r.take(keys, key_count, kKeySize) || !r.take(meshes, mesh_count, kMeshHeader)) {
        error = "key frames or meshes beyond the end";
        return false;
    }
    part.keys.resize(key_count);
    for (std::size_t i = 0; i < key_count; ++i) {
        const std::size_t k = keys + i * kKeySize;
        part.keys[i].offset = r.vec(k);
        for (std::size_t j = 0; j < 9; ++j) part.keys[i].rotation[j] = r.get<float>(k + 0x0c + j * 4);
    }
    part.frames.resize(mesh_count);
    for (std::size_t i = 0; i < mesh_count; ++i) {
        if (!read_mesh(r, meshes + i * kMeshHeader, part.frames[i], error)) return false;
    }
    const char* name = reinterpret_cast<const char*>(r.at(at + kPartHeader));
    const std::size_t room = r.size() - (at + kPartHeader);
    const std::size_t length = strnlen(name, room);
    if (length == room) {
        error = "part name without end";
        return false;
    }
    part.name.assign(name, length);
    return true;
}

}  // namespace

bool read_model(Blob mod, Model& out, std::string& error) {
    Reader r(mod);
    if (!r.has(0, 1, kHeader + 4)) {
        error = "model too short";
        return false;
    }
    out = {};
    out.magic = r.get<std::uint32_t>(0);
    if (out.magic != kMagic) {
        error = "not a model";
        return false;
    }
    out.version = r.get<std::uint32_t>(4);
    out.camera_position = r.vec(8);
    out.camera_target = r.vec(0x14);
    out.camera_fov = r.get<float>(0x20);
    // The table holds count + 1 offsets: part 0 spans the whole model (VModel::Load reads its extents), the drawn
    // parts are 1 to count (ModelData::GetPart, VModel::Draw).
    const std::size_t count = static_cast<std::size_t>(r.get<std::uint32_t>(0x24)) + 1;
    if (!r.has(kHeader, count, 4)) {
        error = "part table beyond the end";
        return false;
    }
    out.parts.resize(count);
    for (std::size_t i = 0; i < count; ++i) {
        if (!read_part(r, r.get<std::uint32_t>(kHeader + i * 4), out.parts[i], error)) {
            error = "part " + std::to_string(i) + ": " + error;
            return false;
        }
    }
    return true;
}

const ModelKey* key_of(const ModelPart& part, int frame) {
    if (frame <= 0 || part.keys.empty()) return nullptr;
    return &part.keys[std::min(static_cast<std::size_t>(frame), part.keys.size()) - 1];
}

}  // namespace funk
