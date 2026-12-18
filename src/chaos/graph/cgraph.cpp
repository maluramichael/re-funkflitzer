// cGraph.cpp: per-row offset tables of the software renderer's surfaces
#include "chaos/common.h"
#include "chaos/graph/surface.h"

#include <string.h>

#define SOURCE_FILE "c:\\rcracing\\Dev\\chaos\\graph\\cGraph.cpp"

// the part of one row between p_left and p_right
inline void FillRow(int p_left, int p_right, int p_y, int p_color)
{
    unsigned char* row = g_screen.m_first.m_pixels + g_screen.m_first.m_lines[p_y] + p_left;

    // VC6 turns the loop into an inline memset behind a "p_left <= p_right" test
    for (int x = p_left; x <= p_right; x++) {
        *row++ = p_color;
    }
}

// the two rows of a circle that are p_dy above and below its centre
void FillCircleRows(int p_x, int p_y, int p_dx, int p_dy, int p_color);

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
    m_pixels = 0;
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
    char zero = 0; // an int does not give the same code
    delete m_lines;
    m_lines = 0;
    m_width = p_width;
    m_height = p_height;

    if (p_pitch > zero) {
        p_width = p_pitch;
    }

    m_pitch = p_width;

    if (p_height > zero) {
        m_lines = new int[p_height];

        if (!m_lines) {
            Assert(SOURCE_FILE, 103, "", 1);
        }

        for (int i = 0; i < m_height; i++) {
            m_lines[i] = m_pitch * i;
        }
    }
}

// FUNCTION: RCRACERS 0x0044c040
void Surface::Create(int p_width, int p_height, int p_pitch)
{
    m_first.Create(p_width, p_height, p_pitch);
    m_bounds.SetOrigin(0, 0);
    m_bounds.SetEnd(m_first.m_width - 1, m_first.m_height - 1);
    m_clip.CopyFrom(m_bounds);
}

// FUNCTION: RCRACERS 0x0044c090
void Surface::SetSize(int p_width, int p_height)
{
    m_first.m_width = p_width;
    m_first.m_height = p_height;
    m_bounds.SetOrigin(0, 0);
    m_bounds.SetEnd(m_first.m_width - 1, m_first.m_height - 1);
    m_clip.CopyFrom(m_bounds);
}

// FUNCTION: RCRACERS 0x0044c0d0
void Surface::Clear(int p_color)
{
    unsigned char* row = g_screen.m_first.m_pixels + g_screen.m_first.m_lines[0];
    int height = m_first.m_height;

    while (height-- > 0) {
        memset(row, p_color, m_first.m_width);
        row += g_screen.m_first.m_pitch;
    }
}

// every second pixel of one row, in a checkerboard across rows
inline void StippleRow(unsigned char* p_row, int p_x, int p_y, int p_width, int p_color)
{
    for (int i = 0; i < p_width; i++) {
        if ((i + p_x + p_y) & 1) {
            p_row[i] = p_color;
        }
    }
}

// FUNCTION: RCRACERS 0x0044c140
void Surface::FillRect(const Rect* p_rect, int p_color)
{
    Rect rect = *p_rect;

    if (ClipRect(&rect)) {
        if (m_stipple) {
            int width = rect.right - rect.x + 1;
            int y = rect.y;
            int height = rect.bottom - rect.y + 1;
            unsigned char* row = g_screen.m_first.m_pixels + g_screen.m_first.m_lines[rect.y] + rect.x;

            for (; height > 0; height--, y++) {
                StippleRow(row, rect.x, y, width, p_color);
                row += g_screen.m_first.m_pitch;
            }
        } else {
            unsigned char* row = g_screen.m_first.m_pixels + g_screen.m_first.m_lines[rect.y] + rect.x;
            int width = rect.right - rect.x + 1;
            int height = rect.bottom - rect.y + 1;

            while (height-- > 0) {
                memset(row, p_color, width);
                row += g_screen.m_first.m_pitch;
            }
        }
    }
}

// FUNCTION: RCRACERS 0x0044c260
void Surface::FillBox(int p_x, int p_y, int p_width, int p_height, int p_color)
{
    Rect rect;
    rect.SetOrigin(p_x, p_y);
    rect.SetEnd(p_x + p_width, p_y + p_height);
    FillRect(&rect, p_color);
}

// FUNCTION: RCRACERS 0x0044c2a0
void Surface::FillCircle(int p_x, int p_y, int p_radius, int p_color)
{
    int x = p_radius;
    int y = 0;
    int d = 1 - p_radius;
    int deltaEast = 3;
    int deltaSouthEast = 5 - p_radius * 2;

    while (x >= y) {
        if (d < 0) {
            d += deltaEast;
            deltaSouthEast += 2;
            FillCircleRows(p_x, p_y, x, y, p_color);
        } else {
            d += deltaSouthEast;
            deltaSouthEast += 4;
            FillCircleRows(p_x, p_y, x, y, p_color);
            FillCircleRows(p_x, p_y, y, x, p_color);
            x--;
        }

        deltaEast += 2;
        y++;
    }
}

// FUNCTION: RCRACERS 0x0044c330
void FillCircleRows(int p_x, int p_y, int p_dx, int p_dy, int p_color)
{
    int right = p_x + p_dx;
    int left = p_x - p_dx;

    if (right < 0) {
        right = 0;
    }

    if (left >= g_screen.m_first.m_width) {
        left = g_screen.m_first.m_width - 1;
    }

    if (right >= left) {
        int lower = p_y + p_dy;
        int upper = p_y - p_dy;

        if (lower < g_screen.m_first.m_height && lower >= 0) {
            FillRow(left, right, lower, p_color);
        }

        if (upper != lower && upper < g_screen.m_first.m_height && upper >= 0) {
            FillRow(left, right, upper, p_color);
        }
    }
}

// FUNCTION: RCRACERS 0x0044c410
Point::Point(const Point& p_other)
{
    x = p_other.x;
    y = p_other.y;
}
