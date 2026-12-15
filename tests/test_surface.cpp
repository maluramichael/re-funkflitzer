// The software rasterizer (Surface): triangles, textures, lines and sprites. The small cases are worked out by hand
// from the routines of the original (src/chaos/graph/polygon.cpp, texture.cpp, line.cpp, blit.cpp).
#include <algorithm>
#include <cstdio>
#include <functional>
#include <numeric>
#include <string>
#include <vector>

#include "data/bitmap.h"
#include "data/depth.h"
#include "data/resblock.h"
#include "gfx/surface.h"
#include "re/test.h"

using funk::LinePoint;
using funk::Surface;
using funk::TexPoint;
using re::test::check;

namespace {

// '.' for colour 0, the digit for 1 to 9, '#' for the rest; rows joined by '/'.
std::string art(const Surface& s, int w, int h, int x0 = 0, int y0 = 0) {
    std::string out;
    for (int y = y0; y < y0 + h; ++y) {
        if (y != y0) out += '/';
        for (int x = x0; x < x0 + w; ++x) {
            const int c = s.at(x, y);
            out += c == 0 ? '.' : c <= 9 ? static_cast<char>('0' + c) : '#';
        }
    }
    return out;
}

std::string depths(const Surface& s, int y, int x0, int count) {
    std::string out;
    for (int x = x0; x < x0 + count; ++x) out += (x == x0 ? "" : " ") + std::to_string(s.depth_at(x, y));
    return out;
}

void fill_depth(Surface& s, int value) {
    std::fill(s.depth.begin(), s.depth.end(), static_cast<std::uint16_t>(value));
}
void fill_pixels(Surface& s, int value) {
    std::fill(s.pixels.begin(), s.pixels.end(), static_cast<std::uint8_t>(value));
}

funk::IndexedImage frame(int w, int h, std::vector<std::uint8_t> pixels, int packing = 0) {
    funk::IndexedImage image;
    image.width = w;
    image.height = h;
    image.packing = packing;
    image.pixels = std::move(pixels);
    return image;
}

void triangle(Surface& s, LinePoint a, LinePoint b, LinePoint c, int color) {
    LinePoint* p[3] = {&a, &b, &c};
    s.fill_triangle(p, color);
}

void textured(Surface& s, LinePoint a, LinePoint b, LinePoint c, TexPoint ta, TexPoint tb, TexPoint tc) {
    LinePoint* p[3] = {&a, &b, &c};
    TexPoint* uv[3] = {&ta, &tb, &tc};
    s.draw_textured_triangle(p, uv);
}

bool same_window(const Surface& big, const Surface& small, int wx, int wy) {
    for (int y = 0; y < small.height; ++y) {
        for (int x = 0; x < small.width; ++x) {
            if (big.at(wx + x, wy + y) != small.at(x, y) || big.depth_at(wx + x, wy + y) != small.depth_at(x, y))
                return false;
        }
    }
    return true;
}

// A texture of w x h (powers of two) with the colours 1 to 15.
funk::IndexedImage pattern_texture(int w, int h) {
    std::vector<std::uint8_t> pixels(static_cast<std::size_t>(w) * h);
    for (std::size_t i = 0; i < pixels.size(); ++i) pixels[i] = static_cast<std::uint8_t>(i % 15 + 1);
    return frame(w, h, pixels);
}

}  // namespace

RE_TEST(surface_starts_empty_with_far_depth) {
    Surface s(5, 3);
    check(s.pixels.size() == 15 && s.depth.size() == 15, "one pixel and one depth per position");
    check(std::all_of(s.pixels.begin(), s.pixels.end(), [](std::uint8_t c) { return c == 0; }), "colour 0");
    check(std::all_of(s.depth.begin(), s.depth.end(), [](std::uint16_t d) { return d == 0xffff; }), "depth 0xffff");
    check(!s.has_texture(), "no texture");
}

// A(0,0) B(4,0) C(0,4), all at depth 100. The left edge is the column 0, the right edge goes from B down to C one
// column per row; the bottom row (y = 4) is not drawn.
RE_TEST(surface_flat_triangle_pixels_and_depth) {
    Surface s(8, 8);
    triangle(s, {0, 0, 100}, {4, 0, 100}, {0, 4, 100}, 1);
    check(art(s, 8, 8) == "11111.../1111..../111...../11....../......../......../......../........", art(s, 8, 8));
    check(depths(s, 0, 0, 6) == "100 100 100 100 100 65535", depths(s, 0, 0, 6));
    check(depths(s, 3, 0, 3) == "100 100 65535", depths(s, 3, 0, 3));
    check(s.depth_at(0, 4) == 0xffff, "the bottom row keeps its depth");
}

