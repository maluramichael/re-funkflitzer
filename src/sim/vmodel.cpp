// VMODEL.CPP: the models in the race view
#include "chaos/graph/bitmap.h"
#include "chaos/graph/surface.h"
#include "sim/dirty.h"
#include "sim/grid.h"
#include "sim/track.h"
#include "sim/vmodel.h"

#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

// GLOBAL: RCRACERS 0x010d29e5
unsigned char g_drawingModel;

// the larger distance from the origin along one axis
inline float Extent(float p_min, float p_max)
{
    float low = (float) fabs(p_min);
    float high = (float) fabs(p_max);

    return low > high ? low : high;
}

// half the size of a bounding box
struct Extents {
    float x;
    float y;
    float z;

    float Length() const { return (float) sqrt(y * y + z * z + x * x); }
};

// FUNCTION: RCRACERS 0x00413e20
void VModel::Load(const char* p_name, const char* p_textureName, const char* p_otherName)
{
    char file[260];

    Clear();

    if (p_name) {
        sprintf(file, "%s.mod", p_name);
        m_model = (ModelData*) g_track.LoadFile(-1, file, 0);

        if (m_model) {
            DoNothing(m_model);
            sprintf(file, "%s_.mod", p_name);
            m_shadow = (ModelData*) g_track.LoadFile(-1, file, 0);

            if (m_shadow) {
                DoNothing(m_shadow);
            }

            if (p_textureName) {
                p_name = p_textureName;
            }

            sprintf(file, "%s.bmx", p_name);
            m_texture = (BitmapSet*) g_track.LoadFile(-1, file, 0);

            if (p_otherName) {
                sprintf(file, "%s.bmx", p_otherName);
                m_shadowTexture = (BitmapSet*) g_track.LoadFile(-1, file, 0);
            }

            const ModelPart* part = m_model->GetPart(0);
            Extents size;
            size.x = Extent(part->m_min.x, part->m_max.x);
            size.y = Extent(part->m_min.y, part->m_max.y);
            size.z = Extent(part->m_min.z, part->m_max.z);

            m_radius = size.Length() + 0.1f;
        }

        m_poseFrame = 0;
    }
}

// FUNCTION: RCRACERS 0x00413fc0
void VModel::Clear()
{
    m_model = 0;
    m_shadow = 0;
    m_texture = 0;
    m_shadowTexture = 0;
    m_radius = 0.0f;
}

inline void Swap(float& p_a, float& p_b)
{
    float value = p_a;
    p_a = p_b;
    p_b = value;
}

__forceinline void SinCos(float p_angle, float& p_sin, float& p_cos)
{
    p_sin = (float) sin(p_angle);
    p_cos = (float) cos(p_angle);
}

__forceinline void RotationZ(Matrix3& p_matrix, float p_angle)
{
    p_matrix.m[4] = p_matrix.m[5] = p_matrix.m[6] = p_matrix.m[7] = 0.0f;
    p_matrix.m[8] = 1.0f;
    p_matrix.m[1] = (float) sin(p_angle);
    p_matrix.m[0] = (float) cos(p_angle);
    p_matrix.m[2] = -p_matrix.m[1];
    p_matrix.m[3] = p_matrix.m[0];
}

__forceinline void RotationXYZ(Matrix3& p_matrix, const Vector3& p_angles)
{
    float sx;
    float cx;
    float sy;
    float cy;
    float sz;
    float cz;

    SinCos(p_angles.x, sx, cx);
    p_matrix.m[5] = sx;
    SinCos(p_angles.y, sy, cy);
    SinCos(p_angles.z, sz, cz);

    float czcy = cz * cy;
    float szcy = sz * cy;
    float czsy = cz * sy;
    float szsy = sz * sy;

    p_matrix.m[0] = czcy - szsy * sx;
    p_matrix.m[1] = czsy * sx + szcy;
    p_matrix.m[4] = -(sy * cx);
    p_matrix.m[2] = -(sz * cx);
    p_matrix.m[3] = cz * cx;
    p_matrix.m[6] = szcy * sx + czsy;
    p_matrix.m[7] = szsy - czcy * sx;
    p_matrix.m[8] = cy * cx;
}

// rotation matrix of the three angles, the cheap cases first
__forceinline void SetRotation(Matrix3& p_matrix, const Vector3& p_angles)
{
    int axes = p_angles.x != 0.0f ? 3 : p_angles.y != 0.0f ? 2 : p_angles.z != 0.0f ? 1 : 0;

    switch (axes) {
    case 0:
        p_matrix.m[1] = p_matrix.m[4] = p_matrix.m[2] = p_matrix.m[6] = p_matrix.m[5] = p_matrix.m[7] = 0.0f;
        p_matrix.m[0] = p_matrix.m[3] = p_matrix.m[8] = 1.0f;
        break;
    case 1:
        RotationZ(p_matrix, p_angles.z);
        break;
    case 2:
    case 3:
        RotationXYZ(p_matrix, p_angles);
        break;
    }

    // the renderer counts the axes in another order
    Swap(p_matrix.m[1], p_matrix.m[2]);
    Swap(p_matrix.m[4], p_matrix.m[6]);
    Swap(p_matrix.m[5], p_matrix.m[7]);
}

