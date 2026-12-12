#include <windows.h>

inline long Max(long p_a, long p_b)
{
    return p_a > p_b ? p_a : p_b;
}

inline long Min(long p_a, long p_b)
{
    return p_a < p_b ? p_a : p_b;
}

class Surface {
public:
    int ClipRect(RECT* p_rect);

    char m_unk0x00[0x28];
    RECT m_clip; // 0x28
};

// Cut p_rect down to the clip rectangle, nonzero if something is left.
// FUNCTION: RCRACERS 0x00452ae0
int Surface::ClipRect(RECT* p_rect)
{
    p_rect->left = Max(p_rect->left, m_clip.left);
    p_rect->top = Max(p_rect->top, m_clip.top);
    p_rect->right = Min(p_rect->right, m_clip.right);
    p_rect->bottom = Min(p_rect->bottom, m_clip.bottom);
    return p_rect->right - p_rect->left > 0 && p_rect->bottom - p_rect->top > 0;
}