// The depth runs from 0 at A and C to 40 at B. Row 0 spans 5 pixels: step 40/5 = 8 per pixel, start 4 (half a step),
// so 4 12 20 28 36. Row 1 spans 4 pixels from 0 to 30 (7.5 per pixel), row 2 spans 3 from 0 to 20, row 3 spans 2 from
// 0 to 10.
RE_TEST(surface_triangle_interpolates_depth) {
    Surface s(8, 8);
    triangle(s, {0, 0, 0}, {4, 0, 40}, {0, 4, 0}, 1);
    check(depths(s, 0, 0, 6) == "4 12 20 28 36 65535", depths(s, 0, 0, 6));
    check(depths(s, 1, 0, 5) == "3 11 18 26 65535", depths(s, 1, 0, 5));
    check(depths(s, 2, 0, 4) == "3 9 16 65535", depths(s, 2, 0, 4));
    check(depths(s, 3, 0, 3) == "2 7 65535", depths(s, 3, 0, 3));
}

RE_TEST(surface_triangle_depth_test) {
    Surface s(8, 8);
    // the nearer one first: the farther one only shows where the nearer has not been
    triangle(s, {0, 0, 10}, {4, 0, 10}, {0, 4, 10}, 1);
    triangle(s, {0, 0, 20}, {6, 0, 20}, {0, 6, 20}, 2);
    check(art(s, 8, 8) == "1111122./111122../11122.../1122..../222...../22....../......../........", art(s, 8, 8));
    // the same depth passes (value <= depth)
    triangle(s, {0, 0, 10}, {4, 0, 10}, {0, 4, 10}, 3);
    check(s.at(0, 0) == 3 && s.at(2, 1) == 3 && s.at(5, 0) == 2, "equal depth is drawn");
    // the farther one first: the nearer one overwrites it
    Surface t(8, 8);
    triangle(t, {0, 0, 20}, {6, 0, 20}, {0, 6, 20}, 2);
    triangle(t, {0, 0, 10}, {4, 0, 10}, {0, 4, 10}, 1);
    check(art(t, 8, 8) == "1111122./111122../11122.../1122..../222...../22....../......../........", art(t, 8, 8));
    check(t.depth_at(0, 0) == 10 && t.depth_at(5, 0) == 20, "the depth follows");
}

// Corners that are not clockwise are reordered: p[0] and p[2] swap, as in the original, and the picture is the same.
RE_TEST(surface_triangle_reorders_counterclockwise_corners) {
    LinePoint a{0, 0, 100};
    LinePoint b{4, 0, 100};
    LinePoint c{0, 4, 100};
    Surface s(8, 8);
    LinePoint* p[3] = {&a, &c, &b};
    s.fill_triangle(p, 1);
    check(p[0] == &b && p[1] == &c && p[2] == &a, "p[0] and p[2] swapped");
    check(art(s, 8, 8) == "11111.../1111..../111...../11....../......../......../......../........", art(s, 8, 8));
    LinePoint* q[3] = {&a, &b, &c};
    s.fill_triangle(q, 1);
    check(q[0] == &a && q[2] == &c, "clockwise corners stay");
}

RE_TEST(surface_stippled_triangle) {
    Surface s(8, 8);
    s.stipple = true;
    triangle(s, {0, 0, 100}, {4, 0, 100}, {0, 4, 100}, 1);
    check(art(s, 8, 8) == ".1.1..../1.1...../.1....../1......./......../......../......../........", art(s, 8, 8));
    check(std::all_of(s.depth.begin(), s.depth.end(), [](std::uint16_t d) { return d == 0xffff; }),
          "the stippled mode does not write the depth");
    // the other half of the chess board, for a buffer that starts at an odd address
    Surface t(8, 8);
    t.stipple = true;
    t.stipple_phase = 1;
    triangle(t, {0, 0, 100}, {4, 0, 100}, {0, 4, 100}, 1);
    check(art(t, 8, 8) == "1.1.1.../.1.1..../1.1...../.1....../......../......../......../........", art(t, 8, 8));
    // and it is depth tested
    Surface u(8, 8);
    u.stipple = true;
    fill_depth(u, 50);
    triangle(u, {0, 0, 100}, {4, 0, 100}, {0, 4, 100}, 1);
    check(art(u, 8, 8) == "......../......../......../......../......../......../......../........",
          "behind the depth");
}

