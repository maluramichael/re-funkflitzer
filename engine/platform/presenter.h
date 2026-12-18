#pragma once
// Puts finished images into the window. Two implementations: Direct3D 9 (d3d9.dll loaded at run time, no d3d9.lib)
// and GDI as the fallback when there is no DirectX 9 or no hardware device.
// Menu pages come as finished images at the size of the window and are shown 1:1. The race picture comes as 8-bit
// palette indices (draw_view): Direct3D 9 looks the colours up and zooms on the graphics card (view_ps.hlsl), GDI
// and cards without it do the same in software. All of them show the same pixels.
#include <windows.h>

#include <memory>
#include <string>

#include "data/bitmap.h"
#include "gfx/image.h"
#include "gfx/view.h"

namespace funk {

class Presenter {
public:
    Presenter() = default;
    virtual ~Presenter() = default;
    Presenter(const Presenter&) = delete;
    Presenter& operator=(const Presenter&) = delete;
    Presenter(Presenter&&) = delete;
    Presenter& operator=(Presenter&&) = delete;

    // Short name for the log and the tests, "Direct3D 9" or "GDI".
    virtual std::string name() const = 0;
    // Shows frame 1:1 in the window. false if nothing could be drawn (size 0, device lost).
    virtual bool draw(const Image& frame) = 0;
    // Shows a w x h view of the 8-bit picture: the pixels of render_view (gfx/view.h) with these arguments.
    virtual bool draw_view(const IndexedImage& picture, const Palette& palette, int w, int h, int center_x,
                           int center_y, float zoom);
    // Whether the last draw_view ran on the graphics card.
    virtual bool view_on_card() const { return false; }
    // The last image that was drawn, read back from the device.
    virtual bool read_back(Image& out) = 0;

protected:
    ViewMap map_;  // of the last draw_view

private:
    Image view_;  // the software picture of draw_view
};

// "auto" (Direct3D 9, else GDI; the default), "d3d9" (throws without a device) or "gdi". hwnd nullptr: offscreen
// only (tests). vsync: wait for the display refresh (never in background mode). Throws std::runtime_error for an
// unknown name.
std::unique_ptr<Presenter> make_presenter(const std::string& name, HWND hwnd, bool vsync = true);

std::unique_ptr<Presenter> make_presenter_gdi(HWND hwnd);

}  // namespace funk
