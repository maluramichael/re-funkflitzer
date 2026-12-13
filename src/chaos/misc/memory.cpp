// the allocations of the library
// NO-EH (the original has no unwind tables here)
#include "chaos/misc/memory.h"

#include <stdlib.h>

// FUNCTION: RCRACERS 0x00440990
void* __fastcall AllocMemory(unsigned int p_size, unsigned int p_flags)
{
    if (p_flags & 1) {
        return calloc(p_size, 1);
    }

    return malloc(p_size);
}

// FUNCTION: RCRACERS 0x004409b0
void __fastcall FreeMemory(void* p_data)
{
    if (p_data) {
        free(p_data);
    }
}
