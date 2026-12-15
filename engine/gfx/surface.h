#pragma once
// The software rasterizer of the game (Surface, src/chaos/graph): an 8-bit picture with a 16-bit depth table of the
// same size. Triangles (flat or textured), lines and sprites, integer for integer the same as the original: the same
// pixels get the same colours and the same depth values. The original keeps part of its state in globals
// (g_texture*, g_tex*, g_polygon, the edges); here it lives in the surface and in the call.
//
// Things the original does that look like mistakes and are kept, because the game's pictures depend on them:
//  - a polygon never draws its bottom row, and a pixel in column 0 at the end of a row is skipped (`right > 0`),
//  - the depth-tested line draws nothing when it is exactly diagonal (dx == dy), the plain one does,
//  - Bitmap::Draw first clips the sprite's box with ClipRect, which leaves nothing of a box that touches the clip
//    rectangle with its last column only,
//  - stippled textures and polygons use the parity of the pixel address (see stipple_phase), stippled sprites the
//    parity of x + y.
// Where the original reads or writes outside of its buffers (unclipped DrawPlain and DrawMasked, a texture
// coordinate outside of the texture, a stale line buffer in DrawRunsPart) the port clips or skips instead.
//
// Frames are the decoded ones of data/bitmap.h and data/depth.h; the run-length unpacking of the blitters is done
// there, so DrawPlain and DrawRuns (and their Part, Tinted and Masked variants) share one routine each.
#include <cstdint>
#include <vector>

#include "data/bitmap.h"
#include "data/depth.h"

namespace funk {

struct Point {
    int x = 0;
    int y = 0;
};

// left and top in the base, right and bottom inclusive (Rect, src/chaos/graph/surface.h)
struct Rect {
    int x = 0;
    int y = 0;
    int right = 0;
    int bottom = 0;
};

// Size of a scaled sprite (Size).
struct Size {
    int width = 0;
    int height = 0;
};

// The end of a line or the corner of a polygon: x, y in pixels, z as the depth table stores it (16 bit; the
// original's LinePoint).
struct LinePoint {
    int x = 0;
    int y = 0;
    int z = 0;
};

// Position in the texture in 1/256 of its size (0 to 255 at the corners, TexPoint).
struct TexPoint {
    int u = 0;
    int v = 0;
};

// Division of 16.16 numbers: (a << 16) / b, truncated towards zero. FixedDiv, 0x00454040. The original raises a
// divide error when the result does not fit 32 bits; here it wraps (and b == 0 gives 0).
int fixed_div(int a, int b);

class Surface {
public:
    // The pixels start at colour 0, the depth at 0xffff (what the game fills in when a track has no depth file).
    // pitch is the width. Surface::Create, 0x0044c040.
    Surface(int w, int h);

    int width;
    int height;
    std::vector<std::uint8_t> pixels;  // rows top to bottom, width * height
    std::vector<std::uint16_t> depth;  // the same, 16 bit per pixel

    bool stipple = false;      // m_stipple: every second pixel only
    bool transparent = false;  // m_transparent: texels of colour 0 are skipped
    bool keep_depth =
        false;  // m_keepDepth: lines are tested but the depth is not written; textures are neither tested nor written
    // The original stipples polygons and textures with ((y + (int)pixel) & 1), the low bit of the pixel's address.
    // With an even pitch (the game's 640, 800, ...) that is (x + y + phase) & 1, where phase is the low bit of the
    // buffer's base address (0 or 1): a chess board, which half is drawn depends on where the original's buffer
    // happened to start. An odd width is treated as if it were even.
    int stipple_phase = 0;

    std::uint8_t& at(int x, int y) { return pixels[index(x, y)]; }
    std::uint8_t at(int x, int y) const { return pixels[index(x, y)]; }
    std::uint16_t& depth_at(int x, int y) { return depth[index(x, y)]; }
    std::uint16_t depth_at(int x, int y) const { return depth[index(x, y)]; }

    // m_bounds, the whole surface, and m_clip, the rectangle ClipRect, ClipLine and Bitmap::Draw's first test use.
    // The drawing itself is always limited to the surface, as in the original.
    Rect bounds() const { return {0, 0, width - 1, height - 1}; }
    const Rect& clip() const { return clip_; }
    // Intersects with the bounds; Surface::Create and SetSize set it back to the bounds.
    void set_clip(const Rect& rect);

