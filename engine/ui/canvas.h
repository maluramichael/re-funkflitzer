#pragma once
// The surface the menus draw on: an 8-bit picture and the drawing calls of TBBuffer (src/chaos/graph/tbbuffer.h) the
// menus use. The pixels are palette indices; the palette of the page turns them into colours when the picture is
// shown.
#include <algorithm>
#include <cstdint>
#include <numeric>
#include <vector>

#include "data/bitmap.h"
#include "gfx/image.h"

namespace funk::ui {

// Bits of TBBuffer::m_mode that change how pixels are put (BlitIndex, 0x435060: 4 picks the stipple routines of
// g_blit8 and g_fill8, 0x80 the "empty" ones).
enum BlitMode : unsigned {
    kKeyed = 0x001,       // colour 0 of the source is transparent (the default of a buffer)
    kStipple = 0x004,     // every second pixel, those where x + y is odd (TBIButton::Draw sets it for passive controls)
    kEmptyOnly = 0x080,   // only where the target is 0
    kTranslated = 0x100,  // the source goes through the colour translation first
    kXor = 0x200,         // the pixel is xor-ed into the target
};

// DrawImage flags (p_flags): 1 mirrors left to right, 2 mirrors top to bottom.
enum ImageFlags : int { kMirrorX = 1, kMirrorY = 2 };

struct ClipBox {
    int x = 0, y = 0, width = 0, height = 0;
};

class Canvas {
public:
    Canvas(int w, int h) : width(w), height(h), pixels(static_cast<std::size_t>(w) * h, 0) {
        std::iota(translation, translation + 256, std::uint8_t{0});
    }

    int width;
    int height;
    std::vector<std::uint8_t> pixels;
    unsigned mode = kKeyed;         // 0x4368e0: SetMode and ClearMode work on this
    int color = 0;                  // SetColor
    std::uint8_t translation[256];  // g_colorTranslation, identity until set

    void clear(int index) { std::fill(pixels.begin(), pixels.end(), static_cast<std::uint8_t>(index)); }
    void set_clip(const ClipBox& c);
    const ClipBox& clip() const { return clip_; }
    bool clip_is_set() const { return clip_set_; }
    std::uint8_t at(int x, int y) const { return pixels[static_cast<std::size_t>(y) * width + x]; }

    // TBBuffer::DrawImage, 0x435060 (without the 90 degree turns of the flags 4 and 8).
    void draw_image(const IndexedImage& image, int x, int y, int flags = 0);
    // TBBuffer::DrawRect (0x4360a0) with SetMode(8): filled, the pixels put as `mode` says (g_fill8).
    void fill_rect(int x, int y, int w, int h, int index);
    // TBBuffer::DrawRect without mode 8: the frame, four lines.
    void frame_rect(int x, int y, int w, int h, int index);
    // Bresenham line of TBBuffer::DrawLine with the current colour.
    void draw_line(int x0, int y0, int x1, int y1, int index);

    // The picture in colours.
    Image to_image(const Palette& palette) const;

private:
    void put(int x, int y, std::uint8_t source);
    ClipBox clip_;
    bool clip_set_ = false;
};

}  // namespace funk::ui
