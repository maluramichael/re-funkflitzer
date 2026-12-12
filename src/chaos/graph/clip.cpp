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

// cut the line down to the clip rectangle, the ends may be moved; false if nothing is left
// FUNCTION: RCRACERS 0x00452b50
bool Surface::ClipLine(Point* p_from, Point* p_to)
{
    if ((p_from->x > m_clip.right && p_to->x > m_clip.right) || (p_from->x < m_clip.x && p_to->x < m_clip.x)) {
        return 0;
    }

    if ((p_from->y > m_clip.bottom && p_to->y > m_clip.bottom) || (p_from->y < m_clip.y && p_to->y < m_clip.y)) {
        return 0;
    }

    if (p_from->x > p_to->x) {
        Point* swap = p_from;
        p_from = p_to;
        p_to = swap;
    }

    if (p_from->x < m_clip.x) {
        float t = (float) (m_clip.x - p_from->x) / (p_to->x - p_from->x);
        p_from->x = m_clip.x;
        p_from->y += (int) ((p_to->y - p_from->y) * t);
    }

    if (p_to->x > m_clip.right) {
        float t = (float) (m_clip.right - p_from->x) / (p_to->x - p_from->x);
        p_to->x = m_clip.right;
        p_to->y = p_from->y + (int) ((p_to->y - p_from->y) * t);
    }

    if ((p_from->y > m_clip.bottom && p_to->y > m_clip.bottom) || (p_from->y < m_clip.y && p_to->y < m_clip.y)) {
        return 0;
    }

    if (p_from->y > p_to->y) {
        Point* swap = p_from;
        p_from = p_to;
        p_to = swap;
    }

    if (p_from->y < m_clip.y) {
        float t = (float) (m_clip.y - p_from->y) / (p_to->y - p_from->y);
        p_from->y = m_clip.y;
        p_from->x += (int) ((p_to->x - p_from->x) * t);
    }

    if (p_to->y > m_clip.bottom) {
        float t = (float) (m_clip.bottom - p_from->y) / (p_to->y - p_from->y);
        p_to->y = m_clip.bottom;
        p_to->x = p_from->x + (int) ((p_to->x - p_from->x) * t);
    }

    return 1;
}

// FUNCTION: RCRACERS 0x00452cf0
bool Surface::ClipLine(LinePoint* p_from, LinePoint* p_to)
{
    if ((p_from->x > m_clip.right && p_to->x > m_clip.right) || (p_from->x < m_clip.x && p_to->x < m_clip.x)) {
        return 0;
    }

    if ((p_from->y > m_clip.bottom && p_to->y > m_clip.bottom) || (p_from->y < m_clip.y && p_to->y < m_clip.y)) {
        return 0;
    }

    if (p_from->x > p_to->x) {
        LinePoint* swap = p_from;
        p_from = p_to;
        p_to = swap;
    }

    if (p_from->x < m_clip.x) {
        float t = (float) (m_clip.x - p_from->x) / (p_to->x - p_from->x);
        p_from->x = m_clip.x;
        p_from->y += (int) ((p_to->y - p_from->y) * t);
        p_from->z += (int) ((p_to->z - p_from->z) * t);
    }

    if (p_to->x > m_clip.right) {
        float t = (float) (m_clip.right - p_from->x) / (p_to->x - p_from->x);
        p_to->x = m_clip.right;
        p_to->y = p_from->y + (int) ((p_to->y - p_from->y) * t);
        p_to->z = p_from->z + (int) ((p_to->z - p_from->z) * t);
    }

    if ((p_from->y > m_clip.bottom && p_to->y > m_clip.bottom) || (p_from->y < m_clip.y && p_to->y < m_clip.y)) {
        return 0;
    }

    if (p_from->y > p_to->y) {
        LinePoint* swap = p_from;
        p_from = p_to;
        p_to = swap;
    }

    if (p_from->y < m_clip.y) {
        float t = (float) (m_clip.y - p_from->y) / (p_to->y - p_from->y);
        p_from->y = m_clip.y;
        p_from->x += (int) ((p_to->x - p_from->x) * t);
        p_from->z += (int) ((p_to->z - p_from->z) * t);
    }

    if (p_to->y > m_clip.bottom) {
        float t = (float) (m_clip.bottom - p_from->y) / (p_to->y - p_from->y);
        p_to->y = m_clip.bottom;
        p_to->x = p_from->x + (int) ((p_to->x - p_from->x) * t);
        p_to->z = p_from->z + (int) ((p_to->z - p_from->z) * t);
    }

    return 1;
}
