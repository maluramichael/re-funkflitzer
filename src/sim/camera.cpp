// what the camera of a track needs to draw
#include "chaos/graph/palette.h"
#include "sim/dirty.h"
#include "math/matrix.h"
#include "sim/track.h"

#include <math.h>
#include <windows.h>

#include "chaos/graph/surface.h"

// the colour of the track palette closest to these values
// FUNCTION: RCRACERS 0x004101d0
int GetTrackColor(int p_red, int p_green, int p_blue)
{
    unsigned char rgb[4];

    rgb[0] = p_red;
    rgb[1] = p_green;
    rgb[2] = p_blue;
    rgb[3] = 0;
    return FindColor((const PALETTEENTRY*) g_track.m_palette, rgb);
}

// FUNCTION: RCRACERS 0x00410200
int FindTrackColor(int p_color)
{
    unsigned char rgb[4] = {GetRValue(p_color), GetGValue(p_color), GetBValue(p_color), 0};

    return FindColor((const PALETTEENTRY*) g_track.m_palette, rgb);
}

// the offset from p_from to p_to
static inline void Difference(Vector3& p_result, const Vector3& p_to, const Vector3& p_from)
{
    p_result.x = p_to.x;
    p_result.y = p_to.y;
    p_result.z = p_to.z;
    p_result.x -= p_from.x;
    p_result.y -= p_from.y;
    p_result.z -= p_from.z;
}

// the depth as the depth table stores it
static inline unsigned short ToDepth(float p_distance)
{
    float depth = p_distance * 16.0f;

    if (depth >= 65535.0f) {
        depth = 65535.0f;
    } else if (depth <= 0.0f) {
        depth = 0.0f;
    }
    return (unsigned short) depth;
}

// false behind the camera
// FUNCTION: RCRACERS 0x00410230
bool Camera::ProjectPoint(const Vector3& p_position, LinePoint* p_result)
{
    Vector3 offset;
    Vector3 view;

    Difference(offset, p_position, m_position);
    Transform(offset, m_rotation, view);

    if (view.y > 0.0f) {
        int left = m_center[0] - g_scrollX;
        Vector2 screen;
        screen.x = view.x * m_zoom / view.y;
        screen.y = view.z * m_zoom / view.y;
        p_result->x = left + (int) screen.x;
        p_result->y = m_center[1] - (int) screen.y - g_scrollY;
        p_result->z = ToDepth(view.y);
        return true;
    }
    return false;
}

// also how big something of p_radius appears there
// FUNCTION: RCRACERS 0x00410330
bool Camera::Project(const Vector3& p_position, Projection* p_result, float p_radius)
{
    Vector3 offset;
    Vector3 view;

    Difference(offset, p_position, m_position);
    Transform(offset, m_rotation, view);

    if (view.y > 0.0f) {
        int left = m_center[0] - g_scrollX;
        Vector2 screen;
        screen.x = view.x * m_zoom / view.y;
        screen.y = view.z * m_zoom / view.y;

        p_result->m_x = left + (int) screen.x;
        p_result->m_y = m_center[1] - (int) screen.y - g_scrollY;
        p_result->m_depth = ToDepth(view.y);
        p_result->m_size = p_radius * m_zoom / view.y;
        p_result->m_visible = true;
        return true;
    }
    p_result->m_visible = false;
    return false;
}

// the camera as a track file has it
struct CameraSetup {
    Vector3 m_position;
    Vector3 m_target;
    float m_fov;
};

static inline double Length(const Vector3& p_vector)
{
    return sqrt(p_vector.x * p_vector.x + p_vector.y * p_vector.y + p_vector.z * p_vector.z);
}

// Vector3::Scale is out of line in the original only for the third axis, where VC6 stopped inlining
static inline void Normalize(Vector3& p_vector)
{
    float length = (float) Length(p_vector);

    if (length != 0.0f) {
        float factor = (float) (1.0 / length);

        p_vector.x *= factor;
        p_vector.y *= factor;
        p_vector.z *= factor;
    }
}

// a direction that can be built in place
struct Heading : public Vector3 {
    Heading()
    {
    }

    Heading(float p_x, float p_y, float p_z)
    {
        x = p_x;
        y = p_y;
        z = p_z;
    }
};

// p_data = a CameraSetup
// FUNCTION: RCRACERS 0x00410450
void Camera::SetModel(const void* p_data)
{
    const CameraSetup* setup = (const CameraSetup*) p_data;
    Vector3 forward;
    Vector3 up;

    m_position.x = setup->m_position.x;
    m_position.y = setup->m_position.y;
    m_position.z = setup->m_position.z;
    m_target.x = setup->m_target.x;
    m_target.y = setup->m_target.y;
    m_target.z = setup->m_target.z;
    m_fov = setup->m_fov;

    int width = g_backdropPitch;
    int height = g_backdropHeight;

    Difference(forward, m_target, m_position);
    // forward x (0, 0, 1): the products are folded, the original still subtracts the zero
    Heading right(forward.y - 0.0f, 0.0f - forward.x, 0.0f);
    up.x = right.y * forward.z - right.z * forward.y;
    up.y = right.z * forward.x - right.x * forward.z;
    up.z = right.x * forward.y - right.y * forward.x;

    Normalize(right);
    Normalize(forward);
    float length = (float) Length(up);
    if (length != 0.0f) {
        up.Scale((float) (1.0 / length));
    }

    m_rotation.SetColumn(0, right);
    m_rotation.SetColumn(1, forward);
    m_rotation.SetColumn(2, up);

    float tangent = tan(m_fov * 0.5f * (3.14159265358979323846 / 180.0));
    if (tangent == 0.0f) {
        m_zoom = 1e20f;
    } else {
        m_zoom = (float) (width / 2) / tangent;
    }
    m_center[0] = width / 2;
    m_center[1] = height / 2;
}
