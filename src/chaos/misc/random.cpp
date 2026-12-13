#define RANDOM_CONSTRUCTOR
#include "chaos/misc/random.h"

// SYNTHETIC: RCRACERS 0x0044df60
// $E2

// SYNTHETIC: RCRACERS 0x0044df70
// $E1

// SYNTHETIC: RCRACERS 0x0044df80
// $E5

// SYNTHETIC: RCRACERS 0x0044df90
// $E4

// GLOBAL: RCRACERS 0x010f4e90
Random g_random;

// GLOBAL: RCRACERS 0x010f4e94
Random g_effectRandom;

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
