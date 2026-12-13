// the sprites of a track
#include "chaos/graph/bitmap.h"
#include "chaos/graph/surface.h"
#include "chaos/io/resource.h"
#include "sim/dirty.h"
#include "sim/selection.h"
#include "sim/sprite.h"
#include "sim/track.h"
#include "sim/vmodel.h"

#include <math.h>

// scratch memory of the bitmaps, the sort uses it for its list
extern unsigned char g_unpackStorage[0x10000];

// GLOBAL: RCRACERS 0x010da948
int g_unk0x010da948;

// FUNCTION: RCRACERS 0x00415640
void Sprite::Load()
{
    if (!m_bitmaps && m_number) {
        m_bitmaps = (BitmapSet*) g_track.LoadFile(m_number, "bmx", 1);
        m_masks = (BitmapSet*) g_track.LoadFile(m_number + 1, "zbx", 0);
    }
}

// FUNCTION: RCRACERS 0x00415680
void Sprite::Release()
{
    g_resources.Release(m_bitmaps);
    g_resources.Release(m_masks);
    m_bitmaps = 0;
    m_masks = 0;
}

// a position that keeps p_length inside 0..p_limit
inline int Keep(int p_at, int p_length, int p_limit)
{
    if (p_at < 0) {
        return 0;
    }

    if (p_at + p_length > p_limit) {
        return p_limit - p_length;
    }

    return p_at;
}

// FUNCTION: RCRACERS 0x004156c0
void Sprite::Draw()
{
    if ((m_flags & 2) && m_frame > 0 && m_frame <= (unsigned int) m_frameCount) {
        if (!g_unk0x010da948 && (m_flags & 4) == 4) {
            Release();
        } else {
            Load();

            int frame;
            const Bitmap* bitmap = m_bitmaps->GetFrame(frame = m_frame - 1);

            LinePoint position;

            if (m_flags & 1) {
                Projection projection;
                Size size;
                int width = m_bitmaps->m_width;
                int height = m_bitmaps->m_height;

                position.x = bitmap->m_originX;
                position.y = bitmap->m_originY;
                position.x -= width >> 1;
                position.y -= height >> 1;

                if (!g_track.m_camera.Project(m_position, &projection, (float) m_size)) {
                    return;
                }

                if (projection.m_size != 0.0f) {
                    double scale = projection.m_size / (float) width;
                    size.width = (int) (bitmap->m_width * scale);
                    size.height = (int) (bitmap->m_height * scale);
                    int dx = (int) (position.x * scale);
                    int dy = (int) (position.y * scale);

                    position.y = projection.m_y + dy;
                    position.x = projection.m_x + dx;
                    position.z = projection.m_depth;

                    g_screen.m_stipple = (m_flags & 8) == 8;
                    bitmap->Draw((const Point&) position, &size);
                    g_screen.m_stipple = 0;
                } else {
                    Point corner;
                    corner.x = position.x + projection.m_x;
                    corner.y = position.y + projection.m_y;

                    size.width = bitmap->m_width;
                    size.height = bitmap->m_height;
                    corner.x = Keep(corner.x, size.width, g_screen.m_first.m_width);
                    corner.y = Keep(corner.y, size.height, g_screen.m_first.m_height);
                    bitmap->Draw(corner, 0);
                }
            } else {
                Point screen;
                screen.x = bitmap->m_originX - g_scrollX;
                screen.y = bitmap->m_originY - g_scrollY;

                if (m_masks) {
                    bitmap->DrawMasked(screen, m_masks->GetFrame(frame));
                } else {
                    bitmap->Draw(screen, 0);
                }
            }
        }
    }
}

// the way from p_from to p_to
inline float Distance(const Vector3& p_from, const Vector3& p_to)
{
    float z = p_to.z - p_from.z;
    float y = p_to.y - p_from.y;
    float x = p_to.x - p_from.x;

    return (float) sqrt(x * x + y * y + z * z);
}

// FUNCTION: RCRACERS 0x00415920
int Sprite::GetValue(int p_id)
{
    int result = 0;

    switch (p_id) {
    case 600:
        return m_frame;
    case 602:
        return m_frameCount;
    case 601:
        return m_size;
    case 604:
        return (int) (m_position.x * 1000.0f);
    case 605:
        return (int) (m_position.y * 1000.0f);
    case 606:
        return (int) (m_position.z * 1000.0f);
    case 607:
        return (m_flags & 8) == 8;
    case 603:
        if ((m_flags & 1) == 1) {
            return (int) Distance(m_position, g_unk0x010d4888.Unk0x0041b490()->m_position);
        }

        result = 1000;
        break;
    }

    return result;
}

