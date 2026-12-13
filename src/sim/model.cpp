// the .mod files: parts, their frames and the drawing of one part
#include "chaos/graph/palette.h"
#include "chaos/graph/surface.h"
#include "chaos/graph/texture.h"
#include "chaos/io/resource.h"
#include "sim/track.h"
#include "sim/vmodel.h"

#include <string.h>

// GLOBAL: RCRACERS 0x010f0288
unsigned char g_vertexBuffer[0x4000];

// FUNCTION: RCRACERS 0x00414eb0
void ReleaseResource(void* p_data)
{
    g_resources.Release(p_data);
}

// FUNCTION: RCRACERS 0x00414ec0
int ModelData::FindPart(const char* p_name)
{
    int count = m_partCount;

    for (int i = 1; i <= count; i++) {
        if (!stricmp(GetPart(i)->m_name, p_name)) {
            return i;
        }
    }

    return 0;
}

// a vector with a destructor: the original registers one for the static variable below
struct Center : public Vector3 {
    ~Center() {}
};

// inline, so that the static variable has a public name
inline Center* CenterBuffer()
{
    static Center center;
    return &center;
}

// FUNCTION: RCRACERS 0x00414f10
Vector3* ModelData::GetCenter(int p_part)
{
    const ModelPart* part = GetPart(p_part);
    Center* center = CenterBuffer();

    center->x = (float) ((part->m_min.x + part->m_max.x) * 0.5);
    center->y = (float) ((part->m_min.y + part->m_max.y) * 0.5);
    center->z = (float) ((part->m_min.z + part->m_max.z) * 0.5);

    return center;
}

inline int IsInBox(const Vector3& p_min, const Vector3& p_max, const Vector3& p_position)
{
    return p_position.x >= p_min.x && p_position.x <= p_max.x && p_position.y >= p_min.y && p_position.y <= p_max.y;
}

inline void Add(Vector3& p_result, const Vector3& p_vector)
{
    p_result.x += p_vector.x;
    p_result.y += p_vector.y;
    p_result.z += p_vector.z;
}

// the same seen from above
inline void Move(Vector3& p_result, const Vector3& p_vector)
{
    p_result.x += p_vector.x;
    p_result.y += p_vector.y;
}

inline void Subtract(Vector3& p_result, const Vector3& p_vector)
{
    p_result.x -= p_vector.x;
    p_result.y -= p_vector.y;
    p_result.z -= p_vector.z;
}

// SYNTHETIC: RCRACERS 0x00414f80
// `CenterBuffer'::`2'::center

// FUNCTION: RCRACERS 0x00414f90
int ModelData::IsInside(int p_part, unsigned int p_frame, const Vector3& p_position)
{
    const ModelPart* part = GetPart(p_part);
    const PartTransform* key = GetKey(p_part, p_frame);

    if (key) {
        Vector3 min;
        Vector3 max;
        min.x = part->m_min.x;
        min.y = part->m_min.y;
        max.y = part->m_max.y;
        max.x = part->m_max.x;
        Move(min, key->m_offset);
        Move(max, key->m_offset);

        return IsInBox(min, max, p_position);
    } else {
        if (IsInBox(part->m_min, part->m_max, p_position)) {
            return 1;
        }
    }

    return 0;
}

