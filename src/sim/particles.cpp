// the particles of a race
#include "chaos/graph/surface.h"
#include "sim/grid.h"
#include "sim/particles.h"
#include "sim/race.h"
#include "sim/track.h"

#include <math.h>

// GLOBAL: RCRACERS 0x010d2b10
Particles g_particles;

// SYNTHETIC: RCRACERS 0x00416020
// $E5

// SYNTHETIC: RCRACERS 0x00416030
// $E2

// SYNTHETIC: RCRACERS 0x00416040
// $E4

// SYNTHETIC: RCRACERS 0x00416050
// $E3

// FUNCTION: RCRACERS 0x00416060
Particle::Particle()
{
    m_age = 0;
}

// FUNCTION: RCRACERS 0x00416070
void Particle::Start(const Vector3& p_position, const Vector3& p_velocity, int p_color)
{
    m_age = 1;
    m_position.x = p_position.x;
    m_position.y = p_position.y;
    m_position.z = p_position.z;
    m_velocity.x = p_velocity.x;
    m_velocity.y = p_velocity.y;
    m_velocity.z = p_velocity.z;
    m_color = p_color;
}

// FUNCTION: RCRACERS 0x004160b0
int Particle::GetAge()
{
    return m_age;
}

// FUNCTION: RCRACERS 0x004160c0
void Particle::Update()
{
    if (m_age > 0) {
        m_age++;

        float gravity = g_route.m_gravity;

        if ((g_cheats.m_flags & 0x200) == 0x200) {
            gravity *= 0.5f;
        }

        if ((g_cheats.m_flags & 0x400) == 0x400) {
            gravity = gravity + gravity;
        }

        m_velocity.z += gravity;
        Vector3& position = m_position;
        position.x += m_velocity.x;
        position.y += m_velocity.y;
        position.z += m_velocity.z;

        if (!g_track.m_grid->IsInside(m_position) || g_track.m_grid->GetHeight(m_position) > m_position.z) {
            m_age = 0;
        }
    }
}

// the line a particle draws behind itself, from the particle backwards
struct Tail : public Vector3 {
    void Set(const Vector3& p_vector)
    {
        x = p_vector.x;
        y = p_vector.y;
        z = p_vector.z;
    }

    void Negate()
    {
        x = -x;
        y = -y;
        z = -z;
    }

    float Length() const
    {
        float sum = z * z + y * y + x * x;
        return (float) sqrt(sum);
    }

    void Shrink(float p_factor)
    {
        x *= p_factor;
        y *= p_factor;
        // only with this copy for z does VC6 give the code of the original
        double f = p_factor;
        z *= f;
    }

    void Add(const Vector3& p_vector)
    {
        x += p_vector.x;
        y += p_vector.y;
        z += p_vector.z;
    }
};

// a screen point with a destructor: the original registers one for both static variables below
struct StreakPoint : public LinePoint {
    ~StreakPoint() {}
};

// inline, so that the static variables have public names
inline void DrawStreak(const Vector3& p_from, const Vector3& p_to, const int& p_color)
{
    static StreakPoint from;
    static StreakPoint to;

    g_track.m_camera.ProjectPoint(p_from, &from);
    g_track.m_camera.ProjectPoint(p_to, &to);
    g_screen.m_keepDepth = 1;
    g_screen.DrawLine(from, to, p_color);
    g_screen.m_keepDepth = 0;
}

// FUNCTION: RCRACERS 0x00416160
void Particle::Draw()
{
    if (m_age > 0) {
        Tail tail;
        tail.Set(m_velocity);
        tail.Negate();

        float length = tail.Length();

        if (length > 0.5f) {
            tail.Shrink(0.5f / length);
        }

        tail.Add(m_position);
        DrawStreak(m_position, tail, m_color);
    }
}

// SYNTHETIC: RCRACERS 0x004162a0
// `DrawStreak'::`2'::to

// SYNTHETIC: RCRACERS 0x004162b0
// `DrawStreak'::`2'::from

// FUNCTION: RCRACERS 0x004162c0
Particles::Particles()
{
    m_count = 0;
    m_particles = 0;
}

// FUNCTION: RCRACERS 0x004162d0
Particles::~Particles()
{
    Release();
}

// FUNCTION: RCRACERS 0x004162e0
void Particles::Init(int p_count)
{
    Create(p_count);
}

// takes a free particle or the oldest one
// FUNCTION: RCRACERS 0x004162f0
void Particles::Add(const Vector3& p_position, const Vector3& p_velocity, int p_color)
{
    int found = -1;

    for (int i = 0; i < m_count; i++) {
        if (!m_particles[i].GetAge()) {
            found = i;
            break;
        }

        // the original compares with m_particles[-1] on the first live particle; that read faults when the array
        // starts a page
        if (found < 0 || m_particles[i].GetAge() > m_particles[found].GetAge()) {
            found = i;
        }
    }

    if (found != -1) {
        m_particles[found].Start(p_position, p_velocity, p_color);
    }
}

// FUNCTION: RCRACERS 0x004163a0
void Particles::Update()
{
    for (int i = 0; i < m_count; i++) {
        m_particles[i].Update();
    }
}

// FUNCTION: RCRACERS 0x004163d0
void Particles::Draw()
{
    for (int i = 0; i < m_count; i++) {
        m_particles[i].Draw();
    }
}

// FUNCTION: RCRACERS 0x00416400
void Particles::Create(int p_count)
{
    Release();

    if (p_count > 0) {
        m_particles = new Particle[p_count];

        if (m_particles) {
            m_count = p_count;
        }
    }
}

// FUNCTION: RCRACERS 0x00416490
void Particles::Release()
{
    delete[] m_particles;
    m_count = 0;
    m_particles = 0;
}