// FUNCTION: RCRACERS 0x00413fe0
void VModel::Draw()
{
    if ((m_flags & 1) && m_model) {
        g_drawingModel = 1;

        ModelTransform transform;
        PartTransform part;
        transform.m_position.x = m_position.x;
        transform.m_position.y = m_position.y;
        transform.m_position.z = m_position.z;
        transform.m_frame = m_poseFrame;
        SetRotation(transform.m_rotation, m_rotation);
        transform.m_shadow = 0;
        transform.m_color = m_color;

        Point scroll;
        scroll.x = g_scrollX;
        scroll.y = g_scrollY;

        if ((m_flags & 4) == 4) {
            g_scrollX = (g_backdropPitch - g_screen.m_first.m_width) >> 1;
            g_scrollY = (g_backdropHeight - g_screen.m_first.m_height) >> 1;
        }

        if ((m_flags & 8) == 8) {
            g_screen.m_keepDepth = 1;
        }

        if (m_texture) {
            g_screen.SetTexture(m_texture->GetFrame(m_frame % *(unsigned int*) m_texture));
        }

        int count = m_model->m_partCount;

        for (int i = 1; i <= count; i++) {
            int bit = 1 << i;

            if (m_stippleParts & bit) {
                g_screen.m_stipple = 1;
            }

            if (m_transparentParts & bit) {
                g_screen.m_transparent = 1;
            }

            if (i == m_ownPart) {
                part.m_offset.x = 0.0f;
                part.m_offset.y = 0.0f;
                part.m_offset.z = 0.0f;
                SetRotation(part.m_rotation, m_partRotation);
                transform.m_color = m_partColor;
                m_model->DrawPart(i, &transform, &part);
                transform.m_color = m_color;
            } else {
                m_model->DrawPart(i, &transform, 0);
            }

            g_screen.m_stipple = 0;
            g_screen.m_transparent = 0;
        }

        g_screen.SetTexture(0);
        g_screen.m_keepDepth = 0;

        if (m_shadow) {
            transform.m_position.z = g_track.m_grid->GetHeight(m_position) + 0.1f;

            if (m_shadowTexture) {
                g_screen.SetTexture(m_shadowTexture->GetFrame(m_frame % *(unsigned int*) m_shadowTexture));
                g_screen.m_transparent = 1;
                transform.m_shadow = 0;
            } else {
                transform.m_shadow = 1;
            }

            g_screen.m_stipple = 1;
            int parts = m_shadow->m_partCount;

            for (int i = 1; i <= parts; i++) {
                m_shadow->DrawPart(i, &transform, 0);
            }
        } else if (m_shadowTexture) {
            g_screen.SetTexture(m_shadowTexture->GetFrame(m_frame % *(unsigned int*) m_shadowTexture));
            g_screen.m_transparent = 1;

            for (int i = 1; i <= count; i++) {
                m_model->DrawPart(i, &transform, 0);
            }
        }

        g_screen.m_stipple = 0;
        g_screen.m_transparent = 0;
        g_screen.m_keepDepth = 0;
        g_screen.SetTexture(0);

        if ((m_flags & 4) == 4) {
            g_scrollX = scroll.x;
            g_scrollY = scroll.y;
        }

        g_drawingModel = 0;
    }
}

// FUNCTION: RCRACERS 0x004146e0
void VModelList::Reset()
{
    Clear();
}

// FUNCTION: RCRACERS 0x004146f0
void VModelList::Clear()
{
    for (int i = 0; i < 32; i++) {
        Remove(&m_models[i]);
    }
}

// FUNCTION: RCRACERS 0x00414710
VModel* VModelList::Add(const char* p_name)
{
    VModel* model = m_models;

    for (int i = 0; i < 32; i++, model++) {
        if (!(model->m_flags & 1)) {
            memset(model, 0, sizeof(*model));
            model->m_flags |= 1;
            model->Load(p_name, 0, 0);
            return model;
        }
    }

    return 0;
}

// FUNCTION: RCRACERS 0x00414790
void VModelList::Remove(VModel* p_model)
{
    p_model->Clear();
    p_model->m_flags = 0;
}

// the screen area of a model
struct Bounds : public DirtyRect {
    void Add(int p_x, int p_y)
    {
        if (p_x < min.x) {
            min.x = p_x;
        }

        if (p_y < min.y) {
            min.y = p_y;
        }

        if (p_x > max.x) {
            max.x = p_x;
        }

        if (p_y > max.y) {
            max.y = p_y;
        }
    }
};

// FUNCTION: RCRACERS 0x004147b0
void VModelList::RestoreBackground()
{
    Projection projection;
    Bounds rect;

    for (VModel* model = m_models; model < m_models + 32; model++) {
        if ((model->m_flags & 1) && model->m_model && !(model->m_flags & 8)) {
            rect.min.x = rect.min.y = INT_MAX;
            rect.max.x = rect.max.y = -INT_MAX;

            if (g_track.m_camera.Project(model->m_position, &projection, model->m_radius)) {
                int left = (int) -projection.m_size;
                projection.m_x += left;
                projection.m_y += left;
                rect.Add(projection.m_x, projection.m_y);

                int width = (int) (projection.m_size * 2.0f);
                projection.m_x += width;
                projection.m_y += width;
                rect.Add(projection.m_x, projection.m_y);
            }

            UpdateDirtyRect(&rect);
        }
    }
}

// FUNCTION: RCRACERS 0x004148c0
void VModelList::DrawSolid()
{
    for (int i = 0; i < 32; i++) {
        if ((m_models[i].m_flags & 0xb) == 1) {
            m_models[i].Draw();
        }
    }
}

// FUNCTION: RCRACERS 0x004148f0
void VModelList::DrawOverlay()
{
    for (int i = 0; i < 32; i++) {
        if ((m_models[i].m_flags & 0xb) == 9) {
            m_models[i].Draw();
        }
    }
}