// FUNCTION: RCRACERS 0x00415070
void ModelData::DrawPart(int p_part, const ModelTransform* p_transform, const PartTransform* p_partTransform)
{
    const ModelPart* part = GetPart(p_part);
    const Mesh* mesh = GetMesh(p_part, p_transform->m_frame);
    unsigned int vertexCount;
    const Vector3* vertices;
    const Face* faces;
    unsigned int faceCount;
    const FaceTexture* textures;

    if (mesh) {
        faces = (const Face*) ((const char*) this + mesh->m_faces);
        textures = (const FaceTexture*) ((const char*) this + mesh->m_textures);
        vertices = (const Vector3*) ((const char*) this + mesh->m_vertices);
        faceCount = mesh->m_faceCount;
        vertexCount = mesh->m_vertexCount;
    } else {
        faces = (const Face*) ((const char*) this + part->m_faces);
        textures = (const FaceTexture*) ((const char*) this + part->m_textures);
        vertices = (const Vector3*) ((const char*) this + part->m_vertices);
        faceCount = part->m_faceCount;
        vertexCount = part->m_vertexCount;
    }

    if (!p_partTransform) {
        p_partTransform = GetKey(p_part, p_transform->m_frame);
    }

    // the vertices in the world, behind them the same on screen
    unsigned char* buffer = g_vertexBuffer;

    if (vertexCount * (sizeof(Vector3) + sizeof(LinePoint)) > sizeof(g_vertexBuffer)) {
        buffer = new unsigned char[vertexCount * (sizeof(Vector3) + sizeof(LinePoint))];
    }

    LinePoint* screen = (LinePoint*) (buffer + vertexCount * sizeof(Vector3));
    Vector3* world = (Vector3*) buffer;
    unsigned int i;

    for (i = 0; i < vertexCount; i++) {
        Vector3 vertex;

        if (p_partTransform) {
            Vector3 local;
            local.x = vertices[i].x;
            local.y = vertices[i].y;
            local.z = vertices[i].z;
            Subtract(local, part->m_pivot);
            Transform(local, p_partTransform->m_rotation, vertex);
            Add(vertex, part->m_pivot);
            Add(vertex, p_partTransform->m_offset);
        } else {
            vertex.x = vertices[i].x;
            vertex.y = vertices[i].y;
            vertex.z = vertices[i].z;
        }

        Transform(vertex, p_transform->m_rotation, world[i]);
        Add(world[i], p_transform->m_position);

        if (!g_track.m_camera.ProjectPoint(world[i], &screen[i])) {
            screen[i].x = 0;
            screen[i].y = 0;
            screen[i].z = 0;
        }
    }

    switch (p_transform->m_shadow) {
    case 1: {
        g_screen.m_stipple = 1;
        int color = g_fixedColorIndex[0];

        for (i = 0; i < faceCount; i++) {
            LinePoint* points[3];

            for (unsigned int j = 0; j < 3; j++) {
                points[j] = &screen[faces[i].m_vertex[j]];
            }

            g_screen.FillTriangle(points, color);
        }

        g_screen.m_stipple = 0;
        break;
    }
    case 0:
        if (!faceCount) {
            // a model without faces is a line through its vertices
            if (g_drawingModel) {
                LinePoint* from = &screen[vertexCount - 1];
                LinePoint* to = screen;

                for (i = 0; i < vertexCount; i++) {
                    g_screen.DrawLine(*from, *to, p_transform->m_color);
                    from = to++;
                }
            } else {
                LinePoint* from = screen;
                LinePoint* to = screen + 1;

                for (i = 1; i < vertexCount; i++) {
                    g_screen.DrawLine(*from, *to, p_transform->m_color);
                    from = to++;
                }
            }
        } else if (g_screen.HasTexture() && part->m_textures) {
            const Face* face = faces;
            const FaceTexture* texture = textures;

            for (i = 0; i < faceCount; i++, face++, texture++) {
                Vector3 normal;

                if (p_partTransform) {
                    Vector3 turned;
                    Transform(face->m_normal, p_partTransform->m_rotation, turned);
                    Transform(turned, p_transform->m_rotation, normal);
                } else {
                    Transform(face->m_normal, p_transform->m_rotation, normal);
                }

                Vector3 view;
                const Vector3& first = world[face->m_vertex[0]];
                view.x = first.x;
                view.y = first.y;
                view.z = first.z;
                Subtract(view, g_track.m_camera.m_position);

                if (view.z * normal.z + view.y * normal.y + view.x * normal.x <= 0.0f) {
                    LinePoint* points[3];
                    TexPoint* corners[3];
                    TexPoint uv[3];

                    for (unsigned int j = 0; j < 3; j++) {
                        corners[j] = &uv[j];
                        points[j] = &screen[face->m_vertex[j]];
                        uv[j].u = texture->m_uv[j][0];
                        uv[j].v = texture->m_uv[j][1];
                    }

                    g_screen.DrawTexturedTriangle(points, corners);
                }
            }
        } else {
            const Face* face = faces;

            for (i = 0; i < faceCount; i++, face++) {
                LinePoint* from = &screen[face->m_vertex[2]];

                for (unsigned int j = 0; j < 3; j++) {
                    LinePoint* to = &screen[face->m_vertex[j]];
                    g_screen.DrawLine(*from, *to, p_transform->m_color);
                    from = to;
                }
            }
        }
        break;
    }

    if (buffer != g_vertexBuffer) {
        delete buffer;
    }
}

// FUNCTION: RCRACERS 0x00415590
unsigned int ModelData::GetFrameCount(int p_part)
{
    unsigned int count = 0;
    const ModelPart* part = GetPart(p_part);

    if (part->m_keyCount > count) {
        count = part->m_keyCount;
    }

    if (part->m_meshCount > count) {
        count = part->m_meshCount;
    }

    return count;
}

// 1 to p_max
inline int ClampFrame(int p_frame, int p_max)
{
    return p_frame < p_max ? (p_frame <= 1 ? 1 : p_frame) : p_max;
}

// FUNCTION: RCRACERS 0x004155c0
PartTransform* ModelData::GetKey(int p_part, unsigned int p_frame)
{
    const ModelPart* part = GetPart(p_part);

    if (p_frame > 0 && part->m_keyCount > 0) {
        return (PartTransform*) ((char*) this + part->m_keys) + ClampFrame(p_frame, part->m_keyCount) - 1;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x00415610
Mesh* ModelData::GetMesh(int p_part, unsigned int p_frame)
{
    const ModelPart* part = GetPart(p_part);

    if (p_frame > 0 && p_frame <= part->m_meshCount) {
        return (Mesh*) ((char*) this + part->m_meshes) + p_frame - 1;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x004156b0
void DoNothing(ModelData* p_model)
{
}
