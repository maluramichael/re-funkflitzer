#ifndef PARTICLES_H
#define PARTICLES_H

#include "math/vector3.h"

// a spark or a splash flying through the world, name invented, SIZE 0x50
struct Particle {
    Particle();
    ~Particle() {}

    void Start(const Vector3& p_position, const Vector3& p_velocity, int p_color);
    int GetAge();
    void Update();
    void Draw();

    int m_age;                // 0x00, 0 = free
    int m_color;              // 0x04
    char m_unk0x08[0x24];     // 0x08
    Vector3 m_position;       // 0x2c
    Vector3 m_velocity;       // 0x38
    char m_unk0x44[0xc];      // 0x44
};

// all particles of a race, name invented
class Particles {
public:
    Particles();
    ~Particles();

    void Init(int p_count);
    void Add(const Vector3& p_position, const Vector3& p_velocity, int p_color);
    void Update();
    void Draw();
    void Create(int p_count);
    void Release();

    int m_count;           // 0x00
    Particle* m_particles; // 0x04
};

extern Particles g_particles; // 0x10d2b10

#endif