RE_TEST(surface_polygon_modes) {
    // mode 0 is flat: no depth test, no depth write
    Surface s(8, 8);
    fill_depth(s, 0);
    LinePoint a{0, 0, 100};
    LinePoint b{4, 0, 100};
    LinePoint c{0, 4, 100};
    LinePoint* p[3] = {&a, &b, &c};
    s.fill_polygon(p, 3, 0, 1);
    check(art(s, 8, 8) == "11111.../1111..../111...../11....../......../......../......../........", "flat");
    check(s.depth_at(0, 0) == 0, "flat leaves the depth");
    Surface t(8, 8);
    fill_depth(t, 0);
    t.fill_polygon(p, 3, 1, 1);
    check(art(t, 4, 1) == "....", "mode 1 is tested");
    t.fill_polygon(p, 3, 2, 1);
    check(art(t, 4, 1) == "....", "mode 2 draws nothing");
    // a square of four corners (bottom row not drawn)
    LinePoint q0{1, 1, 0};
    LinePoint q1{5, 1, 0};
    LinePoint q2{5, 4, 0};
    LinePoint q3{1, 4, 0};
    LinePoint* quad[4] = {&q0, &q1, &q2, &q3};
    Surface u(8, 8);
    u.fill_polygon(quad, 4, 1, 2);
    check(art(u, 8, 6) == "......../.22222../.22222../.22222../......../........", art(u, 8, 6));
    // fewer than 3 or more than 6 corners are refused
    Surface v(8, 8);
    v.fill_polygon(quad, 2, 1, 2);
    v.fill_polygon(quad, 7, 1, 2);
    check(art(v, 8, 1) == "........", "refused");
}

RE_TEST(surface_triangle_clipped_on_all_sides) {
    Surface s(8, 8);
    triangle(s, {-10, -10, 5}, {30, -10, 5}, {-10, 30, 5}, 1);
    check(std::all_of(s.pixels.begin(), s.pixels.end(), [](std::uint8_t c) { return c == 1; }), "covers all 64");
    check(std::all_of(s.depth.begin(), s.depth.end(), [](std::uint16_t d) { return d == 5; }), "depth 5");
    // a triangle that is completely outside draws nothing (and does not walk the edges)
    Surface t(8, 8);
    triangle(t, {-10, 2, 5}, {-4, 2, 5}, {-10, 6, 5}, 1);
    triangle(t, {10, 2, 5}, {14, 2, 5}, {10, 6, 5}, 1);
    triangle(t, {2, -8, 5}, {6, -8, 5}, {2, -2, 5}, 1);
    triangle(t, {2, 9, 5}, {6, 9, 5}, {2, 15, 5}, 1);
    check(std::all_of(t.pixels.begin(), t.pixels.end(), [](std::uint8_t c) { return c == 0; }), "outside");
    // clipping only cuts: what is left is what a larger surface shows at the same place (depth interpolation
    // included), for windows that cut the triangle at the left, right, top and bottom
    const int offset[5][2] = {{36, 30}, {28, 20}, {34, 30}, {24, 30}, {33, 34}};
    Surface big(70, 70);
    triangle(big, {30, 25, 500}, {50, 28, 900}, {34, 48, 700}, 7);
    for (const auto& w : offset) {
        Surface small(12, 12);
        triangle(small, {30 - w[0], 25 - w[1], 500}, {50 - w[0], 28 - w[1], 900}, {34 - w[0], 48 - w[1], 700}, 7);
        check(same_window(big, small, w[0], w[1]),
              "window " + std::to_string(w[0]) + "," + std::to_string(w[1]) + " equals the larger surface");
        check(std::count(small.pixels.begin(), small.pixels.end(), std::uint8_t{7}) > 20, "something was drawn");
    }
}

// 4 x 4 texture with 1 2 3 4 in its first row. A(0,0) B(8,0) C(0,8), texture corners (0,0) (255,0) (0,255): u runs
// from 0 to 3.0 (255 >> 6 = 3) along row 0. 9 pixels: step 196608 / 9 = 21845, start 10922, so the texel columns
// (u >> 16) are 0 0 0 1 1 1 2 2 2.
RE_TEST(surface_textured_triangle_samples_the_texture) {
    std::vector<std::uint8_t> texels(16, 8);
    for (int i = 0; i < 4; ++i) texels[static_cast<std::size_t>(i)] = static_cast<std::uint8_t>(i + 1);
    const auto texture = frame(4, 4, texels);
    Surface s(12, 12);
    check(!s.has_texture(), "none yet");
    textured(s, {0, 0, 0}, {8, 0, 0}, {0, 8, 0}, {0, 0}, {255, 0}, {0, 255});
    check(art(s, 12, 1) == "............", "without a texture nothing is drawn");
    s.set_texture(&texture);
    check(s.has_texture(), "texture set");
    textured(s, {0, 0, 0}, {8, 0, 0}, {0, 8, 0}, {0, 0}, {255, 0}, {0, 255});
    check(art(s, 12, 1) == "111222333...", art(s, 12, 1));
    check(s.depth_at(4, 0) == 0 && s.depth_at(9, 0) == 0xffff, "the depth is written");
    s.set_texture(nullptr);
    check(!s.has_texture(), "texture removed");
}

