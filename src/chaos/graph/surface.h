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

// plain data, so it can be passed by value
struct Size {
    int width;
    int height;
};

struct Bitmap;
struct TexPoint;
struct tagPALETTEENTRY;

// end of a line, z is compared with the depth table
struct LinePoint {
    int x;
    int y;
    int z;
};

// A switch of the renderer. A plain unsigned char does not give the same code: VC6 then reads two
// neighbouring ones with one load.
struct Flag {
    Flag() {}
    operator unsigned char() const { return m_value; }
    Flag& operator=(unsigned char p_value)
    {
        m_value = p_value;
        return *this;
    }

    unsigned char m_value;
};

class Surface : public LineTablePair {
public:
    void Create(int p_width, int p_height, int p_pitch);
    // the screen: full screen through DirectDraw, or a plain buffer if p_fullscreen is 0
    bool Open(unsigned char p_fullscreen, int p_width, int p_height, tagPALETTEENTRY* p_palette);
    void Close();
    void Shutdown(); // 0x44c030, only Close
    bool Lock(); // sets m_first.m_pixels
    void Unlock();
    void Flip();
    static bool Restore();
    static bool IsDirectDraw();
    void SetSize(int p_width, int p_height);
    void Clear(int p_color);
    void FillRect(const Rect* p_rect, int p_color);
    void FillBox(int p_x, int p_y, int p_width, int p_height, int p_color);
    void FillCircle(int p_x, int p_y, int p_radius, int p_color);
    bool ClipRect(Rect* p_rect);
    bool ClipLine(LinePoint* p_from, LinePoint* p_to);
    void DrawLine(const LinePoint& p_from, const LinePoint& p_to, int p_color);

    // the same without depth test
    bool ClipLine(Point* p_from, Point* p_to);
    void DrawLine(const Point& p_from, const Point& p_to, int p_color);
    void DrawLine(int p_x, int p_y, int p_toX, int p_toY, int p_color);
    void DrawFrame(const Rect* p_rect, int p_color);

    // three corners each, p_points may be reordered
    void FillTriangle(LinePoint** p_points, int p_color);
    void DrawTexturedTriangle(LinePoint** p_points, TexPoint** p_uv);
    bool HasTexture();
    void SetTexture(const Bitmap* p_bitmap);

    // blitters for the pixel formats of Bitmap; p_w and p_h cut out a part of it
    void DrawPlain(const Bitmap* p_bitmap, int p_x, int p_y);
    void DrawPlainPart(const Bitmap* p_bitmap, int p_x, int p_y, int p_width, int p_height);
    void DrawRuns(const Bitmap* p_bitmap, int p_x, int p_y);
    void DrawRunsPart(const Bitmap* p_bitmap, int p_x, int p_y, int p_width, int p_height);
    void DrawTinted(const Bitmap* p_bitmap, int p_x, int p_y, int p_depth, int p_width, int p_height);
    void DrawRunsTinted(const Bitmap* p_bitmap, int p_x, int p_y, int p_depth, int p_width, int p_height);
    void DrawMasked(const Bitmap* p_bitmap, const Bitmap* p_mask, int p_x, int p_y);
    void DrawRunsMasked(const Bitmap* p_bitmap, const Bitmap* p_mask, int p_x, int p_y);

    Rect m_clip;             // 0x28
    Rect m_bounds;           // 0x38
    Flag m_stipple;     // 0x48, fill every second pixel only
    Flag m_transparent; // 0x49, texels of colour 0 are skipped
    Flag m_keepDepth;   // 0x4a, depth is tested but not written
};

// The field behind Surface that the tinted blitters read. It is not declared in Surface itself: one more
// member there changes the register allocation of DrawTexturedPolygon (77.77 % drops to 49.51 %).
class TintedSurface : public Surface {
public:
    const unsigned char* m_colorMap; // 0x4c, colour translation
};

// parts of the window buffer that still have to be repainted, not rebuilt yet
struct UpdateList {
    void Clear();
};

// buffer of the window, not rebuilt yet
struct WinBuffer {
    // copy a part of the buffer to the window
    void Show(int p_x, int p_y, int p_width, int p_height, unsigned char p_stretch);

    char m_unk0x00[0x0c];
    unsigned char* m_bits; // 0x0c
    char m_unk0x10[0x08];
    UpdateList* m_updates; // 0x18
};

extern WinBuffer* g_winBuffer;

// the surface the software renderer currently draws into
extern Surface g_screen;

// into g_screen, no clipping
void DrawHorizontalLine(int p_x, int p_y, int p_length, int p_color);
void DrawVerticalLine(int p_x, int p_y, int p_length, unsigned char p_color);

#endif
