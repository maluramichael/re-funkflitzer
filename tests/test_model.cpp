// Models (.mod).
#include <algorithm>
#include <cstring>
#include <set>

#include "data/model.h"
#include "data/resblock.h"
#include "re/test.h"

using re::test::check;

namespace {

void put32(std::vector<std::uint8_t>& b, std::uint32_t v) {
    for (int i = 0; i < 4; ++i) b.push_back(static_cast<std::uint8_t>(v >> (8 * i)));
}

void putf(std::vector<std::uint8_t>& b, float v) {
    std::uint32_t u = 0;
    std::memcpy(&u, &v, 4);
    put32(b, u);
}

// One part "A" with a triangle, textured, no key frames and no frame meshes.
std::vector<std::uint8_t> triangle_model() {
    std::vector<std::uint8_t> b;
    put32(b, 0xbaaabaaa);
    put32(b, 0x70);
    for (int i = 0; i < 7; ++i) putf(b, static_cast<float>(i));  // camera
    put32(b, 1);                                                 // one drawn part
    put32(b, 0x30);                                              // part 0, the whole model, at 0x30
    put32(b, 0x30);                                              // part 1, the same bytes
    // part at 0x30: Mesh: faces 0x84, 1 face, textures 0x9c, unknown, vertices 0xa4, 3 vertices
    put32(b, 0x84);
    put32(b, 1);
    put32(b, 0x9c);
    put32(b, 7);
    put32(b, 0xa4);
    put32(b, 3);
    put32(b, 0);  // keys
    put32(b, 0);
    put32(b, 0);  // meshes
    put32(b, 0);
    for (float f : {-1.f, -2.f, -3.f, 1.f, 2.f, 3.f, 0.5f, 0.5f, 0.5f}) putf(b, f);  // min, max, pivot
    put32(b, 0);
    b.push_back('A');
    b.push_back(0);
    while (b.size() < 0x84) b.push_back(0);
    // face: flags, corners 0 2 1, normal (0, 0, 1), 0
    b.insert(b.end(), {9, 0, 0, 0, 2, 0, 1, 0});
    putf(b, 0);
    putf(b, 0);
    putf(b, 1);
    put32(b, 0);
    // texture: two unused bytes, then (u, v) per corner
    b.insert(b.end(), {0xee, 0xee, 1, 2, 3, 4, 5, 6});
    for (float f : {0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 1.f, 0.f}) putf(b, f);
    return b;
}

}  // namespace

RE_TEST(model_with_one_triangle) {
    const auto bytes = triangle_model();
    funk::Model model;
    std::string error;
    check(funk::read_model({bytes.data(), bytes.size()}, model, error), "read: " + error);
    check(model.parts.size() == 2 && model.parts[1].name == "A", "part 0 and part A");
    check(model.camera_position.z == 2 && model.camera_target.y == 4 && model.camera_fov == 6, "camera");
    const funk::ModelPart& part = model.parts[1];
    check(part.min.x == -1 && part.max.z == 3 && part.pivot.y == 0.5f, "box and pivot");
    check(part.mesh.vertices.size() == 3 && part.mesh.vertices[1].x == 1, "vertices");
    check(part.mesh.faces.size() == 1 && part.mesh.faces[0].vertex[1] == 2 && part.mesh.faces[0].normal.z == 1, "face");
    check(part.mesh.textures.size() == 1 && part.mesh.textures[0].uv[0][0] == 1 && part.mesh.textures[0].uv[2][1] == 6,
          "texture corners start at byte 2");
}

RE_TEST(model_rejects_bad_files) {
    auto bytes = triangle_model();
    funk::Model model;
    std::string error;
    check(!funk::read_model({bytes.data(), 20}, model, error), "too short");
    check(!funk::read_model({bytes.data(), bytes.size() - 1}, model, error), "last vertex cut off");
    auto bad_corner = bytes;
    bad_corner[0x84 + 4] = 3;  // corner 3 of 3 vertices
    check(!funk::read_model({bad_corner.data(), bad_corner.size()}, model, error), "corner outside the vertices");
    auto wrong_magic = bytes;
    wrong_magic[0] = 0;
    check(!funk::read_model({wrong_magic.data(), wrong_magic.size()}, model, error), "wrong magic");
    auto many_parts = bytes;
    many_parts[0x24] = 0xff;
    many_parts[0x25] = 0xff;
    check(!funk::read_model({many_parts.data(), many_parts.size()}, model, error), "part table beyond the end");
}

RE_TEST_DATA(frogpond_track_model) {
    funk::ResBlock block;
    check(block.load(game_dir + "/Data/frogpond.rbx"), "frogpond.rbx: " + block.error());
    funk::Model track;
    std::string error;
    check(funk::read_model(block.find("track.mod"), track, error), "track.mod: " + error);
    check(track.parts.size() == 135, "track.mod has part 0 and 134 parts, got " + std::to_string(track.parts.size()));
    check(track.camera_fov > 0 && track.camera_position.z != track.camera_target.z, "the track carries its camera");
    std::set<std::string> names;
    std::size_t faces = 0;
    for (const funk::ModelPart& part : track.parts) {
        names.insert(part.name);
        faces += part.mesh.faces.size();
    }
    check(faces > 1000, "the parts have faces, got " + std::to_string(faces));
    check(names.size() > 100, "parts are named, " + std::to_string(names.size()) + " different names");
}

// A vehicle: parts with textured faces and nine mesh frames (counted from the file; some parts have no faces).
RE_TEST_DATA(buggy_model) {
    funk::ResBlock block;
    check(block.load(game_dir + "/Data/main.rbx"), "main.rbx: " + block.error());
    funk::Model buggy;
    std::string error;
    check(funk::read_model(block.find("buggy.mod"), buggy, error), "buggy.mod: " + error);
    check(buggy.parts.size() == 9, "part 0 and 8 parts, got " + std::to_string(buggy.parts.size()));
    std::size_t textured = 0;
    std::size_t frames = 0;
    for (const funk::ModelPart& part : buggy.parts) {
        if (!part.mesh.textures.empty()) {
            ++textured;
            check(part.mesh.textures.size() == part.mesh.faces.size(), "one texture per face in " + part.name);
        }
        frames += part.frames.size();
        for (const funk::ModelMesh& frame : part.frames) {
            check(frame.textures.size() == frame.faces.size(), "frame meshes are textured too in " + part.name);
        }
    }
    check(textured == 7 && frames == 9, "7 parts with textured faces and 9 frame meshes, got " +
                                            std::to_string(textured) + " and " + std::to_string(frames));
    std::size_t most = 0;
    for (const funk::ModelPart& part : buggy.parts) most = std::max(most, part.mesh.faces.size());
    check(most > 20, "a part has faces, most " + std::to_string(most));
}
