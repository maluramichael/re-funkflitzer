// the animated models the scripts place in the world
#include "chaos/graph/bitmap.h"
#include "chaos/graph/surface.h"
#include "chaos/io/resource.h"
#include "math/rotation.h"
#include "sim/bounds.h"
#include "sim/props.h"
#include "sim/scriptmath.h"
#include "sim/selection.h"
#include "sim/track.h"
#include "sim/trackpart.h"
#include "sim/vmodel.h"

#define PI 3.14159265358979323846

// GLOBAL: RCRACERS 0x010d2e30
int g_shownPropCount;

// GLOBAL: RCRACERS 0x010d2e38
PropList g_props;

// GLOBAL: RCRACERS 0x010d2e40
Prop* g_shownProps[10];

// the renderer counts the axes in another order
inline void SwapAxes(Matrix3& p_matrix)
{
    float v;
    v = p_matrix.m[1];
    p_matrix.m[1] = p_matrix.m[2];
    p_matrix.m[2] = v;
    v = p_matrix.m[4];
    p_matrix.m[4] = p_matrix.m[6];
    p_matrix.m[6] = v;
    v = p_matrix.m[5];
    p_matrix.m[5] = p_matrix.m[7];
    p_matrix.m[7] = v;
}

// FUNCTION: RCRACERS 0x00417f30
void Prop::Load()
{
    if (!m_model) {
        m_model = (ModelData*) g_track.LoadFile(m_number, "mod", 1);
        DoNothing(m_model);
        m_bitmaps = (BitmapSet*) g_track.LoadFile(m_number + 1, "bmx", 1);
    }
}

// FUNCTION: RCRACERS 0x00417f80
void Prop::Release()
{
    g_resources.Release(m_model);
    g_resources.Release(m_bitmaps);
    m_model = 0;
    m_bitmaps = 0;
}

