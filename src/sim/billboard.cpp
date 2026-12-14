// pictures that stand in the world: animations and the trails of puffs
#include "chaos/graph/bitmap.h"
#include "chaos/graph/surface.h"
#include "sim/track.h"
#include "sim/weapons.h"

// member by member, the struct copy of VC6 goes through an address register
static inline void Copy(Vector3& p_to, const Vector3& p_from)
{
    p_to.x = p_from.x;
    p_to.y = p_from.y;
    p_to.z = p_from.z;
}

static inline void Move(Vector3& p_position, const Vector3& p_velocity)
{
    p_position.x += p_velocity.x;
    p_position.y += p_velocity.y;
    p_position.z += p_velocity.z;
}

// FUNCTION: RCRACERS 0x0040fd40
void Billboard::Set(BitmapSet* p_bitmaps, float p_size)
{
    m_bitmaps = p_bitmaps;
    m_size = p_size;
    m_frame = 0;
}

// FUNCTION: RCRACERS 0x0040fd60
void Billboard::Draw(const Vector3& p_position, unsigned char p_stipple)
{
    if (m_bitmaps && m_frame >= 0 && (unsigned int) m_frame < (unsigned int) m_bitmaps->m_count) {
        Bitmap* bitmap = m_bitmaps->GetFrame(m_frame);
        Size frame;
        frame.width = m_bitmaps->m_width;
        frame.height = m_bitmaps->m_height;
        Point offset;
        offset.x = bitmap->m_originX - (frame.width >> 1);
        offset.y = bitmap->m_originY - (frame.height >> 1);

        Projection projection;
        g_track.m_camera.Project(p_position, &projection, m_size);

        float scale = projection.m_size / frame.width;
        int height = (int) (bitmap->m_height * scale);
        int width = (int) (bitmap->m_width * scale);
        Size size;
        size.width = width;
        size.height = height;

        offset.x = (int) (offset.x * scale);
        offset.y = (int) (offset.y * scale);
        Rect box;
        box.x = projection.m_x + offset.x;
        box.y = projection.m_y + offset.y;
        box.right = box.x + size.width - 1;
        box.bottom = box.y + size.height - 1;

        g_screen.m_stipple = p_stipple;
        g_screen.m_keepDepth = 1;
        bitmap->DrawTinted(box, projection.m_depth, &size);
        g_screen.m_stipple = 0;
        g_screen.m_keepDepth = 0;
    }
}

// true when the animation starts over
// FUNCTION: RCRACERS 0x0040fe90
bool Billboard::Next()
{
    if (!m_bitmaps || (unsigned int) ++m_frame >= (unsigned int) m_bitmaps->m_count) {
        m_frame = 0;
    }
    return m_frame == 0;
}

// FUNCTION: RCRACERS 0x0040fec0
void Trail::Start(void* p_bitmap, float p_size)
{
    m_visible = 0;
    m_stippled = 0;
    m_bitmaps = (BitmapSet*) p_bitmap;
    m_size = p_size;
}

// moves every puff one step on, p_position 0 adds no new one
// FUNCTION: RCRACERS 0x0040fee0
void Trail::Add(const Vector3* p_position, const Vector3* p_velocity, unsigned char p_stipple)
{
    m_visible <<= 1;
    m_stippled <<= 1;
    for (int i = 7; 0 < i; i--) {
        Copy(m_positions[i], m_positions[i - 1]);
        Copy(m_velocities[i], m_velocities[i - 1]);
        Move(m_positions[i], m_velocities[i]);
    }

    if (p_position) {
        Copy(m_positions[0], *p_position);
        if (p_velocity) {
            Copy(m_velocities[0], *p_velocity);
        } else {
            m_velocities[0].z = m_velocities[0].y = m_velocities[0].x = 0.0f;
        }
        m_visible |= 1;
        if (p_stipple) {
            m_stippled |= 1;
        }
    }
}

// puff i shows picture i - 1
// FUNCTION: RCRACERS 0x0040ffb0
void Trail::Prepare()
{
    if (!m_bitmaps) {
        return;
    }

    for (int i = 1; i < 8 && (unsigned int) i <= (unsigned int) m_bitmaps->m_count; i++) {
        if (m_visible & (1 << i)) {
            Bitmap* bitmap = m_bitmaps->GetFrame(i - 1);
            Size frame;
            frame.width = m_bitmaps->m_width;
            frame.height = m_bitmaps->m_height;
            Point offset;
            offset.x = bitmap->m_originX - (frame.width >> 1);
            offset.y = bitmap->m_originY - (frame.height >> 1);

            Projection projection;
            g_track.m_camera.Project(m_positions[i], &projection, m_size);

            float scale = projection.m_size / frame.width;
            Size size;
            size.width = (int) (bitmap->m_width * scale);
            size.height = (int) (bitmap->m_height * scale);

            offset.x = (int) (offset.x * scale);
            offset.y = (int) (offset.y * scale);
            int left = projection.m_x + offset.x;
            int top = projection.m_y + offset.y;

            // from here on size is the lower right corner, still inside the box
            size.width += left - 1;
            size.height += top - 1;
            m_boxes[i].m_left = left;
            m_boxes[i].m_top = top;
            m_boxes[i].m_right = size.width;
            m_boxes[i].m_bottom = size.height;
            m_depths[i] = projection.m_depth;
        }
    }
}

// FUNCTION: RCRACERS 0x00410100
void Trail::Draw()
{
    if (!m_bitmaps) {
        return;
    }

    for (int i = 1; i < 8 && (unsigned int) i <= (unsigned int) m_bitmaps->m_count; i++) {
        int bit = 1 << i;

        if (m_visible & bit) {
            Bitmap* bitmap = m_bitmaps->GetFrame(i - 1);
            const Point& corner = (const Point&) m_boxes[i];

            // right and bottom are still inside the box, hence the 1
            Size size;
            size.width = m_boxes[i].m_right;
            size.height = m_boxes[i].m_bottom;
            size.width -= corner.x;
            size.height -= corner.y;
            size.width++;
            size.height++;

            g_screen.m_stipple = (m_stippled & bit) != 0;
            bitmap->DrawTinted((const Point&) m_boxes[i], m_depths[i], &size);
            g_screen.m_stipple = 0;
        }
    }
}
