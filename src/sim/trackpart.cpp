// a part of the track model that the scripts control
#include "sim/selection.h"
#include "sim/track.h"
#include "sim/trackpart.h"
#include "sim/vmodel.h"

#include <math.h>
#include <string.h>

// GLOBAL: RCRACERS 0x010d29f8
TrackPartList g_trackParts;

// the number of the controlled part for every part of the track model, 0 = none
// GLOBAL: RCRACERS 0x010d2a00
unsigned char g_partIndex[0x100];

inline float Distance(const Vector3& p_from, const Vector3& p_to)
{
    float z = p_to.z - p_from.z;
    float y = p_to.y - p_from.y;
    float x = p_to.x - p_from.x;

    return (float) sqrt(x * x + y * y + z * z);
}

// FUNCTION: RCRACERS 0x00415d10
int TrackPart::GetValue(int p_id)
{
    int result = 0;

    switch (p_id) {
    case 200:
        return (m_flags & 1) == 1;
    case 201:
        return m_unk0x14;
    case 202:
        return (int) (m_position.x * 1000.0f);
    case 203:
        return (int) (m_position.y * 1000.0f);
    case 204:
        return (int) (m_position.z * 1000.0f);
    case 205:
        return (int) Distance(m_position, g_unk0x010d4888.Unk0x0041b490()->m_position);
    case 206:
        return m_unk0x08;
    case 207:
        return m_unk0x0c;
    case 208:
        return m_unk0x10;
    case 209:
        return m_frame;
    case 210:
        result = m_frameCount;
        break;
    }

    return result;
}

// 0 to p_max
inline int Clamp(int p_value, int p_max)
{
    return p_value < p_max ? (p_value > 0 ? p_value : 0) : p_max;
}

// FUNCTION: RCRACERS 0x00415e10
void TrackPart::SetValue(int p_id, int p_value)
{
    switch (p_id) {
    case 200:
        if (p_value) {
            m_flags |= 1;
        } else {
            m_flags &= ~1;
        }
        break;
    case 201:
        m_unk0x14 = Clamp(p_value, g_unk0x010d4888.m_count);
        break;
    case 206:
        m_unk0x08 = p_value;
        break;
    case 207:
        m_unk0x0c = p_value;
        break;
    case 208:
        m_unk0x10 = p_value;
        break;
    case 209:
        SetFrame(p_value);
        break;
    }
}

inline void Add(Vector3& p_result, const Vector3& p_vector)
{
    p_result.x += p_vector.x;
    p_result.y += p_vector.y;
    p_result.z += p_vector.z;
}

// FUNCTION: RCRACERS 0x00415eb0
void TrackPart::SetFrame(int p_frame)
{
    m_frame = Clamp(p_frame, m_frameCount);
    const Vector3* center = g_track.m_model->GetCenter(m_part);
    Vector3& position = m_position;
    position.x = center->x;
    position.y = center->y;
    position.z = center->z;

    PartTransform* key = g_track.m_model->GetKey(m_part, m_frame);

    if (key) {
        Add(m_position, key->m_offset);
    }
}

// FUNCTION: RCRACERS 0x00415f20
void TrackPart::NextFrame()
{
    if (++m_frame > (unsigned int) m_frameCount) {
        m_frame = 1;
    }

    SetFrame(m_frame);
}

// FUNCTION: RCRACERS 0x00415f40
TrackPart* TrackPartList::Get(int p_part)
{
    if (g_partIndex[p_part]) {
        return m_parts + g_partIndex[p_part];
    }

    return 0;
}

// FUNCTION: RCRACERS 0x00415f70
int TrackPartList::FindAt(const Vector3& p_position)
{
    TrackPart* part = m_parts + 1;

    for (int i = 1; i <= m_count; i++, part++) {
        if (part->m_unk0x14 && g_track.m_model->GetFrameCount(part->m_part) > 0 &&
            (unsigned char) g_track.m_model->IsInside(part->m_part, part->m_frame, p_position)) {
            return part->m_part;
        }
    }

    return 0;
}

// FUNCTION: RCRACERS 0x00415fe0
void TrackPartList::MapParts()
{
    memset(g_partIndex, 0, sizeof(g_partIndex));

    TrackPart* part = m_parts + 1;

    for (int i = 1; i <= m_count; i++, part++) {
        g_partIndex[part->m_part] = i;
    }
}
