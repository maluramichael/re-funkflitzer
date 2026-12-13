// reading compressed blocks of a TBFile
#include "chaos/io/bfile.h"
#include "chaos/misc/memory.h"
#include "util/lz.h"

#include <string.h>

// FUNCTION: RCRACERS 0x0044b410
unsigned int TBFile::ReadPacked(unsigned char** p_dest, unsigned int p_capacity, bool p_mayBeStored)
{
    if (p_dest) {
        unsigned char flags;
        Read(&flags, 1);
        int method = flags & 0x7f;
        bool sized = p_mayBeStored && !(flags & 0x80);

        if (method >= 0 && method < 4) {
            unsigned int unpacked;
            unsigned int packed;

            if (sized) {
                unsigned int value;
                Read(&value, 4);
                packed = value;
                unpacked = p_capacity;
            }
            else {
                unsigned int value;
                Read(&value, 4);
                packed = value - 4;
                Read(&value, 4);
                unpacked = value;
            }

            if (p_capacity && (!*p_dest || p_capacity < unpacked)) {
                unpacked = p_capacity;
            }

            if (packed && unpacked) {
                unsigned char* out = *p_dest;

                if (!out) {
                    out = (unsigned char*) AllocMemory(unpacked, 2);
                }

                unsigned char* data = (unsigned char*) AllocMemory(packed, 2);

                if (out && data) {
                    if (Read(data, packed) != packed) {
                        FreeMemory(data);
                    }
                    else {
                        switch (method) {
                        case 3:
                            Decompress(data, out, unpacked);
                            FreeMemory(data);
                            *p_dest = out;
                            return unpacked;
                        case 0:
                            if (unpacked > packed) {
                                unpacked = packed;
                            }

                            memcpy(out, data, unpacked);
                            break;
                        }

                        FreeMemory(data);
                        *p_dest = out;
                        return unpacked;
                    }
                }

                if (out != *p_dest) {
                    FreeMemory(out);
                    return 0;
                }
            }
        }
        else {
            Seek(-1, 1);
        }
    }

    return 0;
}
