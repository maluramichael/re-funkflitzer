#pragma once
// The turning vehicle models on the menu pages (VehicleDisplay, src/menus/vdraw.cpp): the race results and the cup
// sign-in show each car as a small model that turns about its vertical axis. The original draws them into the screen
// in the palette of vehicle.plx; here every car is drawn into its own 100 x 100 surface and comes out as a picture in
// colours with a mask of the pixels the model covers, ready to be put over the page.
#include <array>
#include <functional>
#include <string>
#include <vector>

#include "data/bitmap.h"
#include "data/model.h"
#include "data/resblock.h"
#include "gfx/camera.h"
#include "gfx/image.h"
#include "gfx/surface.h"

namespace funk {

// One car as drawn: 100 x 100 pixels, 0xAARRGGBB with alpha 0xff where the model is and 0 where the page shows
// through.
struct VehicleSprite {
    static constexpr int kSize = 100;  // Draw clears a 100 x 100 area around the position
    Image image{kSize, kSize, 0};
    bool empty = true;  // nothing of the model landed in the box
};

class VehicleDisplay {
public:
    static constexpr int kSlots = 4;
    // The angle the models turn by in one step (the constant of VehicleDisplay::Draw, 2 pi / 60)
    static constexpr float kTurn = 0.10471976f;
    static constexpr int kTurnMs = 50;  // how often the page is drawn: one turn

    // Where the models are looked for by name (g_resources, the volume and main.rbx); an empty Blob if there is none.
    using ModelFinder = std::function<Blob(const std::string&)>;

    // VehicleDisplay::Open (0x00431bc0) and Begin (0x00431d30): the pictures of `block` (results.rbx, c_signin.rbx,
    // which must stay alive), the palette vehicle.plx, the fixed camera. The pictures of the cars are in the block,
    // their models are not. false if the block has no vehicle.plx.
    bool open(const ResBlock& block, ModelFinder find_model);
    bool is_open() const { return block_ != nullptr; }

    // Load (0x00431c20): the model and the picture of car type `car` (0 buggy, 1 stadium, 2 monster, 3 baja) in the
    // colour `color` (1 to 6) for `slot`. A computer car has a lettered colour (colour + 0x40), a car without a model
    // of its own colour takes the plain one. Loading the same car again does nothing. false if there is no model.
    bool load(int slot, int car, int color, bool computer);
    bool loaded(int slot) const { return slot >= 0 && slot < kSlots && slots_[static_cast<std::size_t>(slot)].ok; }

    // Draw (0x00431e10) without the position: the model of `slot` as it looks now. Where the car is put on the page
    // does not change how it looks, the original moves the view so that the model lands on the position.
    VehicleSprite draw(int slot);
    // The turn of Draw for slot 0, one step: all models turn by kTurn.
    void turn() { angle_ += kTurn; }
    // Lets `ms` milliseconds of menu time pass. The original draws these controls in the idle pass of the dialog
    // (message 0x2403, WM_ENTERIDLE in src/shell/windowlib.cpp), which runs at most every 50 ms
    // (g_nextDialogIdle), so the models turn once per kTurnMs.
    void advance(int ms) {
        waited_ms_ += ms;
        for (; waited_ms_ >= kTurnMs; waited_ms_ -= kTurnMs) turn();
    }
    float angle() const { return angle_; }

    // Puts the sprite on the page with its middle at (x, y), the box starting at (x - 50, y - 50). Only the pixels
    // the model covers change.
    static void compose(Image& page, const VehicleSprite& sprite, int x, int y);

private:
    struct Slot {
        bool ok = false;
        int car = -1;
        int color = 0;
        bool computer = false;
        Model model;
        IndexedImage texture;
    };

    const ResBlock* block_ = nullptr;
    ModelFinder find_model_;
    Palette palette_{};
    int white_ = 0;  // g_fixedColorIndex[16]: the colour of a part without faces
    Camera camera_;
    std::array<Slot, kSlots> slots_;
    // the static DisplayAngles of VehicleDisplay::Draw: one angle for every display, kept from page to page
    inline static float angle_ = 0;
    int waited_ms_ = 0;
};

}  // namespace funk
