#ifndef SURFACE_H
#define SURFACE_H

#include <stddef.h>

struct Point {
    Point() {}
    Point(const Point& p_other);

    int x; // 0x00
    int y; // 0x04
};

// left and top in the base, right and bottom inclusive
struct Rect : public Point {
    int right;  // 0x08
    int bottom; // 0x0c

    void SetOrigin(int p_x, int p_y)
    {
        x = p_x;
        y = p_y;
    }

    void SetEnd(int p_right, int p_bottom)
    {
        right = p_right;
        bottom = p_bottom;
    }

    void CopyFrom(const Rect& p_other)
    {
        x = p_other.x;
        y = p_other.y;
        right = p_other.right;
        bottom = p_other.bottom;
    }
};

// SIZE 0x14
class LineTable {
public:
    LineTable();
    ~LineTable();
    void Create(int p_width, int p_height, int p_pitch);

    unsigned char* m_pixels; // 0x00
    int m_width;             // 0x04
    int m_height;            // 0x08
    int m_pitch;             // 0x0c
    int* m_lines;            // 0x10, offset of each row
};

// front and back table, SIZE 0x28
class LineTablePair {
public:
    LineTablePair();
    ~LineTablePair();

    LineTable m_first;  // 0x00
    LineTable m_second; // 0x14
};

class Surface : public LineTablePair {
public:
    void Create(int p_width, int p_height, int p_pitch);
    void SetSize(int p_width, int p_height);
    void Clear(int p_color);
    void FillRect(const Rect* p_rect, int p_color);
    void FillBox(int p_x, int p_y, int p_width, int p_height, int p_color);
    void FillCircle(int p_x, int p_y, int p_radius, int p_color);
    bool ClipRect(Rect* p_rect);

    Rect m_clip;             // 0x28
    Rect m_bounds;           // 0x38
    unsigned char m_stipple; // 0x48, fill every second pixel only
};

// the surface the software renderer currently draws into
extern LineTable g_screen;

#endif