// FUNCTION: RCRACERS 0x00415a10
void Sprite::SetValue(int p_id, int p_value)
{
    switch (p_id) {
    case 600:
        SetFrame(p_value);
        break;
    case 601:
        m_size = p_value;
        break;
    case 604:
        m_position.x = p_value * 0.001f;
        m_flags |= 1;
        break;
    case 605:
        m_position.y = p_value * 0.001f;
        m_flags |= 1;
        break;
    case 606:
        m_position.z = p_value * 0.001f;
        m_flags |= 1;
        break;
    case 607:
        if (p_value) {
            m_flags |= 8;
        } else {
            m_flags &= ~8;
        }
        break;
    }
}

// FUNCTION: RCRACERS 0x00415ac0
void Sprite::SetPosition(const Vector3* p_position)
{
    if (p_position) {
        m_position.x = p_position->x;
        m_position.y = p_position->y;
        m_position.z = p_position->z;
        m_flags |= 1;
    } else {
        m_flags &= ~1;
    }
}

// 0 to p_max
inline int Clamp(int p_value, int p_max)
{
    return p_value < p_max ? (p_value > 0 ? p_value : 0) : p_max;
}

// FUNCTION: RCRACERS 0x00415af0
void Sprite::SetFrame(int p_frame)
{
    m_frame = Clamp(p_frame, m_frameCount);

    if (m_frame >= 1) {
        m_flags |= 2;
    } else {
        m_flags &= ~2;
    }
}

// FUNCTION: RCRACERS 0x00415b20
void Sprite::NextFrame()
{
    if (++m_frame > (unsigned int) m_frameCount) {
        m_frame = 1;
    }

    SetFrame(m_frame);
}

typedef int (*CompareSprites)(const Sprite* p_a, const Sprite* p_b);

inline void Swap(Sprite*& p_a, Sprite*& p_b)
{
    Sprite* sprite = p_a;
    p_a = p_b;
    p_b = sprite;
}

// comb sort, gaps of 9 and 10 become 11
// FUNCTION: RCRACERS 0x00415b40
void CombSort(Sprite** p_sprites, int p_count, CompareSprites p_compare)
{
    int gap = p_count;
    int swaps;

    do {
        gap = gap * 197 >> 8;

        if (gap) {
            if (gap > 8 && gap <= 10) {
                gap = 11;
            }
        } else {
            gap = 1;
        }

        swaps = 0;

        for (int i = 0; i < p_count - gap; i++) {
            if (p_compare(p_sprites[i], p_sprites[i + gap]) > 0) {
                Swap(p_sprites[i], p_sprites[i + gap]);
                swaps++;
            }
        }
    } while (swaps || gap > 1);
}

int CompareLayers(const Sprite* p_a, const Sprite* p_b);

// FUNCTION: RCRACERS 0x00415bd0
void SpriteList::Sort()
{
    Sprite** sorted = (Sprite**) g_unpackStorage;
    Sprite* sprite = m_sprites + 1;
    int i;

    for (i = 1; i <= m_count; i++, sprite++) {
        sorted[i] = sprite;
    }

    CombSort(sorted + 1, m_count, CompareLayers);

    Sprite* last = m_sprites;

    for (i = 1; i <= m_count; i++) {
        Sprite* next = sorted[i];
        last->m_next = next;
        last = next;
    }

    last->m_next = 0;
}

// FUNCTION: RCRACERS 0x00415c40
int CompareLayers(const Sprite* p_a, const Sprite* p_b)
{
    return p_b->m_layer - p_a->m_layer;
}

// FUNCTION: RCRACERS 0x00415c50
void SpriteList::Load()
{
    Sort();
}

// FUNCTION: RCRACERS 0x00415c60
void SpriteList::Release()
{
    if (m_sprites) {
        Sprite* sprite = m_sprites + 1;

        for (int i = 1; i <= m_count; i++, sprite++) {
            sprite->Release();
        }
    }
}

// FUNCTION: RCRACERS 0x00415c90
void SpriteList::Prepare()
{
    for (Sprite* sprite = m_sprites->m_next; sprite; sprite = sprite->m_next) {
        if (sprite->m_flags & 2) {
            // a method without code, folded into the one empty function
            DoNothing((ModelData*) sprite);
        }
    }
}

// FUNCTION: RCRACERS 0x00415cb0
void SpriteList::DrawBelow()
{
    for (Sprite* sprite = m_sprites->m_next; sprite; sprite = sprite->m_next) {
        if ((sprite->m_flags & 2) && sprite->m_layer >= 0) {
            sprite->Draw();
        }
    }
}

// FUNCTION: RCRACERS 0x00415ce0
void SpriteList::DrawAbove()
{
    for (Sprite* sprite = m_sprites->m_next; sprite; sprite = sprite->m_next) {
        if ((sprite->m_flags & 2) && sprite->m_layer < 0) {
            sprite->Draw();
        }
    }
}