RE_TEST(surface_textured_triangle_flags) {
    std::vector<std::uint8_t> texels(16, 8);
    for (int i = 0; i < 4; ++i) texels[static_cast<std::size_t>(i)] = static_cast<std::uint8_t>(i == 0 ? 0 : i + 1);
    const auto texture = frame(4, 4, texels);  // first row: 0 2 3 4
    const auto draw = [&](bool transparent, bool stipple, bool keep_depth, int z, std::uint16_t depth) {
        Surface s(12, 12);
        s.set_texture(&texture);
        fill_pixels(s, 9);
        fill_depth(s, depth);
        s.transparent = transparent;
        s.stipple = stipple;
        s.keep_depth = keep_depth;
        textured(s, {0, 0, z}, {8, 0, z}, {0, 8, z}, {0, 0}, {255, 0}, {0, 255});
        return s;
    };
    check(art(draw(false, false, false, 0, 0xffff), 12, 1) == "...222333999", "colour 0 is a colour: it writes 0");
    check(art(draw(true, false, false, 0, 0xffff), 12, 1) == "999222333999", "transparent skips colour 0");
    check(art(draw(true, true, false, 0, 0xffff), 12, 1) == "999292939999", "transparent and stippled");
    check(art(draw(false, true, false, 0, 0xffff), 12, 1) == "9.9292939999", "stippled");
    // depth test: behind the table nothing is drawn
    check(art(draw(true, false, false, 5, 3), 12, 1) == "999999999999", "depth tested");
    // keep_depth: no test, no write
    const Surface kept = draw(true, false, true, 5, 3);
    check(art(kept, 12, 1) == "999222333999", art(kept, 12, 1));
    check(kept.depth_at(4, 0) == 3, "keep_depth leaves the depth");
    const Surface kept_stipple = draw(false, true, true, 5, 3);
    check(art(kept_stipple, 12, 1) == "9.9292939999", art(kept_stipple, 12, 1));
}

RE_TEST(surface_texture_size_from_the_frame) {
    // 8 wide, 2 high texture, one row of 8 distinct colours: u runs over 8 texels along the first row
    std::vector<std::uint8_t> texels(16, 0);
    for (int i = 0; i < 8; ++i) texels[static_cast<std::size_t>(i)] = static_cast<std::uint8_t>(i + 1);
    const auto texture = frame(8, 2, texels);
    Surface s(20, 4);
    s.set_texture(&texture);
    // u (255 >> 5 = 7) from 0 to 7.0 over 16 pixels: step 458752 / 16 = 28672, start 14336: u >> 16 = 0 0 1 1 2 2
    // 3 3...
    textured(s, {0, 0, 0}, {15, 0, 0}, {0, 3, 0}, {0, 0}, {255, 0}, {0, 0});
    check(art(s, 16, 1) == "1122233445566677", art(s, 16, 1));
}

// A texture 128 wide on a polygon that lies completely on the surface takes the fast path of the original, which is
// the same as the general one except at the edges of the polygon.
RE_TEST(surface_textured_fast_path_equals_general_path) {
    const auto texture = pattern_texture(128, 16);
    Surface fast(40, 40);
    Surface general(40, 40);
    fast.set_texture(&texture);
    general.set_texture(&texture);
    general.transparent = true;  // no texel is 0, so only the path changes
    for (Surface* s : {&fast, &general}) {
        fill_depth(*s, 60);
        textured(*s, {2, 3, 10}, {30, 5, 50}, {9, 33, 20}, {10, 20}, {240, 60}, {30, 250});
        textured(*s, {20, 20, 55}, {38, 25, 5}, {22, 38, 40}, {0, 0}, {255, 0}, {0, 255});
    }
    check(fast.pixels == general.pixels && fast.depth == general.depth, "same pixels and depth");
    check(std::count(fast.pixels.begin(), fast.pixels.end(), std::uint8_t{0}) < 1000, "something was drawn");
}

// The two paths differ on the apex in column 0: the fast one draws it, the general one skips a row whose right end is
// column 0 (`right > 0`).
RE_TEST(surface_textured_fast_path_draws_column_zero) {
    const auto texture = pattern_texture(128, 1);
    Surface fast(8, 8);
    Surface general(8, 8);
    fast.set_texture(&texture);
    general.set_texture(&texture);
    general.transparent = true;
    for (Surface* s : {&fast, &general}) textured(*s, {0, 0, 0}, {4, 4, 0}, {0, 4, 0}, {0, 0}, {255, 0}, {0, 255});
    check(fast.at(0, 0) == 1 && general.at(0, 0) == 0, "apex pixel");
    check(fast.at(0, 1) != 0 && fast.at(1, 1) != 0 && fast.at(2, 1) == 0, "row 1 has two pixels");
    check(art(fast, 8, 4, 0, 1) == art(general, 8, 4, 0, 1), "the other rows are the same");
}

