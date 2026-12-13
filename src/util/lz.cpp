#include "util/lz.h"

// FUNCTION: RCRACERS 0x0044b610
int __fastcall Decompress(const unsigned char* p_source, unsigned char* p_dest, int p_capacity)
{
    unsigned char* dest = p_dest;
    unsigned char widths = *p_source;
    const unsigned char* source = p_source + 1;
    unsigned int count = 0;

    // the number of items is stored in 1, 2 or 4 bytes
    if (widths > 1) {
        count = *source++ << 24;
        count += *source++ << 16;
    }

    if (widths > 0) {
        count += *source++ << 8;
    }

    count += *source++;

    const unsigned char* data = source + (count + 7) / 8;
    signed char flags = *source++;

    // one flag bit per item: back reference or single byte
    for (unsigned int i = 0; i < count; i++) {
        int rest = p_capacity;

        if (!rest) {
            break;
        }

        if (flags < 0) {
            unsigned short word = *data++ << 8;
            word += *data++;
            unsigned short length = (word & 0x3f) + 3;
            unsigned char* from = dest - 1 - (word >> 6);

            if (length > rest) {
                length = rest;
            }

            for (unsigned short n = 0; n < length; n++) {
                *dest++ = *from++;
            }

            p_capacity = rest - length;
        }
        else {
            *dest++ = *data++;
            p_capacity = rest - 1;
        }

        if ((i & 7) == 7) {
            flags = *source++;
        }
        else {
            flags <<= 1;
        }
    }

    return dest - p_dest;
}
