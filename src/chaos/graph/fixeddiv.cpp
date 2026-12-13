// Division of 16.16 fixed point numbers, hand written assembly in the original: the 48 bit dividend goes
// straight into one idiv.
#include "chaos/graph/texture.h"

// FUNCTION: RCRACERS 0x00454040
int __cdecl FixedDiv(int p_a, int p_b)
{
    return (int) (((__int64) p_a << 16) / p_b);
}