RE_TEST(surface_textured_triangle_clipped_on_all_sides) {
    const auto texture = pattern_texture(8, 8);
    const int offset[5][2] = {{36, 30}, {28, 20}, {34, 30}, {24, 30}, {33, 34}};
    for (const bool stipple : {false, true}) {
        Surface reference(70, 70);
        reference.set_texture(&texture);
        reference.transparent = true;
        reference.stipple = stipple;
        textured(reference, {30, 25, 500}, {50, 28, 900}, {34, 48, 700}, {5, 10}, {250, 40}, {60, 240});
        for (const auto& w : offset) {
            Surface small(12, 12);
            small.set_texture(&texture);
            small.transparent = true;
            small.stipple = stipple;
            // the stipple depends on the position: with an odd offset the phase moves with the window
            small.stipple_phase = (w[0] + w[1]) & 1;
            textured(small, {30 - w[0], 25 - w[1], 500}, {50 - w[0], 28 - w[1], 900}, {34 - w[0], 48 - w[1], 700},
                     {5, 10}, {250, 40}, {60, 240});
            check(same_window(reference, small, w[0], w[1]), "textured window equals the larger surface");
        }
    }
}

RE_TEST(surface_plain_line) {
    Surface s(8, 8);
    s.draw_line(1, 1, 6, 3, 1);
    check(art(s, 8, 4) == "......../.11...../...11.../.....11.", art(s, 8, 4));
    // the ends can be given in any order
    Surface t(8, 8);
    t.draw_line(6, 3, 1, 1, 1);
    check(t.pixels == s.pixels, "reversed");
    Surface h(8, 8);
    h.draw_line(5, 2, 1, 2, 3);
    check(art(h, 8, 3) == "......../......../.33333..", art(h, 8, 3));
    Surface v(8, 8);
    v.draw_line(2, 6, 2, 3, 4);
    check(art(v, 4, 8) == "..../..../..../..4./..4./..4./..4./....", art(v, 4, 8));
    // a single point and the 45 degree line (drawn by the plain version)
    Surface d(8, 8);
    d.draw_line(4, 4, 4, 4, 5);
    d.draw_line(0, 0, 3, 3, 6);
    d.draw_line(7, 0, 5, 2, 7);
    check(art(d, 8, 5) == "6......7/.6....7./..6..7../...6..../....5...", art(d, 8, 5));
}

RE_TEST(surface_line_clipping) {
    Surface s(8, 8);
    funk::Point from{-4, 0};
    funk::Point to{6, 2};
    check(s.clip_line(&from, &to) && from.x == 0 && from.y == 0 && to.x == 6 && to.y == 2, "left");
    from = {2, 1};
    to = {12, 3};
    check(s.clip_line(&from, &to) && from.x == 2 && from.y == 1 && to.x == 7 && to.y == 2, "right");
    from = {4, -4};
    to = {4, 4};
    check(s.clip_line(&from, &to) && from.y == 0 && to.y == 4, "top");
    from = {4, 2};
    to = {4, 12};
    check(s.clip_line(&from, &to) && from.y == 2 && to.y == 7, "bottom");
    from = {-5, -5};
    to = {-1, 3};
    check(!s.clip_line(&from, &to), "completely left");
    from = {1, 9};
    to = {6, 12};
    check(!s.clip_line(&from, &to), "completely below");
    // the ratio is not rounded to float: 25 * (1 / 25) is 1.0 in the original (a float ratio would give 0)
    Surface wide(40, 40);
    from = {-1, 0};
    to = {24, 25};
    check(wide.clip_line(&from, &to) && from.x == 0 && from.y == 1 && to.x == 24 && to.y == 25, "unrounded ratio");
    LinePoint a{-4, 0, 0};
    LinePoint b{6, 2, 100};
    check(s.clip_line(&a, &b) && a.x == 0 && a.y == 0 && a.z == 40 && b.z == 100, "z follows");

    Surface t(8, 8);
    t.draw_line(-5, 2, 5, 2, 1);
    check(art(t, 8, 3) == "......../......../111111..", art(t, 8, 3));
    Surface u(8, 8);
    Surface only(8, 8);
    u.draw_line(-10, -10, 20, 20, 1);  // crosses the surface
    only.draw_line(-10, -10, 20, 20, 1);
    u.draw_line(-20, -20, -2, 30, 1);  // beside it
    u.draw_line(3, 20, 9, 40, 1);      // below it
    check(u.pixels == only.pixels && std::count(u.pixels.begin(), u.pixels.end(), std::uint8_t{1}) >= 6,
          "only the crossing line is drawn");

    // ClipRect
    funk::Rect r{-3, -3, 4, 20};
    check(s.clip_rect(r) && r.x == 0 && r.y == 0 && r.right == 4 && r.bottom == 7, "ClipRect");
    funk::Rect gone{7, 0, 7 + 3, 3};  // only its first column is on the surface: nothing is left
    check(!s.clip_rect(gone), "a box that only touches the last column is not drawn");
    s.set_clip({2, 2, 5, 5});
    funk::Rect inner{0, 0, 9, 9};
    check(s.clip_rect(inner) && inner.x == 2 && inner.right == 5, "clip rectangle");
}

