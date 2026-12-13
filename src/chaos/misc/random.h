#ifndef RANDOM_H
#define RANDOM_H

// 32-bit shift register: the new top bit is the parity of some low bits.
class Random {
public:
// only for random.cpp, which builds the two generators: seen elsewhere it changes the code of
// Track::OnLoading
#ifdef RANDOM_CONSTRUCTOR
    Random() { m_state = 0x12345678; }
#endif
    unsigned int Step();
    int Range(int p_min, int p_max);

    unsigned int m_state; // 0x00
};

extern Random g_random; // 0x10f4e90

#endif
