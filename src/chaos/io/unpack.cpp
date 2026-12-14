// LZO-packed resources
#include "chaos/common.h"
#include "chaos/io/unpack.h"
#include "lzo.h"

#define SOURCE_FILE "c:\\rcracing\\Dev\\chaos\\io\\UNPACK.CPP"

// GLOBAL: RCRACERS 0x0046e568
int g_lzoNeedsInit = 1;

// FUNCTION: RCRACERS 0x00453f40
unsigned int GetUnpackedSize(int p_type, const PackedData* p_packed)
{
    if (!p_packed) {
        Assert(SOURCE_FILE, 49, "", 1);
    }

    if (p_type) {
        if ((p_type & 0xf) == 0xd) {
            p_type >>= 4;
        }

        if (p_type) {
            return p_packed->m_size;
        }
    }

    return 0;
}

// Returns the actual length of the unpacked data.
inline unsigned int Inflate(const unsigned char* p_source, unsigned int p_packedSize, unsigned char* p_dest, unsigned int p_size)
{
    int result = lzo1x_decompress(p_source, p_packedSize, p_dest, &p_size, 0);
    Format("LZO decompress failed = %d", result);
    return p_size;
}

// FUNCTION: RCRACERS 0x00453f80
unsigned int Unpack(int p_type, const PackedData* p_packed, UnpackBuffer* p_out)
{
    if (!p_packed || !p_out || !p_out->m_data) {
        Assert(SOURCE_FILE, 68, "", 1);
    }

    if (g_lzoNeedsInit) {
        int error = lzo_init();
        if (error) {
            Assert(SOURCE_FILE, 74, Format("%s: %d", "Unable to init", error), 1);
        }
        g_lzoNeedsInit = 0;
    }

    unsigned char* dest = p_out->m_data;
    unsigned int size = p_packed->m_size;
    unsigned int packedSize = p_packed->m_packedSize;
    Format("Unpack buffer too small: %d > %d", size, p_out->m_capacity);
    return Inflate(p_packed->m_data, packedSize, dest, size);
}