RE_TEST(surface_depth_line) {
    Surface s(8, 8);
    fill_depth(s, 6);
    // z 0 to 10 over x 0 to 5: 0 2 4 6 8 10; the last two are behind the table
    s.draw_line({0, 0, 0}, {5, 0, 10}, 1);
    check(art(s, 8, 1) == "1111....", art(s, 8, 1));
    check(depths(s, 0, 0, 6) == "0 2 4 6 6 6", depths(s, 0, 0, 6));
    // keep_depth: tested the same, not written
    Surface k(8, 8);
    fill_depth(k, 6);
    k.keep_depth = true;
    k.draw_line({5, 0, 10}, {0, 0, 0}, 1);
    check(art(k, 8, 1) == "1111....", art(k, 8, 1));
    check(depths(k, 0, 0, 6) == "6 6 6 6 6 6", depths(k, 0, 0, 6));
    // steep, upwards: from (2,6) z 0 to (3,2) z 8: 4 steps of 2
    Surface t(8, 8);
    t.draw_line({2, 6, 0}, {3, 2, 8}, 2);
    check(art(t, 4, 7) == "..../..../...2/...2/...2/..2./..2.", art(t, 4, 7));
    check(t.depth_at(2, 6) == 0 && t.depth_at(3, 2) == 8, "depth from 0 to 8");
    // exactly diagonal lines and single points are not drawn (the original returns early)
    Surface d(8, 8);
    d.draw_line({0, 0, 0}, {4, 4, 0}, 1);
    d.draw_line({3, 3, 0}, {3, 3, 0}, 1);
    check(std::all_of(d.pixels.begin(), d.pixels.end(), [](std::uint8_t c) { return c == 0; }), "diagonal");
    // clipped at the left with z cut along: z 0 at x=-5, 10 at x=5 gives 5 at x=0
    Surface c(8, 8);
    c.draw_line({-5, 2, 0}, {5, 2, 10}, 3);
    check(art(c, 8, 3) == "......../......../333333..", art(c, 8, 3));
    check(depths(c, 2, 0, 3) == "5 6 7", depths(c, 2, 0, 3));
}

RE_TEST(surface_draws_sprites) {
    const auto sprite = frame(3, 2, {1, 0, 2, 0, 3, 0});
    Surface s(8, 6);
    s.draw(sprite, 2, 1);
    check(art(s, 8, 4) == "......../..1.2.../...3..../........", art(s, 8, 4));
    // cut at the top left: only the 3 of the second row is left (at x 0)
    Surface t(8, 6);
    t.draw(sprite, -1, -1);
    check(art(t, 4, 2) == "3.../....", art(t, 4, 2));
    // cut at the right: the clip test of Bitmap::Draw needs more than the last column
    Surface u(8, 6);
    u.draw(sprite, 6, 0);
    check(art(u, 8, 2) == "......1./.......3", art(u, 8, 2));
    Surface v(8, 6);
    v.draw(sprite, 7, 0);
    check(std::all_of(v.pixels.begin(), v.pixels.end(), [](std::uint8_t c) { return c == 0; }),
          "a box with only its first column on the surface is not drawn");
    Surface w(8, 6);
    w.draw(sprite, 0, 4);
    check(art(w, 4, 2, 0, 4) == "1.2./.3..", art(w, 4, 2, 0, 4));
    Surface x(8, 6);
    x.draw(sprite, 0, 5);  // the box starts in the last row: nothing is left of it either
    x.draw(frame(0, 0, {}), 2, 2);
    check(std::all_of(x.pixels.begin(), x.pixels.end(), [](std::uint8_t c) { return c == 0; }),
          "last row, empty frame");
    // the clip rectangle takes part in the first test only
    Surface y(8, 6);
    y.set_clip({4, 0, 7, 5});
    y.draw(sprite, 1, 0);
    check(std::all_of(y.pixels.begin(), y.pixels.end(), [](std::uint8_t c) { return c == 0; }), "outside the clip");
}

RE_TEST(surface_stipples_run_length_sprites_only) {
    const auto plain = frame(4, 2, {1, 1, 1, 1, 1, 1, 1, 1}, 0);
    const auto runs = frame(4, 2, {1, 1, 1, 1, 1, 1, 1, 1}, 0xd);
    const auto lzo_runs = frame(4, 2, {1, 1, 1, 1, 1, 1, 1, 1}, 0x6d);
    Surface s(8, 4);
    s.stipple = true;
    s.draw(plain, 0, 0);
    check(art(s, 4, 2) == "1111/1111", "plain frames ignore the stipple");
    Surface t(8, 4);
    t.stipple = true;
    t.draw(runs, 0, 0);
    check(art(t, 4, 2) == ".1.1/1.1.", art(t, 4, 2));
    Surface u(8, 4);
    u.stipple = true;
    u.draw(lzo_runs, 1, 1);
    check(art(u, 6, 3) == "....../..1.1./.1.1..", art(u, 6, 3));
}