// FUNCTION: RCRACERS 0x00417fb0
void Prop::MarkDirty()
{
    Load();

    const ModelPart* part = m_model->GetPart(0);
    Extents size;
    size.x = Extent(part->m_min.x, part->m_max.x);
    size.y = Extent(part->m_min.y, part->m_max.y);
    size.z = Extent(part->m_min.z, part->m_max.z);

    Bounds rect;
    Projection projection;
    if (g_track.m_camera.Project(m_position, &projection, size.Length() + 0.1f)) {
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

// FUNCTION: RCRACERS 0x00418120
void Prop::Draw()
{
    if (m_frame > 0) {
        if (m_part) {
            TrackPart& part = g_trackParts.m_parts[m_part];
            const Vector3* center = g_track.m_model->GetCenter(part.m_part);
            m_position.x = center->x;
            m_position.y = center->y;
            m_position.z = center->z;
            PartTransform* key = g_track.m_model->GetKey(part.m_part, part.m_frame);

            if (key) {
                m_position.x += key->m_offset.x;
                m_position.y += key->m_offset.y;
                m_position.z += key->m_offset.z;
                m_matrix = key->m_rotation;
                SwapAxes(m_matrix);
            } else {
                m_matrix.SetIdentity();
            }
        }

        ModelTransform transform;
        transform.m_frame = m_frame;
        transform.m_position.x = m_position.x;
        transform.m_position.y = m_position.y;
        transform.m_position.z = m_position.z;
        transform.m_rotation = m_matrix;
        SwapAxes(transform.m_rotation);
        transform.m_shadow = 0;

        Load();

        g_screen.m_transparent = 1;
        g_screen.SetTexture(m_bitmaps->GetFrame(m_frame - 1 % *(unsigned int*) m_bitmaps));

        int count = m_model->m_partCount;

        for (int i = 1; i <= count; i++) {
            m_model->DrawPart(i, &transform, 0);
        }

        g_screen.SetTexture(0);
        g_screen.m_transparent = 0;
    }
}

// FUNCTION: RCRACERS 0x004182c0
int Prop::GetValue(int p_id)
{
    int result = 0;

    switch (p_id) {
    case 900:
        return (m_flags & 1) == 1;
    case 901:
        return (int) Distance(m_position, g_tasks.GetTarget()->m_position);
    case 902:
        return m_frame;
    case 913:
        return m_frameCount;
    case 903:
        return (int) (m_position.x * 1000.0f);
    case 904:
        return (int) (m_position.y * 1000.0f);
    case 905:
        return (int) (m_position.z * 1000.0f);
    case 906:
        return (int) (m_rotation.x * 180.0f / PI);
    case 907:
        return (int) (m_rotation.y * 180.0f / PI);
    case 908:
        result = (int) (m_rotation.z * 180.0f / PI);
        break;
    }

    return result;
}

// FUNCTION: RCRACERS 0x004183d0
void Prop::SetValue(int p_id, int p_value)
{
    switch (p_id) {
    case 900:
        if (p_value) {
            m_flags |= 1;
        } else {
            m_flags &= ~1;
        }
        CollectShownProps();
        break;
    case 902:
        SetFrame(p_value);
        break;
    case 903:
        m_position.x = p_value * 0.001f;
        break;
    case 904:
        m_position.y = p_value * 0.001f;
        break;
    case 905:
        m_position.z = p_value * 0.001f;
        break;
    case 906:
        m_rotation.x = (float) (p_value * (PI / 180.0));
        m_matrix.SetRotation(m_rotation);
        break;
    case 907:
        m_rotation.y = (float) (p_value * (PI / 180.0));
        m_matrix.SetRotation(m_rotation);
        break;
    case 908:
        m_rotation.z = (float) (p_value * (PI / 180.0));
        m_matrix.SetRotation(m_rotation);
        break;
    case 912:
        m_part = Clamp(p_value, g_trackParts.m_count);
        break;
    }
}

// FUNCTION: RCRACERS 0x004187d0
void CollectShownProps()
{
    g_shownPropCount = 0;

    if (g_props.m_entries) {
        Prop* prop = g_props.m_entries + 1;

        for (int i = 1; g_shownPropCount < 10; i++, prop++) {
            if (i > g_props.m_count) {
                break;
            }

            if (prop->m_flags & 1) {
                g_shownProps[g_shownPropCount++] = prop;
            }
        }
    }
}

// FUNCTION: RCRACERS 0x00418820
void Prop::SetPosition(const Vector3* p_position)
{
    m_position.x = p_position->x;
    m_position.y = p_position->y;
    m_position.z = p_position->z;
}

// FUNCTION: RCRACERS 0x00418840
void Prop::SetRotation(const Vector3* p_rotation)
{
    m_rotation.x = p_rotation->x;
    m_rotation.y = p_rotation->y;
    m_rotation.z = p_rotation->z;
    m_matrix.SetRotation(m_rotation);
}

// FUNCTION: RCRACERS 0x004189d0
void Prop::SetFrame(int p_frame)
{
    m_frame = p_frame >= m_frameCount ? m_frameCount : (p_frame > 0 ? p_frame : 0);
}

// FUNCTION: RCRACERS 0x00418a00
void Prop::NextFrame()
{
    if (++m_frame > (unsigned int) m_frameCount) {
        m_frame = 1;
    }
}

// FUNCTION: RCRACERS 0x00418a20
void Prop::Init()
{
    m_position.z = m_position.y = m_position.x = 0.0f;
    m_rotation.z = m_rotation.y = m_rotation.x = 0.0f;
    m_matrix.SetRotation(m_rotation);
    m_part = 0;
    Load();
    m_frameCount = *(int*) m_bitmaps;
}

// FUNCTION: RCRACERS 0x00418bc0
Prop* PropList::Get(int p_number)
{
    return &m_entries[p_number];
}

// FUNCTION: RCRACERS 0x00418be0
void PropList::Init()
{
    g_shownPropCount = 0;
    Prop* prop = m_entries + 1;

    for (int i = 1; i <= m_count; i++, prop++) {
        prop->Init();
    }
}

// FUNCTION: RCRACERS 0x00418c20
void PropList::Release()
{
    if (m_entries) {
        Prop* prop = m_entries + 1;

        for (int i = 1; i <= m_count; i++, prop++) {
            prop->Release();
        }
    }
}

// FUNCTION: RCRACERS 0x00418c50
void PropList::MarkDirty()
{
    for (int i = 0; i < g_shownPropCount; i++) {
        g_shownProps[i]->MarkDirty();
    }
}

// FUNCTION: RCRACERS 0x00418c80
void PropList::Draw()
{
    for (int i = 0; i < g_shownPropCount; i++) {
        g_shownProps[i]->Draw();
    }
}

// SYNTHETIC: RCRACERS 0x00418cb0
// Matrix3::SetRotation

// SYNTHETIC: RCRACERS 0x00418e30
// Matrix3::SetIdentity
