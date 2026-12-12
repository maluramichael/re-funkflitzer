// 32-bit shift register: the new top bit is the parity of some low bits.
class Random {
public:
    unsigned int Step();
    int Range(int p_min, int p_max);

    unsigned int m_state; // 0x00
};

// FUNCTION: RCRACERS 0x0044dfa0
unsigned int Random::Step()
{
    unsigned int state = m_state;
    return m_state = ((((((state & 0xfffffffe) ^ (state << 1)) << 1) ^ (state & 0xfffffffc)) << 2 ^ (state & 0xfffffff0)) << 2 ^
               (state & 0xffffffc0))
                  << 25 ^
              (state & 0x80000000) | (state >> 1);
}

// FUNCTION: RCRACERS 0x0044dfe0
int Random::Range(int p_min, int p_max)
{
    if (p_min < p_max) {
        return Step() % (p_max - p_min + 1) + p_min;
    }

    return p_min;
}
