#ifndef UNPACK_H
#define UNPACK_H

// SIZE unknown
struct PackedData {
    unsigned int m_packedSize; // 0x00
    unsigned int m_size;       // 0x04
    unsigned char m_data[1];   // 0x08
};

struct UnpackBuffer {
    unsigned int m_capacity; // 0x00
    unsigned char* m_data;   // 0x04
};

unsigned int GetUnpackedSize(int p_type, const PackedData* p_packed);
unsigned int Unpack(int p_type, const PackedData* p_packed, UnpackBuffer* p_out);

#endif
