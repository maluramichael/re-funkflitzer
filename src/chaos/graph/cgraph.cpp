// cGraph.cpp: per-row offset tables of the software renderer's surfaces
#include "chaos/common.h"

#define SOURCE_FILE "c:\\rcracing\\Dev\\chaos\\graph\\cGraph.cpp"

// SIZE 0x14
class LineTable {
public:
    LineTable();
    ~LineTable();
    void Create(int p_width, int p_height, int p_pitch);

    int m_unk0x00; // 0x00
    int m_width;   // 0x04
    int m_height;  // 0x08
    int m_pitch;   // 0x0c
    int* m_lines;  // 0x10, offset of each row
};

// front and back table, SIZE 0x28
class LineTablePair {
public:
    LineTablePair();
    ~LineTablePair();

    LineTable m_first;  // 0x00
    LineTable m_second; // 0x14
};

// FUNCTION: RCRACERS 0x0044bec0
LineTablePair::~LineTablePair()
{
}

// FUNCTION: RCRACERS 0x0044bf10
LineTablePair::LineTablePair()
{
}

// FUNCTION: RCRACERS 0x0044bf60
LineTable::LineTable()
{
    m_unk0x00 = 0;
    m_lines = 0;
    Create(0, 0, 0);
}

// FUNCTION: RCRACERS 0x0044bf80
LineTable::~LineTable()
{
    delete m_lines;
    m_lines = 0;
}

// FUNCTION: RCRACERS 0x0044bfa0
void LineTable::Create(int p_width, int p_height, int p_pitch)
{
    delete m_lines;
    m_lines = 0;
    m_width = p_width;
    m_height = p_height;

    if (p_pitch > 0) {
        p_width = p_pitch;
    }

    m_pitch = p_width;

    if (p_height > 0) {
        m_lines = new int[p_height];

        if (!m_lines) {
            Assert(SOURCE_FILE, 103, "", 1);
        }

        for (int i = 0; i < m_height; i++) {
            m_lines[i] = m_pitch * i;
        }
    }
}