RE_TEST(surface_draws_scaled_sprites) {
    // 3 wide to 2 wide: step 1.5, the columns 0 and 1 (1.5 >> 16 -> column 1); the third column is lost
    const auto strip = frame(3, 1, {1, 2, 3});
    Surface s(8, 2);
    s.draw_scaled(strip, 1, 0, 2, 1);
    check(art(s, 8, 1) == ".12.....", art(s, 8, 1));
    // 2 x 2 to 4 x 4
    const auto quad = frame(2, 2, {1, 2, 3, 4});
    Surface t(8, 8);
    t.draw_scaled(quad, 2, 2, 4, 4);
    check(art(t, 8, 6, 0, 1) == "......../..1122../..1122../..3344../..3344../........", art(t, 8, 6, 0, 1));
    // cut at the top: the first visible row is the one the original would pick (row (y - y0) * step)
    Surface u(8, 4);
    u.draw_scaled(quad, 0, -3, 4, 4);  // rows 3 -> source row 1
    check(art(u, 4, 1) == "3344", art(u, 4, 1));
    // transparent index 0 and the clip
    Surface v(4, 4);
    v.draw_scaled(frame(2, 1, {0, 5}), -2, 0, 4, 2);
    check(art(v, 4, 2) == "55../55..", art(v, 4, 2));
    // size 0 is nothing
    Surface w(4, 4);
    w.draw_scaled(quad, 0, 0, 0, 0);
    check(std::all_of(w.pixels.begin(), w.pixels.end(), [](std::uint8_t c) { return c == 0; }), "empty");
}

RE_TEST(surface_draws_tinted_sprites) {
    std::uint8_t map[256];
    for (int i = 0; i < 256; ++i) map[i] = static_cast<std::uint8_t>(255 - i);
    const auto quad = frame(2, 1, {1, 0});
    Surface s(4, 2);
    s.depth[0] = 3;
    s.depth[1] = 3;
    s.draw_tinted(quad, 0, 0, 4, 1, 5, map);  // 5 <= 3 is false: hidden
    check(s.at(0, 0) == 0, "tinted behind the depth");
    s.draw_tinted(quad, 0, 0, 4, 1, 2, map);
    check(art(s, 4, 1) == "##..", art(s, 4, 1));
    check(s.at(0, 0) == 254 && s.at(1, 0) == 254 && s.at(2, 0) == 0 && s.depth_at(0, 0) == 3, "colour map");
    // no colour map: the colours stay
    Surface n(4, 2);
    n.draw_tinted(quad, 0, 0, 4, 1, 2, nullptr);
    check(art(n, 4, 1) == "11..", art(n, 4, 1));
}

RE_TEST(surface_masked_sprites_use_the_depth_mask) {
    // pixels 5 _ 6; the mask has two values: 10 for the 5, 3 for the 6; the depth table says 5
    const auto sprite = frame(3, 1, {5, 0, 6});
    funk::DepthFrame mask;
    mask.width = 3;
    mask.height = 1;
    mask.depths = {10, 3};
    Surface s(6, 3);
    fill_depth(s, 5);
    s.draw_masked(sprite, mask, 1, 0);
    check(art(s, 6, 1) == "...6..", art(s, 6, 1));
    check(s.depth_at(1, 0) == 5 && s.depth_at(3, 0) == 5, "the depth is not written");
    // equal depth shows
    mask.depths = {5, 5};
    s.draw_masked(sprite, mask, 1, 1);
    check(art(s, 6, 1, 0, 1) == ".5.6..", art(s, 6, 1, 0, 1));
    // the cut-off pixel still has its mask value: the sprite at x = -1 shows its second pixel with the second value
    Surface t(6, 2);
    fill_depth(t, 5);
    mask.depths = {10, 3};
    t.draw_masked(sprite, mask, -1, 0);
    check(art(t, 3, 1) == ".6.", art(t, 3, 1));
    mask.depths = {3, 10};
    Surface u(6, 2);
    fill_depth(u, 5);
    u.draw_masked(sprite, mask, -1, 0);
    check(art(u, 3, 1) == "...", art(u, 3, 1));
    // too few mask values: the rest is not drawn
    mask.depths = {5};
    Surface v(6, 2);
    v.draw_masked(sprite, mask, 1, 0);
    check(art(v, 6, 1) == ".5....", art(v, 6, 1));
}

