#pragma once
// Puts finished images into the window. Two implementations: Direct3D 9 (d3d9.dll loaded at run time, no d3d9.lib)
// and GDI as the fallback when there is no DirectX 9 or no hardware device.
// Today the image is drawn in software at the size of the window and shown 1:1, so both are pixel-identical.
#include <windows.h>

#include <memory>
#include <string>

#include "gfx/image.h"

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
    // The last image that was drawn, read back from the device.
    virtual bool read_back(Image& out) = 0;
};

// "auto" (Direct3D 9, else GDI; the default), "d3d9" (throws without a device) or "gdi". hwnd nullptr: offscreen
// only (tests). vsync: wait for the display refresh (never in background mode). Throws std::runtime_error for an
// unknown name.
std::unique_ptr<Presenter> make_presenter(const std::string& name, HWND hwnd, bool vsync = true);

std::unique_ptr<Presenter> make_presenter_gdi(HWND hwnd);

}  // namespace funk
