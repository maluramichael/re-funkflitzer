// Packing of "TBW1" sounds, 4 bits for a sample. Both routines are hand written assembly in the original.
#include "chaos/sound/device.h"

#define MAX_INDEX 88

// GLOBAL: RCRACERS 0x0046cf54
short g_adpcmIndexSteps[16] = {-1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8};

// GLOBAL: RCRACERS 0x0046cf74
unsigned short g_adpcmSteps[MAX_INDEX + 1] = {
    7,     8,     9,     10,    11,    12,    13,    14,    16,    17,    19,    21,    23,    25,    28,
    31,    34,    37,    41,    45,    50,    55,    60,    66,    73,    80,    88,    97,    107,   118,
    130,   143,   157,   173,   190,   209,   230,   253,   279,   307,   337,   371,   408,   449,   494,
    544,   598,   658,   724,   796,   876,   963,   1060,  1166,  1282,  1411,  1552,  1707,  1878,  2066,
    2272,  2499,  2749,  3024,  3327,  3660,  4026,  4428,  4871,  5358,  5894,  6484,  7132,  7845,  8630,
    9493,  10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767};

// GLOBAL: RCRACERS 0x0046d02a
int g_adpcmSize;

// GLOBAL: RCRACERS 0x0046d026
int g_adpcmSamplesLeft;

// GLOBAL: RCRACERS 0x0046d030
int g_adpcmStep;

// adds the difference of the code in m_unk0x1e to the predicted sample and adapts the step
static inline int ApplyCode(AdpcmState* p_state)
{
    p_state->m_unk0x18 = 0;

    int step = (unsigned short) p_state->m_step;
    int code = (unsigned short) p_state->m_unk0x1e;

    if (code & 4) {
        p_state->m_unk0x18 += step;
    }
    if (code & 2) {
        p_state->m_unk0x18 += step >> 1;
    }
    if (code & 1) {
        p_state->m_unk0x18 += step >> 2;
    }
    p_state->m_unk0x18 += step >> 3;
    if (code & 8) {
        p_state->m_unk0x18 = -p_state->m_unk0x18;
    }

    int sample = p_state->m_unk0x14 + p_state->m_unk0x18;

    if (sample >= 32767) {
        sample = 32767;
    }
    if (sample <= -32768) {
        sample = -32768;
    }
    p_state->m_unk0x14 = sample;
    return sample;
}

static inline void AdaptStep(AdpcmState* p_state)
{
    p_state->m_index += g_adpcmIndexSteps[(unsigned short) p_state->m_unk0x1e];
    if ((unsigned short) p_state->m_index >= 0x8000) {
        p_state->m_index = 0;
    } else if ((unsigned short) p_state->m_index > MAX_INDEX) {
        p_state->m_index = MAX_INDEX;
    }

    unsigned short step = g_adpcmSteps[(unsigned short) p_state->m_index];

    p_state->m_unk0x10++;
    p_state->m_step = step;
}

// unpacks p_size bytes of samples and returns p_size
// FUNCTION: RCRACERS 0x004414d0
int __cdecl UnpackAdpcm(AdpcmState* p_state, int p_size)
{
    g_adpcmSize = p_size;
    if (p_state->m_bits == 16) {
        p_size = (unsigned int) p_size >> 1;
    }
    g_adpcmSamplesLeft = p_size;

    unsigned char* source = (unsigned char*) p_state->m_source;
    unsigned char* target = (unsigned char*) p_state->m_target;

    do {
        if (p_state->m_unk0x10 & 1) {
            p_state->m_unk0x1e = ((unsigned short) p_state->m_unk0x1c >> 4) & 0xf;
        } else {
            p_state->m_unk0x1c = *source++;
            p_state->m_unk0x1e = p_state->m_unk0x1c & 0xf;
        }

        int sample = ApplyCode(p_state);

        if (p_state->m_bits == 16) {
            *(short*) target = sample;
            target += 2;
        } else {
            *target++ = (sample >> 8) ^ 0x80;
        }
        AdaptStep(p_state);
    } while (--g_adpcmSamplesLeft);

    p_state->m_source = source;
    p_state->m_target = target;
    return g_adpcmSize;
}

// packs p_size bytes of samples and returns a quarter of p_size
// FUNCTION: RCRACERS 0x004415f3
int __cdecl PackAdpcm(AdpcmState* p_state, int p_size)
{
    g_adpcmSize = p_size;
    if (p_state->m_bits == 16) {
        p_size = (unsigned int) p_size >> 1;
    }
    g_adpcmSamplesLeft = p_size;

    unsigned char* source = (unsigned char*) p_state->m_source;
    unsigned char* target = (unsigned char*) p_state->m_target;

    do {
        int sample;

        if (p_state->m_bits == 16) {
            sample = *(short*) source;
            source += 2;
        } else {
            sample = (short) ((*source++ ^ 0x80) << 8);
        }

        int difference = sample - (short) p_state->m_unk0x14;
        int code = 0;

        if (difference < 0) {
            difference = -difference;
            code = 8;
        }
        p_state->m_unk0x1e = code;
        g_adpcmStep = p_state->m_step;

        int bit = 4;

        for (int i = 3; i > 0; i--) {
            if (difference >= g_adpcmStep) {
                p_state->m_unk0x1e |= bit;
                difference -= g_adpcmStep;
            }
            g_adpcmStep = (unsigned int) g_adpcmStep >> 1;
            bit >>= 1;
        }
        p_state->m_unk0x18 = difference;

        if (p_state->m_unk0x10 & 1) {
            *target++ = (p_state->m_unk0x1e << 4) | p_state->m_unk0x1c;
        } else {
            p_state->m_unk0x1c = p_state->m_unk0x1e & 0xf;
        }
        ApplyCode(p_state);
        AdaptStep(p_state);
    } while (--g_adpcmSamplesLeft);

    p_state->m_source = source;
    p_state->m_target = target;
    return (unsigned int) g_adpcmSize >> 2;
}
