#include "chaos/graph/surface.h"

inline long Max(long p_a, long p_b)
{
    return p_a > p_b ? p_a : p_b;
}

inline long Min(long p_a, long p_b)
{
    return p_a < p_b ? p_a : p_b;
}

// Cut p_rect down to the clip rectangle, nonzero if something is left.
// FUNCTION: RCRACERS 0x00452ae0
bool Surface::ClipRect(Rect* p_rect)
{
    p_rect->x = Max(p_rect->x, m_clip.x);
    p_rect->y = Max(p_rect->y, m_clip.y);
    p_rect->right = Min(p_rect->right, m_clip.right);
    p_rect->bottom = Min(p_rect->bottom, m_clip.bottom);
    return p_rect->right - p_rect->x > 0 && p_rect->bottom - p_rect->y > 0;
}
