// Turning a picture upside down, hand written assembly in the original.
#include "chaos/graph/bmtable.h"

// p_width is in bytes, only whole groups of four are swapped
// FUNCTION: RCRACERS 0x0044b5b0
void __cdecl FlipRows(void* p_data, unsigned int p_width, unsigned int p_height, int p_pitch)
{
    unsigned int* top = (unsigned int*) p_data;
    unsigned int* bottom = (unsigned int*) ((unsigned char*) p_data + (p_height * p_pitch - p_pitch));

    if (p_width >> 2) {
        for (unsigned int rows = p_height >> 1; rows; rows--) {
            unsigned int count = p_width >> 2;

            do {
                unsigned int value = *top;
                *top++ = *bottom;
                *bottom++ = value;
            } while (--count);

            bottom = (unsigned int*) ((unsigned char*) bottom - p_width - p_pitch);
            top = (unsigned int*) ((unsigned char*) top - p_width + p_pitch);
        }
    }
}