    // ClipRect, 0x00452ae0: cuts the rectangle down to the clip rectangle; true if something is left (the right
    // and bottom are then at least one more than left and top).
    bool clip_rect(Rect& rect) const;
    // ClipLine, 0x00452b50 (and 0x00452cf0 with z): cuts a line down to the clip rectangle, the ends may be moved
    // and swapped in y; false if nothing is left. Coordinates are cut with floating point arithmetic like the original
    // (no rounding of the ratio to float).
    bool clip_line(Point* from, Point* to) const;
    bool clip_line(LinePoint* from, LinePoint* to) const;

    // Surface::FillTriangle, 0x004512c0: three corners, depth tested (and stippled when `stipple`). `p` is
    // reordered (p[0] and p[2] swap) when the corners are not clockwise, as in the original. keep_depth is not used.
    void fill_triangle(LinePoint* p[3], int color);
    // FillPolygon, 0x00450e80, 3 to 6 corners. Mode 0 flat, 1 depth tested, 3 depth tested and stippled (the depth
    // is only written in mode 1); other modes draw nothing. Three corners are reordered like in fill_triangle.
    void fill_polygon(LinePoint** points, unsigned count, int mode, int color);

    // Surface::SetTexture, 0x00450d70: the frame is not copied and must stay alive while it is the texture; nullptr
    // takes the texture away. The width and height should be 1, 2, 4 ... 256 (anything else behaves as 1).
    void set_texture(const IndexedImage* frame);
    // Surface::HasTexture, 0x00450d60.
    bool has_texture() const { return texture_ != nullptr; }
    // Surface::DrawTexturedTriangle, 0x004504c0: depth tested; with `transparent` colour 0 is skipped, with
    // `stipple` every second pixel; with keep_depth the depth is neither tested nor written. Without a texture
    // nothing happens. `p` and `uv` are reordered together when the corners are not clockwise.
    void draw_textured_triangle(LinePoint* p[3], TexPoint* uv[3]);

    // DrawLine with depth, 0x0044f3e0: z is interpolated from `from.z` to `to.z`. With keep_depth the pixel is
    // tested against the depth table but the table is not written. An exactly diagonal line is not drawn.
    void draw_line(const LinePoint& from, const LinePoint& to, int color);
    // DrawLine, 0x0044f190 and 0x0044f290: without depth.
    void draw_line(int x0, int y0, int x1, int y1, int color);

    // Bitmap::Draw (0x0044e9b0) without a size: colour 0 is transparent. Run-length frames (packing & 0xf == 0xd)
    // are stippled by (x + y) & 1 when `stipple` is set, plain ones never.
    void draw(const IndexedImage& frame, int x, int y);
    // Bitmap::Draw with a size: the frame scaled to w x h by nearest neighbour (DrawPlainPart, DrawRunsPart).
    void draw_scaled(const IndexedImage& frame, int x, int y, int w, int h);
    // Bitmap::DrawMasked, 0x0044edc0: a pixel is drawn where depth >= its value of the mask; the mask holds one
    // value per pixel that is not colour 0 of the frame, in drawing order. The depth table is not written. A pixel
    // the mask has no value for is not drawn.
    void draw_masked(const IndexedImage& frame, const DepthFrame& mask, int x, int y);
    // Bitmap::DrawTinted, 0x0044ebf0: scaled to w x h, pixels pass colour_map (256 entries) and are drawn where
    // `depth_value` <= depth; the depth table is not written. A null colour_map leaves the colours as they are.
    // Run-length frames honour `stipple` like draw_scaled.
    void draw_tinted(const IndexedImage& frame, int x, int y, int w, int h, int depth_value,
                     const std::uint8_t* colour_map);

private:
    std::size_t index(int x, int y) const {
        return static_cast<std::size_t>(y) * static_cast<std::size_t>(width) + static_cast<std::size_t>(x);
    }
    bool stipple_bit(int x, int y) const { return ((x + y + stipple_phase) & 1) != 0; }
    void draw_textured_polygon(LinePoint** points, TexPoint** uv, unsigned count);

    Rect clip_;
    const IndexedImage* texture_ = nullptr;  // g_texture and g_texturePixels
    int texture_shift_u_ = 0;                // g_textureShiftU: log2 of the width
    int texture_shift_v_ = 0;                // g_textureShiftV
    unsigned texture_mask_ = 0;              // g_textureMask: width - 1
};

}  // namespace funk