namespace {

// The first sprite set of the tracks with a mask (BackYard.rbx first; frogpond.rbx has no .zbx entries) (fileNNNN.zbx
// next to fileNNNN-1.bmx), the frame with the most visible pixels in its first 40 frames.
struct Sprite {
    funk::IndexedImage image;
    funk::DepthFrame mask;
};

bool find_sprite(const std::string& game_dir, Sprite& out, std::string& error) {
    for (const char* name : {"BackYard.rbx", "haunted.rbx", "Extreme.rbx", "frogpond.rbx"}) {
        funk::ResBlock block;
        if (!block.load(game_dir + "/Data/" + name)) {
            error = block.error();
            return false;
        }
        for (std::size_t i = 0; i < block.count(); ++i) {
            const std::string& entry = block.name(i);
            if (entry.size() != 12 || entry.compare(0, 4, "FILE") != 0 || entry.compare(8, 4, ".ZBX") != 0) continue;
            char sprites[16];
            std::snprintf(sprites, sizeof(sprites), "FILE%04d.BMX", std::stoi(entry.substr(4, 4)) - 1);
            const funk::Blob bmx = block.find(sprites);
            const funk::Blob zbx = block.data(i);
            if (!bmx || funk::frame_count(bmx) != funk::frame_count(zbx)) continue;
            std::size_t best = 0;
            for (int f = 0; f < std::min(funk::frame_count(zbx), 40); ++f) {
                Sprite candidate;
                if (!funk::decode_frame(bmx, f, candidate.image, error)) return false;
                if (!funk::decode_depth_frame(zbx, f, candidate.mask, error)) return false;
                if (candidate.mask.depths.size() > best && candidate.image.width <= 200 &&
                    candidate.image.height <= 200) {
                    best = candidate.mask.depths.size();
                    out = std::move(candidate);
                }
            }
            if (best > 100) return true;
        }
    }
    error = "no sprite with a mask";
    return false;
}

}  // namespace

RE_TEST_DATA(surface_draws_a_real_sprite_with_its_depth_mask) {
    Sprite sprite;
    std::string error;
    const bool found = find_sprite(game_dir, sprite, error);
    check(found, "sprite with a mask: " + error);
    if (!found) return;
    const funk::IndexedImage& image = sprite.image;
    const auto visible = static_cast<std::size_t>(
        std::count_if(image.pixels.begin(), image.pixels.end(), [](std::uint8_t c) { return c != 0; }));
    check(visible == sprite.mask.depths.size() && visible > 100, "the mask has a value per visible pixel");
    const int margin = 10;
    const int w = image.width + 2 * margin;
    const int h = image.height + 2 * margin;

    // all depths far away: the masked sprite is the plain sprite
    Surface plain(w, h);
    plain.draw(image, margin, margin);
    Surface masked(w, h);
    masked.draw_masked(image, sprite.mask, margin, margin);
    check(plain.pixels == masked.pixels, "masked in front of everything equals draw");
    std::size_t differing = 0;
    for (int y = 0; y < image.height; ++y) {
        for (int x = 0; x < image.width; ++x) {
            const std::uint8_t c = image.pixels[static_cast<std::size_t>(y) * image.width + x];
            if (c != 0 && plain.at(margin + x, margin + y) != c) ++differing;
            if (c == 0 && plain.at(margin + x, margin + y) != 0) ++differing;
        }
    }
    check(differing == 0, "every pixel of the frame is at its place");
    check(std::all_of(masked.depth.begin(), masked.depth.end(), [](std::uint16_t d) { return d == 0xffff; }),
          "the depth stays");

    // a depth table in the middle of the mask values: exactly the pixels with a value up to it are drawn
    std::vector<std::uint16_t> sorted = sprite.mask.depths;
    std::sort(sorted.begin(), sorted.end());
    const std::uint16_t middle = sorted[sorted.size() / 2];
    Surface half(w, h);
    fill_depth(half, middle);
    half.draw_masked(image, sprite.mask, margin, margin);
    const auto expected = std::count_if(sprite.mask.depths.begin(), sprite.mask.depths.end(),
                                        [&](std::uint16_t d) { return d <= middle; });
    check(std::count_if(half.pixels.begin(), half.pixels.end(), [](std::uint8_t c) { return c != 0; }) == expected,
          "exactly the pixels with a mask value up to the depth are drawn");

    // partly off the surface (all four corners): the same as the window of a larger surface
    const int cuts[4][2] = {
        {-15, -12}, {image.width - 20, -9}, {-11, image.height - 25}, {image.width - 14, image.height - 18}};
    for (const auto& cut : cuts) {
        Surface small(image.width, image.height);
        fill_depth(small, middle);
        small.draw_masked(image, sprite.mask, cut[0], cut[1]);
        Surface big(image.width + 80, image.height + 80);
        fill_depth(big, middle);
        big.draw_masked(image, sprite.mask, cut[0] + 40, cut[1] + 40);
        Surface win(image.width, image.height);
        for (int y = 0; y < image.height; ++y)
            for (int x = 0; x < image.width; ++x) win.at(x, y) = big.at(40 + x, 40 + y);
        check(small.pixels == win.pixels, "a cut sprite equals the window of the whole one");
    }

    // scaled to half the size and nearest neighbour
    Surface scaled(w, h);
    scaled.draw_scaled(image, margin, margin, image.width / 2, image.height / 2);
    check(std::count_if(scaled.pixels.begin(), scaled.pixels.end(), [](std::uint8_t c) { return c != 0; }) > 20,
          "scaled sprite has pixels");
}
