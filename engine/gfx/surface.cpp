#include "gfx/surface.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <type_traits>
#include <utility>

namespace funk {
namespace {

// The original computes in 32-bit int and lets depth values wrap (z << 16 overflows for z >= 0x8000). Done in 64
// bits and cut back, so the wrap is defined.
int wrap(std::int64_t v) {
    return static_cast<int>(static_cast<std::uint32_t>(v));
}
int shl16(int v) {
    return wrap(static_cast<std::int64_t>(v) * 65536);
}
int add(int a, int b) {
    return wrap(static_cast<std::int64_t>(a) + b);
}
int sub(int a, int b) {
    return wrap(static_cast<std::int64_t>(a) - b);
}
int mul(int a, int b) {
    return wrap(static_cast<std::int64_t>(a) * b);
}

std::uint16_t depth_of(int z) {
    return static_cast<std::uint16_t>(z >> 16);
}

// IsClockwise, 0x00450e40 (screen coordinates, y down).
bool is_clockwise(const LinePoint& a, const LinePoint& b, const LinePoint& c) {
    const int ux = b.x - a.x;
    const int uy = b.y - a.y;
    const int vx = c.x - a.x;
    const int vy = c.y - a.y;
    return vy * ux > uy * vx;
}

// One side of a polygon, walked line by line (Edge and TexEdge). The textured edges also carry u and v; flat ones
// leave them at 0.
struct Edge {
    int step = 0;  // direction through the corner list
    int lines = 0;
    int index = 0;
    int z = 0;  // 16.16
    int z_step = 0;
    int u = 0;
    int v = 0;
    int u_step = 0;
    int v_step = 0;
    int x = 0;
    int x_step = 0;
    int direction = 0;
    int error = 0;
    int error_step = 0;
    int error_max = 0;
};

// What the walk needs of the polygon: the corners and for a textured one their texture positions (g_polygon,
// g_topCorner, g_bottomCorner and the g_tex* copies).
struct Outline {
    LinePoint** points = nullptr;
    TexPoint** uv = nullptr;  // nullptr for a flat polygon
    unsigned count = 0;
    int top = 0;
    int bottom = 0;
    int shift_u = 0;  // texture size, only used with uv
    int shift_v = 0;
};

// Texture position of a corner as 16.16 in texels.
int texel_u(const Outline& o, int corner) {
    return shl16(o.uv[corner]->u >> (8 - o.shift_u));
}
int texel_v(const Outline& o, int corner) {
    return shl16(o.uv[corner]->v >> (8 - o.shift_v));
}

// NextEdge, 0x00451150, and NextTexEdge, 0x00450b50: starts the next side that has at least one line, beginning at
// corner `index`; false when the bottom corner is reached.
bool next_edge(const Outline& o, Edge& e, int index) {
    while (index != o.bottom) {
        int next = e.step + index;
        if (next >= static_cast<int>(o.count)) {
            next = 0;
        } else if (next < 0) {
            next = static_cast<int>(o.count) - 1;
        }
        const LinePoint& from = *o.points[index];
        const LinePoint& to = *o.points[next];
        e.lines = to.y - from.y;
        if (e.lines != 0) {
            const int lines = shl16(e.lines);
            if (o.uv != nullptr) {
                e.u = texel_u(o, index);
                e.v = texel_v(o, index);
                e.u_step = fixed_div(sub(texel_u(o, next), e.u), lines);
                e.v_step = fixed_div(sub(texel_v(o, next), e.v), lines);
            }
            e.z = shl16(from.z);
            e.z_step = fixed_div(sub(shl16(to.z), e.z), lines);
            e.index = next;
            e.x = from.x;
            int dx = to.x - from.x;
            if (dx < 0) {
                dx = -dx;
                e.error = 1 - e.lines;
                e.direction = -1;
                e.x_step = -(dx / e.lines);
            } else {
                e.direction = 1;
                e.x_step = dx / e.lines;
                e.error = 0;
            }
            e.error_step = dx % e.lines;
            e.error_max = e.lines;
            return true;
        }
        index = next;
    }
    return false;
}

// StepEdge, 0x00451260, and StepTexEdge, 0x00450cf0: one line down; false at the bottom.
bool step_edge(const Outline& o, Edge& e) {
    if (--e.lines == 0) return next_edge(o, e, e.index);
    e.u += e.u_step;
    e.v += e.v_step;
    e.z = add(e.z, e.z_step);
    e.x += e.x_step;
    e.error += e.error_step;
    if (e.error > 0) {
        e.x += e.direction;
        e.error -= e.error_max;
    }
    return true;
}

struct Extent {
    int min_x = 0x7fff;
    int max_x = -0x8000;
    int min_y = 0x7fff;
    int max_y = -0x8000;
};

// The bounding box and the top and bottom corner (the first one of its row), and whether anything of it can reach
// the surface: the test at the start of FillPolygon and DrawTexturedPolygon.
bool measure(Outline& o, int surface_w, int surface_h, Extent& e) {
    for (int i = 0; i < static_cast<int>(o.count); ++i) {
        const LinePoint& p = *o.points[i];
        e.min_x = std::min(e.min_x, p.x);
        e.max_x = std::max(e.max_x, p.x);
        if (e.min_y > p.y) {
            e.min_y = p.y;
            o.top = i;
        }
        if (e.max_y < p.y) {
            e.max_y = p.y;
            o.bottom = i;
        }
    }
    return e.min_y < e.max_y && e.min_x < e.max_x && e.min_x <= surface_w - 1 && e.max_x >= 0 &&
           e.min_y <= surface_h - 1 && e.max_y >= 0;
}

// The float arithmetic of ClipLine. In the executable (0x00452b50, 0x00452cf0) the quotient stays on the x87 stack
// (fild, fidiv, then fild, fmul st,st(1), _ftol): t is never rounded to a float, only to the precision of the FPU,
// and the product is truncated. Done with double, which is the 53-bit mantissa a Windows process runs with
// (assumption: the control word is the default one).
double ratio(int numerator, int denominator) {
    return static_cast<double>(numerator) / static_cast<double>(denominator);
}
int scaled(int span, double t) {
    return static_cast<int>(static_cast<double>(span) * t);
}

// ClipLine for both point types, the z variant also moves z.
template <typename P>
bool clip_line_impl(const Rect& clip, P* from, P* to) {
    constexpr bool kDepth = std::is_same_v<P, LinePoint>;
    if ((from->x > clip.right && to->x > clip.right) || (from->x < clip.x && to->x < clip.x)) return false;
    if ((from->y > clip.bottom && to->y > clip.bottom) || (from->y < clip.y && to->y < clip.y)) return false;

    if (from->x > to->x) std::swap(from, to);
    if (from->x < clip.x) {
        const double t = ratio(clip.x - from->x, to->x - from->x);
        from->x = clip.x;
        from->y += scaled(to->y - from->y, t);
        if constexpr (kDepth) from->z += scaled(to->z - from->z, t);
    }
    if (to->x > clip.right) {
        const double t = ratio(clip.right - from->x, to->x - from->x);
        to->x = clip.right;
        to->y = from->y + scaled(to->y - from->y, t);
        if constexpr (kDepth) to->z = from->z + scaled(to->z - from->z, t);
    }

    if ((from->y > clip.bottom && to->y > clip.bottom) || (from->y < clip.y && to->y < clip.y)) return false;

    if (from->y > to->y) std::swap(from, to);
    if (from->y < clip.y) {
        const double t = ratio(clip.y - from->y, to->y - from->y);
        from->y = clip.y;
        from->x += scaled(to->x - from->x, t);
        if constexpr (kDepth) from->z += scaled(to->z - from->z, t);
    }
    if (to->y > clip.bottom) {
        const double t = ratio(clip.bottom - from->y, to->y - from->y);
        to->y = clip.bottom;
        to->x = from->x + scaled(to->x - from->x, t);
        if constexpr (kDepth) to->z = from->z + scaled(to->z - from->z, t);
    }
    return true;
}

bool is_runs(const IndexedImage& f) {
    return (f.packing & 0xf) == 0xd;
}

bool usable(const IndexedImage& f) {
    return f.width > 0 && f.height > 0 &&
           f.pixels.size() >= static_cast<std::size_t>(f.width) * static_cast<std::size_t>(f.height);
}

// DrawPlain, 0x00451900, and DrawRuns, 0x00451970: the frame at (x, y), colour 0 skipped. The original DrawPlain does
// not clip (the game only uses it inside the screen), DrawRuns clips to the screen; both are clipped here. A run-length
// frame is stippled by (x + y) & 1 when the surface is.
void blit(Surface& s, const IndexedImage& f, int x, int y) {
    const bool stippled = s.stipple && is_runs(f);
    for (int row = 0; row < f.height; ++row) {
        const int dy = y + row;
        if (dy < 0) continue;
        if (dy >= s.height) break;
        const std::uint8_t* source = &f.pixels[static_cast<std::size_t>(row) * f.width];
        for (int col = 0; col < f.width; ++col) {
            const int dx = x + col;
            const std::uint8_t color = source[col];
            if (color == 0 || dx < 0 || dx >= s.width) continue;
            if (stippled && ((dx + dy) & 1) == 0) continue;
            s.at(dx, dy) = color;
        }
    }
}

struct Tint {
    int depth;
    const std::uint8_t* map;
};

// DrawPlainPart 0x00452110, DrawRunsPart 0x00452470, DrawTinted 0x00452280, DrawRunsTinted 0x00452780: the frame
// scaled to w x h by nearest neighbour with 16.16 steps; the steps come from float arithmetic in the original, done
// with double here (see ratio). With `tint` a pixel needs tint->depth <= depth and goes through the colour map.
// In DrawRunsPart and DrawRunsTinted the original reads a stale line buffer (and an unset length) for the first
// visible row when the top of the frame is cut off and rows repeat; the row that belongs there is drawn instead.
void blit_scaled(Surface& s, const IndexedImage& f, int x, int y, int w, int h, const Tint* tint) {
    const bool runs = is_runs(f);
    const bool stippled = s.stipple && runs;
    if (x >= s.width || y >= s.height || x + w <= 0 || y + h <= 0 || w <= 0 || h <= 0) return;
    if (runs && s.width > 0x3ff8) return;  // the run-length versions decode into a line buffer of 0x4000
    const int step_x = static_cast<int>(f.width * 65536.0 / w);
    const int step_y = static_cast<int>(f.height * 65536.0 / h);
    const int right = std::min(x + w, s.width);
    for (int dy = std::max(y, 0); dy < y + h && dy < s.height; ++dy) {
        const int row = static_cast<int>((static_cast<std::int64_t>(dy - y) * step_y) >> 16);
        if (row >= f.height) break;
        const std::uint8_t* source = &f.pixels[static_cast<std::size_t>(row) * f.width];
        for (int dx = std::max(x, 0); dx < right; ++dx) {
            const int col = static_cast<int>((static_cast<std::int64_t>(dx - x) * step_x) >> 16);
            if (col >= f.width) break;
            std::uint8_t color = source[col];
            if (color == 0) continue;
            if (stippled && ((dx + dy) & 1) == 0) continue;
            if (tint != nullptr) {
                if (tint->depth > s.depth_at(dx, dy)) continue;
                if (tint->map != nullptr) color = tint->map[color];
            }
            s.at(dx, dy) = color;
        }
    }
}

}  // namespace

int fixed_div(int a, int b) {
    if (b == 0) return 0;
    return wrap(static_cast<std::int64_t>(a) * 65536 / b);
}

Surface::Surface(int w, int h)
    : width(std::max(w, 0)),
      height(std::max(h, 0)),
      pixels(static_cast<std::size_t>(width) * height, 0),
      depth(static_cast<std::size_t>(width) * height, 0xffff),
      clip_{0, 0, width - 1, height - 1} {}

void Surface::set_clip(const Rect& rect) {
    clip_.x = std::max(rect.x, 0);
    clip_.y = std::max(rect.y, 0);
    clip_.right = std::min(rect.right, width - 1);
    clip_.bottom = std::min(rect.bottom, height - 1);
}

bool Surface::clip_rect(Rect& rect) const {
    rect.x = std::max(rect.x, clip_.x);
    rect.y = std::max(rect.y, clip_.y);
    rect.right = std::min(rect.right, clip_.right);
    rect.bottom = std::min(rect.bottom, clip_.bottom);
    return rect.right - rect.x > 0 && rect.bottom - rect.y > 0;
}

bool Surface::clip_line(Point* from, Point* to) const {
    return clip_line_impl(clip_, from, to);
}
bool Surface::clip_line(LinePoint* from, LinePoint* to) const {
    return clip_line_impl(clip_, from, to);
}

void Surface::fill_triangle(LinePoint* p[3], int color) {
    fill_polygon(p, 3, stipple ? 3 : 1, color);
}

void Surface::fill_polygon(LinePoint** points, unsigned count, int mode, int color) {
    if (count < 3 || count > 6) return;
    if (count == 3 && !is_clockwise(*points[0], *points[1], *points[2])) std::swap(points[0], points[2]);

    Outline outline;
    outline.points = points;
    outline.count = count;
    Extent extent;
    if (!measure(outline, width, height, extent)) return;

    Edge left;
    Edge right;
    left.step = -1;
    right.step = 1;
    next_edge(outline, left, outline.top);
    next_edge(outline, right, outline.top);

    const auto pixel_color = static_cast<std::uint8_t>(color);
    for (int y = extent.min_y; y <= height - 1; ++y) {
        const int last = right.x;
        if (left.x > last) break;
        if (y >= 0) {
            int x = left.x;
            int span = last - x + 1;
            if (last > 0 && x <= width - 1 && span > 0) {
                const int z_step = sub(right.z, left.z) / span;
                int z = add(left.z, z_step >> 1);
                if (last > width - 1) span -= last - (width - 1);
                if (x < 0) {
                    const int skip = -x;
                    z = add(z, mul(z_step, skip));
                    span -= skip;
                    x = 0;
                }
                if (span > 0) {
                    switch (mode) {
                        case 3:
                            for (int i = 0; i < span; ++i) {
                                if (depth_of(z) <= depth_at(x + i, y) && stipple_bit(x + i, y))
                                    at(x + i, y) = pixel_color;
                                z = add(z, z_step);
                            }
                            break;
                        case 1:
                            for (int i = 0; i < span; ++i) {
                                const std::uint16_t value = depth_of(z);
                                if (value <= depth_at(x + i, y)) {
                                    at(x + i, y) = pixel_color;
                                    depth_at(x + i, y) = value;
                                }
                                z = add(z, z_step);
                            }
                            break;
                        case 0:
                            std::memset(&at(x, y), pixel_color, static_cast<std::size_t>(span));
                            break;
                        default:
                            break;
                    }
                }
            }
        }
        if (!step_edge(outline, left) || !step_edge(outline, right)) return;
    }
}

void Surface::set_texture(const IndexedImage* frame) {
    texture_ = frame;
    if (frame == nullptr) return;
    int shift_u = 8;
    while (shift_u > 0 && frame->width != (1 << shift_u)) --shift_u;
    int shift_v = 8;
    while (shift_v > 0 && frame->height != (1 << shift_v)) --shift_v;
    texture_shift_u_ = shift_u;
    texture_shift_v_ = shift_v;
    texture_mask_ = (1u << shift_u) - 1;
}

void Surface::draw_textured_triangle(LinePoint* p[3], TexPoint* uv[3]) {
    if (texture_ == nullptr) return;
    if (!is_clockwise(*p[0], *p[1], *p[2])) {
        std::swap(p[0], p[2]);
        std::swap(uv[0], uv[2]);
    }
    draw_textured_polygon(p, uv, 3);
}

// DrawTexturedPolygon, 0x00450520. Two paths in the original, both kept: a fast one for textures 128 wide on a
// polygon that is completely on the surface (no transparency, stipple or keep_depth), and the general one. They do
// not always agree: the fast one ends a polygon at the first row of negative width (the general one at width 0 or
// less) and draws a pixel in column 0 where the general one skips it (`right > 0`).
void Surface::draw_textured_polygon(LinePoint** points, TexPoint** uv, unsigned count) {
    if (count < 3 || count > 6) return;
    Outline outline;
    outline.points = points;
    outline.uv = uv;
    outline.count = count;
    outline.shift_u = texture_shift_u_;
    outline.shift_v = texture_shift_v_;
    Extent extent;
    if (!measure(outline, width, height, extent)) return;

    Edge left;
    Edge right;
    left.step = -1;
    right.step = 1;
    next_edge(outline, left, outline.top);
    next_edge(outline, right, outline.top);

    const bool fast = !transparent && !stipple && !keep_depth && texture_shift_u_ == 7 && extent.min_x >= 0 &&
                      extent.max_x <= width - 1 && extent.min_y >= 0 && extent.max_y <= height - 1;
    const std::uint8_t* texels = texture_->pixels.data();
    const std::size_t texel_count = texture_->pixels.size();
    const unsigned mask = texture_mask_;
    const int shift = 16 - texture_shift_u_;
    // texture[((u >> 16) & mask) + ((v >> shift) & ~mask)]; a position outside of the texture is skipped
    const auto fetch = [&](int u, int v, std::uint8_t& color) {
        const unsigned i = (static_cast<unsigned>(u >> 16) & mask) + (static_cast<unsigned>(v >> shift) & ~mask);
        if (i >= texel_count) return false;
        color = texels[i];
        return true;
    };

    for (int y = extent.min_y; y <= height - 1; ++y) {
        int x = left.x;
        int span = right.x - x + 1;
        if (fast ? span < 0 : x > right.x) break;
        const bool visible = fast ? span > 0 : (y >= 0 && right.x > 0 && x <= width - 1 && span > 0);
        if (visible) {
            const int u_step = (right.u - left.u) / span;
            const int v_step = (right.v - left.v) / span;
            const int z_step = sub(right.z, left.z) / span;
            int u = left.u + (u_step >> 1);
            int v = left.v + (v_step >> 1);
            int z = add(left.z, z_step >> 1);
            if (right.x > width - 1) span -= right.x - (width - 1);
            if (x < 0) {
                const int skip = -x;
                z = add(z, mul(z_step, skip));
                span -= skip;
                v += v_step * skip;
                u += u_step * skip;
                x = 0;
            }
            std::uint8_t color = 0;
            if (span > 0 && keep_depth) {
                for (int i = 0; i < span; ++i) {
                    if (fetch(u, v, color) && (!transparent || color) && (!stipple || stipple_bit(x + i, y)))
                        at(x + i, y) = color;
                    u += u_step;
                    v += v_step;
                }
            } else if (span > 0 && !transparent && !stipple) {
                for (int i = 0; i < span; ++i) {
                    const std::uint16_t value = depth_of(z);
                    if (value <= depth_at(x + i, y) && fetch(u, v, color)) {
                        at(x + i, y) = color;
                        depth_at(x + i, y) = value;
                    }
                    u += u_step;
                    v += v_step;
                    z = add(z, z_step);
                }
            } else if (span > 0) {
                for (int i = 0; i < span; ++i) {
                    const std::uint16_t value = depth_of(z);
                    if (value <= depth_at(x + i, y) && fetch(u, v, color) && (!transparent || color) &&
                        (!stipple || stipple_bit(x + i, y))) {
                        at(x + i, y) = color;
                        depth_at(x + i, y) = value;
                    }
                    u += u_step;
                    v += v_step;
                    z = add(z, z_step);
                }
            }
        }
        if (!step_edge(outline, left) || !step_edge(outline, right)) return;
    }
}

void Surface::draw_line(const LinePoint& p_from, const LinePoint& p_to, int color) {
    LinePoint from = p_from;
    LinePoint to = p_to;
    if (p_from.x > p_to.x) std::swap(from, to);
    if (!clip_line(&from, &to)) return;

    int dx = (to.x - from.x) * 2;
    int dy = (to.y - from.y) * 2;
    int step_y = 1;
    if (dy < 0) {
        dy = -dy;
        step_y = -1;
    }
    if (dx == dy) return;  // the original returns here: a line at exactly 45 degrees is not drawn

    const auto pixel_color = static_cast<std::uint8_t>(color);
    int x = from.x;
    int y = from.y;
    int z = shl16(from.z);
    int error = 0;
    // One pixel: tested against the depth table, and written there unless keep_depth is set.
    const auto plot = [&]() {
        if (x < 0 || x >= width || y < 0 || y >= height) return;
        const std::uint16_t value = depth_of(z);
        if (value <= depth_at(x, y)) {
            at(x, y) = pixel_color;
            if (!keep_depth) depth_at(x, y) = value;
        }
    };
    if (dx < dy) {
        int length = dy / 2;
        const int z_step = shl16(to.z - from.z) / length;
        error = -length;
        while (length-- >= 0) {
            plot();
            z = add(z, z_step);
            y += step_y;
            error += dx;
            if (error >= 0) {
                ++x;
                error -= dy;
            }
        }
    } else {
        int length = dx / 2;
        const int z_step = shl16(to.z - from.z) / length;
        error = -length;
        while (length-- >= 0) {
            plot();
            z = add(z, z_step);
            ++x;
            error += dy;
            if (error >= 0) {
                y += step_y;
                error -= dx;
            }
        }
    }
}

void Surface::draw_line(int x0, int y0, int x1, int y1, int color) {
    Point from{x0, y0};
    Point to{x1, y1};
    if (x0 > x1) std::swap(from, to);
    if (!clip_line(&from, &to)) return;

    const int dx = (to.x - from.x) * 2;
    const int dy = std::abs(to.y - from.y) * 2;
    const int step_y = from.y >= to.y ? -1 : 1;
    const auto pixel_color = static_cast<std::uint8_t>(color);
    int x = from.x;
    int y = from.y;
    const auto plot = [&]() {
        if (x >= 0 && x < width && y >= 0 && y < height) at(x, y) = pixel_color;
    };
    if (dx <= dy) {
        int length = dy / 2;
        int error = -length;
        while (length-- >= 0) {
            plot();
            y += step_y;
            error += dx;
            if (error >= 0) {
                ++x;
                error -= dy;
            }
        }
    } else {
        int length = dx / 2;
        int error = -length;
        while (length-- >= 0) {
            plot();
            ++x;
            error += dy;
            if (error >= 0) {
                y += step_y;
                error -= dx;
            }
        }
    }
}

void Surface::draw(const IndexedImage& frame, int x, int y) {
    if (!usable(frame)) return;
    Rect box{x, y, x + frame.width, y + frame.height};
    if (!clip_rect(box)) return;
    blit(*this, frame, x, y);
}

void Surface::draw_scaled(const IndexedImage& frame, int x, int y, int w, int h) {
    if (!usable(frame)) return;
    Rect box{x, y, x + w, y + h};
    if (!clip_rect(box)) return;
    blit_scaled(*this, frame, x, y, w, h, nullptr);
}

void Surface::draw_tinted(const IndexedImage& frame, int x, int y, int w, int h, int depth_value,
                          const std::uint8_t* colour_map) {
    if (!usable(frame)) return;
    Rect box{x, y, x + w, y + h};
    if (!clip_rect(box)) return;
    const Tint tint{depth_value, colour_map};
    blit_scaled(*this, frame, x, y, w, h, &tint);
}

// DrawMasked, 0x00451cd0, and DrawRunsMasked, 0x00451db0. A mask value belongs to every pixel that is not colour 0,
// also to those that are cut off by the surface (the original steps over the cut-off rows and columns the same way).
void Surface::draw_masked(const IndexedImage& frame, const DepthFrame& mask, int x, int y) {
    if (!usable(frame)) return;
    Rect box{x, y, x + frame.width, y + frame.height};
    if (!clip_rect(box)) return;
    std::size_t next = 0;
    for (int row = 0; row < frame.height; ++row) {
        const int dy = y + row;
        if (dy >= height) break;
        const std::uint8_t* source = &frame.pixels[static_cast<std::size_t>(row) * frame.width];
        for (int col = 0; col < frame.width; ++col) {
            const std::uint8_t color = source[col];
            if (color == 0) continue;
            if (next >= mask.depths.size()) return;
            const std::uint16_t limit = mask.depths[next++];
            const int dx = x + col;
            if (dy < 0 || dx < 0 || dx >= width) continue;
            if (depth_at(dx, dy) >= limit) at(dx, dy) = color;
        }
    }
}

}  // namespace funk
