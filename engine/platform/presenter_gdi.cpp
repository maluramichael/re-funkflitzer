// GDI output: SetDIBitsToDevice of the finished image; read_back returns the copy kept from the last draw.
#include "platform/presenter.h"

namespace funk {

bool Presenter::draw_view(const IndexedImage& picture, const Palette& palette, int w, int h, int center_x, int center_y,
                          float zoom) {
    if (w <= 0 || h <= 0) return false;
    map_view(map_, picture.width, picture.height, w, h, center_x, center_y, zoom);
    render_view(picture, palette, map_, view_);
    return draw(view_);
}

namespace {

class PresenterGdi final : public Presenter {
public:
    explicit PresenterGdi(HWND hwnd) : hwnd_(hwnd) {}

    std::string name() const override { return "GDI"; }

    bool draw(const Image& frame) override {
        if (frame.width <= 0 || frame.height <= 0) return false;
        last_ = frame;
        if (const re::perf::Image* i = overlay_image(frame.width, frame.height))
            re::perf::blend(*i, last_.pixels.data(), frame.width, frame.height, frame.width);
        if (!hwnd_) return true;
        BITMAPINFO bi = {};
        bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
        bi.bmiHeader.biWidth = frame.width;
        bi.bmiHeader.biHeight = -frame.height;  // rows top to bottom
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        HDC dc = GetDC(hwnd_);
        if (!dc) return false;
        const int lines =
            SetDIBitsToDevice(dc, 0, 0, static_cast<DWORD>(frame.width), static_cast<DWORD>(frame.height), 0, 0, 0,
                              static_cast<UINT>(frame.height), last_.pixels.data(), &bi, DIB_RGB_COLORS);
        ReleaseDC(hwnd_, dc);
        return lines > 0;
    }

    bool read_back(Image& out) override {
        if (last_.pixels.empty()) return false;
        out = last_;
        return true;
    }

private:
    HWND hwnd_;
    Image last_;
};

}  // namespace

std::unique_ptr<Presenter> make_presenter_gdi(HWND hwnd) {
    return std::make_unique<PresenterGdi>(hwnd);
}

}  // namespace funk
