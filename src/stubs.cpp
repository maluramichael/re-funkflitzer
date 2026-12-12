// Placeholders for functions that matched code calls but that are not rebuilt yet.
// They only give reccmp a name for the call target.
#include "chaos/common.h"
#include "chaos/io/resblock.h"
#include "lzo.h"

// STUB: RCRACERS 0x0044de70
char* __cdecl Format(const char* p_format, ...)
{
    return 0;
}

// STUB: RCRACERS 0x0044de90
void Assert(const char* p_file, int p_line, const char* p_message, int p_fatal)
{
}

// STUB: RCRACERS 0x00451530
int ResBlock::FindIndex(const char* p_name)
{
    return 0;
}

// STUB: RCRACERS 0x00460f80
int lzo1x_decompress(const unsigned char* p_src, unsigned int p_srcLength, unsigned char* p_dst,
                     unsigned int* p_dstLength, void* p_work)
{
    return 0;
}

// STUB: RCRACERS 0x004616d0
int lzo_init()
{
    return 0;
}
