// a part of the track model that the scripts control
#include "sim/selection.h"
#include "sim/trackpart.h"

#include <math.h>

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
