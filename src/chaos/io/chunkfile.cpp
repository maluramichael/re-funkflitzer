// files of chunks: a tag of four letters, the size and the data. The top bit of a size marks a chunk
// that holds chunks itself.
// NO-EH (the original has no unwind tables here)
#include "chaos/io/bfile.h"
#include "util/string.h"

#include <string.h>

int CompareStringN(const char* p_a, const char* p_b, int p_count); // 0x43c6f0

// FUNCTION: RCRACERS 0x0043f5e0
TBBFile::TBBFile()
{
    memset(&m_state, 0, sizeof(m_state));
    m_depth = 0;
}

// FUNCTION: RCRACERS 0x0043f610
TBBFile::~TBBFile()
{
    while (m_depth && EndChunk()) {
    }
}

// FUNCTION: RCRACERS 0x0043f640
bool TBBFile::CreateChunk(const char* p_tag)
{
    if (p_tag && StringLength(p_tag) == 4 && m_depth < 2) {
        m_state.m_ends[m_depth] = Tell();

        if (Write(p_tag, 4) == 4 && Write("####", 4) == 4) {
            if (m_depth) {
                m_state.m_ends[m_depth - 1] |= 0x80000000;
            }

            m_depth++;
            return 1;
        }

        Seek(m_state.m_ends[m_depth], 0);
    }

    return 0;
}

// FUNCTION: RCRACERS 0x0043f6d0
bool TBBFile::EndChunk()
{
    if (!m_depth) {
        memset(&m_state, 0, sizeof(m_state));
        return 0;
    }

    int end = Tell();
    int size = end - (m_state.m_ends[m_depth - 1] & 0x7fffffff) - 8;

    if (size < 0) {
        return 0;
    }

    if (!Seek(-4 - size, 1)) {
        return 0;
    }

    if (m_state.m_ends[m_depth - 1] & 0x80000000) {
        size |= 0x80000000;
    }

    int header = size;
    bool written = Write(&header, 4) != 0;
    Seek(end, 0);

    if (written) {
        m_depth--;
    }

    return written;
}

// FUNCTION: RCRACERS 0x0043f780
bool TBBFile::FindChunk(const char* p_tag, int p_index)
{
    int length = StringLength(p_tag);

    if (length < 4 || length % 4 != 0 || length > 8) {
        return 0;
    }

    if (!m_state.m_ends[0]) {
        char tag[4];
        Read(tag, 4);
        Seek(-4, 1);

        for (int i = 0; i < 4; i++) {
            if (tag[i] <= ' ') {
                return 0;
            }
        }

        Seek(0, 2);
        m_state.m_ends[0] = Tell() | 0x80000000;
    }

    ChunkState saved = m_state;
    int target;

    if (!CompareStringN(p_tag, m_state.m_tags[0], 9)) {
        if (!m_state.m_index && Tell() == (int) m_state.m_position) {
            return 1;
        }

        if (m_state.m_index == -1) {
            Seek(m_state.m_position, 0);
            return 1;
        }

        if (m_state.m_index) {
            if (p_index) {
                target = p_index;

                if (m_state.m_index < p_index) {
                    p_index -= m_state.m_index;
                    goto search;
                }

                if (m_state.m_index <= p_index) {
                    Seek(m_state.m_position, 0);
                    return 1;
                }

                goto rewind;
            }

            target = m_state.m_index + 1;
            p_index = 1;
            goto search;
        }

        target = p_index;

        if (!p_index) {
            p_index = 1;
            goto search;
        }
    }
    else if (p_index > 0) {
        target = p_index;
    }
    else {
        p_index = 1;
        target = 0;
        goto search;
    }

rewind : {
    unsigned int end = m_state.m_ends[0];
    memset(&m_state, 0, sizeof(m_state));
    m_state.m_ends[0] = end;
    Seek(0, 0);
}

search:
    if (!(m_state.m_ends[m_state.m_level] & 0x80000000)) {
        m_state.m_position += m_state.m_size;
    }

    Seek(m_state.m_position, 0);

    // one round per chunk to skip; written this way the loop is not rotated
    while (1) {
        if (p_index--) {
            for (;;) {
                int level = m_state.m_level;

                if ((m_state.m_ends[level] & 0x7fffffff) == m_state.m_position) {
                    if (!level) {
                        goto fail;
                    }

                    m_state.m_level = level - 1;
                    continue;
                }

                if (!(m_state.m_ends[level] & 0x80000000)) {
                    m_state.m_position += m_state.m_size;
                    Seek(m_state.m_position, 0);
                    continue;
                }

                if (Read(m_state.m_tags[level], 4) != 4) {
                    goto fail;
                }

                if (++m_state.m_level > 2) {
                    goto fail;
                }

                m_state.m_tags[m_state.m_level][0] = 0;
                m_state.m_position += 8;

                unsigned int size;
                Read(&size, 4);
                m_state.m_size = size;
                m_state.m_ends[m_state.m_level] = m_state.m_position + m_state.m_size;
                m_state.m_size &= 0x7fffffff;

                if (m_state.m_size >= (m_state.m_ends[0] & 0x7fffffff)) {
                    goto fail;
                }

                if (m_state.m_level * 4 == length && !CompareStringN(m_state.m_tags[0], p_tag, length)) {
                    break;
                }
            }
            continue;
        }
        break;
    }

    m_state.m_index = target;
    return 1;

fail:
    m_state = saved;
    Seek(m_state.m_position, 0);
    return 0;
}
