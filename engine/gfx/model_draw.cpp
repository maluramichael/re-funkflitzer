#include "gfx/model_draw.h"

#include <vector>

namespace funk {

namespace {

Vec3 add(const Vec3& a, const Vec3& b) {
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}
Vec3 sub(const Vec3& a, const Vec3& b) {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}

// GetKey, 0x004155c0: key frame `frame` (from 1, clamped to the last), none for frame 0.
const ModelKey* key_of(const ModelPart& part, int frame) {
    if (frame <= 0 || part.keys.empty()) return nullptr;
    const int count = static_cast<int>(part.keys.size());
    const int clamped = frame < count ? (frame <= 1 ? 1 : frame) : count;
    return &part.keys[static_cast<std::size_t>(clamped) - 1];
}

// GetMesh, 0x00415610: the mesh of frame `frame` (from 1), none past the last or for frame 0.
const ModelMesh* mesh_of(const ModelPart& part, int frame) {
    if (frame > 0 && frame <= static_cast<int>(part.frames.size())) {
        return &part.frames[static_cast<std::size_t>(frame) - 1];
    }
    return nullptr;
}

}  // namespace

int find_color(const Palette& palette, int red, int green, int blue) {
    int best = 0x30000;
    int index = 0;
    for (int i = 10; i < 245; ++i) {
        const int r = red - static_cast<int>((palette[i] >> 16) & 0xff);
        const int g = green - static_cast<int>((palette[i] >> 8) & 0xff);
        const int b = blue - static_cast<int>(palette[i] & 0xff);
        const int distance = r * r + g * g + b * b;
        if (distance < best) {
            best = distance;
            index = i;
        }
    }
    return index;
}

// ModelData::DrawPart, 0x00415070
void draw_part(RaceTarget& target, const Model& model, int part_number, const ModelTransform& transform,
               const ModelKey* part_transform) {
    if (part_number < 0 || part_number >= static_cast<int>(model.parts.size())) return;
    const ModelPart& part = model.parts[static_cast<std::size_t>(part_number)];
    const ModelMesh* frame_mesh = mesh_of(part, transform.frame);
    const ModelMesh& mesh = frame_mesh ? *frame_mesh : part.mesh;
    if (!part_transform) part_transform = key_of(part, transform.frame);

    // the vertices in the world and on screen; a point behind the camera lands at (0, 0, 0) as in the original
    const std::size_t count = mesh.vertices.size();
    std::vector<Vec3> world(count);
    std::vector<LinePoint> screen(count);
    for (std::size_t i = 0; i < count; ++i) {
        Vec3 vertex = mesh.vertices[i];
        if (part_transform) {
            vertex = add(add(funk::transform(sub(vertex, part.pivot), part_transform->rotation), part.pivot),
                         part_transform->offset);
        }
        world[i] = add(funk::transform(vertex, transform.rotation), transform.position);
        if (!target.camera.project_point(world[i], target.scroll_x, target.scroll_y, screen[i])) {
            screen[i] = LinePoint{};
        }
    }

    Surface& surface = target.surface;
    if (transform.shadow == 1) {
        surface.stipple = true;
        for (const ModelFace& face : mesh.faces) {
            LinePoint* points[3] = {&screen[face.vertex[0]], &screen[face.vertex[1]], &screen[face.vertex[2]]};
            surface.fill_triangle(points, target.shadow_color);
        }
        surface.stipple = false;
        return;
    }
    if (transform.shadow != 0) return;

    if (mesh.faces.empty()) {
        // a model without faces is a line through its vertices: closed while a model is drawn, open otherwise
        if (count == 0) return;
        if (target.drawing_model) {
            for (std::size_t i = 0; i < count; ++i) {
                surface.draw_line(screen[i == 0 ? count - 1 : i - 1], screen[i], transform.color);
            }
        } else {
            for (std::size_t i = 1; i < count; ++i) surface.draw_line(screen[i - 1], screen[i], transform.color);
        }
    } else if (surface.has_texture() && !part.mesh.textures.empty() && !mesh.textures.empty()) {
        for (std::size_t i = 0; i < mesh.faces.size(); ++i) {
            const ModelFace& face = mesh.faces[i];
            const Vec3 normal = part_transform ? funk::transform(funk::transform(face.normal, part_transform->rotation),
                                                                 transform.rotation)
                                               : funk::transform(face.normal, transform.rotation);
            const Vec3 view = sub(world[face.vertex[0]], target.camera.position);
            // only faces that look at the camera
            if (view.z * normal.z + view.y * normal.y + view.x * normal.x <= 0.0f) {
                TexPoint uv[3];
                TexPoint* corners[3];
                LinePoint* points[3];
                for (int j = 0; j < 3; ++j) {
                    uv[j].u = mesh.textures[i].uv[static_cast<std::size_t>(j)][0];
                    uv[j].v = mesh.textures[i].uv[static_cast<std::size_t>(j)][1];
                    corners[j] = &uv[j];
                    points[j] = &screen[face.vertex[static_cast<std::size_t>(j)]];
                }
                surface.draw_textured_triangle(points, corners);
            }
        }
    } else {
        // wire frame
        for (const ModelFace& face : mesh.faces) {
            const LinePoint* from = &screen[face.vertex[2]];
            for (int j = 0; j < 3; ++j) {
                const LinePoint* to = &screen[face.vertex[static_cast<std::size_t>(j)]];
                surface.draw_line(*from, *to, transform.color);
                from = to;
            }
        }
    }
}

}  // namespace funk
