// the frames of a bitmap table
// NO-EH (the original has no unwind tables here)
#include "chaos/graph/bmtable.h"
#include "chaos/misc/memory.h"

// FUNCTION: RCRACERS 0x0043ee10
void TBBitmapTable::FreeImages(unsigned int p_index)
{
    if (p_index == 0xffffffff) {
        for (int i = 0; i < m_count; i++) {
            FreeMemory(m_images[i].m_bits);
            m_images[i].m_bits = 0;
        }
    }
    else if (p_index < (unsigned int) m_count) {
        FreeMemory(m_images[p_index].m_bits);
        m_images[p_index].m_bits = 0;
    }
}

// FUNCTION: RCRACERS 0x0043ee80
void TBBitmapTable::ApplyColorMap(TableImage* p_image, unsigned char* p_map)
{
    if (p_image && p_map) {
        unsigned char* bits = p_image->m_bits;

        for (int y = p_image->m_height; y; y--) {
            for (int x = p_image->m_width; x; x--) {
                *bits = p_map[*bits];
                bits++;
            }

            bits += p_image->m_pitch - p_image->m_width;
        }
    }
}
