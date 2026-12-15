// LZO1X decompression. The game links Oberhumer's LZO library, which is not part of this project; this is
// an own implementation written from the description of the LZO1X stream format. Same results for valid
// data, and it also checks the bounds of input and output. STUB tells reccmp the addresses but keeps the
// library out of the comparison.
#include "lzo.h"

// error codes of the library
#define LZO_OK 0
#define LZO_INPUT_OVERRUN (-4)
#define LZO_OUTPUT_OVERRUN (-5)
#define LZO_LOOKBEHIND_OVERRUN (-6)
#define LZO_INPUT_NOT_CONSUMED (-8)

// STUB: RCRACERS 0x004616d0
int lzo_init()
{
    return LZO_OK;
}

struct LzoStream {
    const unsigned char* m_in;
    const unsigned char* m_inEnd;
    unsigned char* m_outStart;
    unsigned char* m_out;
    unsigned char* m_outEnd;
    int m_error;

    unsigned int Byte()
    {
        if (m_in >= m_inEnd) {
            m_error = LZO_INPUT_OVERRUN;
            return 0;
        }
        return *m_in++;
    }

    // a length field of p_bits ones: zero means 255 for each zero byte that follows plus the next byte
    unsigned int Length(unsigned int p_field, unsigned int p_max)
    {
        if (p_field) {
            return p_field;
        }
        unsigned int length = p_max;
        unsigned int b;
        while ((b = Byte()) == 0 && !m_error) {
            length += 255;
        }
        return length + b;
    }

    void Literals(unsigned int p_count)
    {
        if (p_count > (unsigned int) (m_inEnd - m_in)) {
            m_error = LZO_INPUT_OVERRUN;
        } else if (p_count > (unsigned int) (m_outEnd - m_out)) {
            m_error = LZO_OUTPUT_OVERRUN;
        } else {
            while (p_count--) {
                *m_out++ = *m_in++;
            }
        }
    }

    // byte by byte on purpose: a match may overlap the bytes it produces
    void Match(unsigned int p_distance, unsigned int p_length)
    {
        if (p_distance > (unsigned int) (m_out - m_outStart)) {
            m_error = LZO_LOOKBEHIND_OVERRUN;
        } else if (p_length > (unsigned int) (m_outEnd - m_out)) {
            m_error = LZO_OUTPUT_OVERRUN;
        } else {
            const unsigned char* from = m_out - p_distance;
            while (p_length--) {
                *m_out++ = *from++;
            }
        }
    }
};

// p_dstLength: room in p_dst on entry, bytes written on return
// STUB: RCRACERS 0x00460f80
int lzo1x_decompress(const unsigned char* p_src, unsigned int p_srcLength, unsigned char* p_dst,
                     unsigned int* p_dstLength, void* p_work)
{
    LzoStream s;
    s.m_in = p_src;
    s.m_inEnd = p_src + p_srcLength;
    s.m_outStart = s.m_out = p_dst;
    s.m_outEnd = p_dst + *p_dstLength;
    s.m_error = LZO_OK;

    // literals copied by the last instruction: 0, 1 to 3, or 4 for a longer run
    unsigned int state = 0;
    if (p_srcLength && *s.m_in > 17) {
        unsigned int count = s.Byte() - 17;
        s.Literals(count);
        state = count < 4 ? count : 4;
    }

    while (!s.m_error) {
        unsigned int op = s.Byte();
        unsigned int distance;
        unsigned int length;
        if (op < 16) {
            if (state == 0) {
                // a run of literals
                s.Literals(s.Length(op, 15) + 3);
                state = 4;
                continue;
            }
            // a short match: two bytes right after literals, three bytes after a longer run
            distance = (s.Byte() << 2) + (op >> 2) + (state == 4 ? 2049 : 1);
            length = state == 4 ? 3 : 2;
        } else if (op < 32) {
            // a far match, or the end of the stream
            length = s.Length(op & 7, 7) + 2;
            unsigned int low = s.Byte();
            unsigned int field = low | (s.Byte() << 8);
            distance = 16384 + ((op & 8) << 11) + (field >> 2);
            if (distance == 16384) {
                break;
            }
            op = low;
        } else if (op < 64) {
            length = s.Length(op & 31, 31) + 2;
            unsigned int low = s.Byte();
            distance = ((low | (s.Byte() << 8)) >> 2) + 1;
            op = low;
        } else {
            // a near match of 3 to 8 bytes
            length = op < 128 ? 3 + ((op >> 5) & 1) : 5 + ((op >> 5) & 3);
            distance = (s.Byte() << 3) + ((op >> 2) & 7) + 1;
        }
        if (s.m_error) {
            break;
        }
        s.Match(distance, length);
        // the two low bits of the instruction count the literals that follow
        state = op & 3;
        s.Literals(state);
    }

    *p_dstLength = s.m_out - p_dst;
    if (s.m_error) {
        return s.m_error;
    }
    return s.m_in == s.m_inEnd ? LZO_OK : LZO_INPUT_NOT_CONSUMED;
}
