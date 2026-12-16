#include "gfx/vehicle_display.h"

#include <cmath>
#include <cstdio>
#include <utility>

#include "gfx/model_draw.h"

namespace funk {

namespace {

// the names of g_carTypes (src/sim/cartype.cpp), in the order of the car numbers
const char* const kCarNames[VehicleDisplay::kSlots] = {"buggy", "stadium", "monster", "baja"};

constexpr int kBackdropWidth = 2400;  // SetBackdropSize (2400, 1800)
constexpr int kBackdropHeight = 1800;
constexpr float kDistance = 315.0f;  // how far from the camera the model is put along the view direction

// DisplayRotation's SwapAxes
void swap_axes(Matrix3& m) {
    std::swap(m[1], m[2]);
    std::swap(m[4], m[6]);
    std::swap(m[5], m[7]);
}

}  // namespace

bool VehicleDisplay::open(const ResBlock& block, ModelFinder find_model) {
    std::string error;
    Palette palette{};
    if (!decode_palette(block.find("vehicle.plx"), palette, error)) return false;
    block_ = &block;
    find_model_ = std::move(find_model);
    palette_ = palette;
    for (Slot& slot : slots_) slot = Slot{};
    white_ = find_color(palette_, 0xff, 0xff, 0xff);
    // the fixed camera of the menu pages
    camera_.set({-28.1038f, -186.051f, 205.562f}, {-26.0444f, 49.9385f, -105.145f}, 45.1949f, kBackdropWidth,
                kBackdropHeight);
    return true;
}

bool VehicleDisplay::load(int slot, int car, int color, bool computer) {
    if (block_ == nullptr || slot < 0 || slot >= kSlots || car < 0 || car >= kSlots) return false;
    Slot& s = slots_[static_cast<std::size_t>(slot)];
    if (s.ok && s.car == car && s.color == color && s.computer == computer) return true;
    s.ok = false;

    char paint[8];
    if (computer)
        std::snprintf(paint, sizeof(paint), "%c", color + 0x40);
    else
        std::snprintf(paint, sizeof(paint), "%d", color);
    const std::string base = kCarNames[car];
    Blob mod = find_model_(base + paint + ".mod");
    if (!mod) mod = find_model_(base + ".mod");
    std::string error;
    Model model;
    if (!read_model(mod, model, error)) return false;
    IndexedImage texture;
    if (!decode_frame(block_->find(base + paint + ".bmx"), 0, texture, error)) return false;
    s.model = std::move(model);
    s.texture = std::move(texture);
    s.car = car;
    s.color = color;
    s.computer = computer;
    s.ok = true;
    return true;
}

// 0x00431e10 VehicleDisplay::Draw
VehicleSprite VehicleDisplay::draw(int slot) {
    VehicleSprite sprite;
    if (!loaded(slot)) return sprite;
    const Slot& s = slots_[static_cast<std::size_t>(slot)];

    // the box of the original, cleared to the far depth: a fresh surface has colour 0 and depth 0xffff
    constexpr int kSize = VehicleSprite::kSize;
    Surface surface(kSize, kSize);
    surface.set_texture(&s.texture);

    // The view is moved so that the point on the line of sight lands in the middle of the box: the backdrop centre
    // (g_scrollX = pitch / 2 - x) goes to (x, y), here the middle of the box.
    RaceTarget target{surface, camera_, kBackdropWidth / 2 - kSize / 2, kBackdropHeight / 2 - kSize / 2, 0, false};

    ModelTransform transform;
    transform.frame = 3;
    Vec3 direction{camera_.target.x - camera_.position.x, camera_.target.y - camera_.position.y,
                   camera_.target.z - camera_.position.z};
    const float factor = kDistance / static_cast<float>(std::sqrt(static_cast<double>(direction.x) * direction.x +
                                                                  static_cast<double>(direction.y) * direction.y +
                                                                  static_cast<double>(direction.z) * direction.z));
    transform.position = {camera_.position.x + direction.x * factor, camera_.position.y + direction.y * factor,
                          camera_.position.z + direction.z * factor};
    // SetRotation (0x00418cb0) of (0, 0, angle): the case of one axis
    Matrix3& m = transform.rotation;
    m[4] = m[5] = m[6] = m[7] = 0.0f;
    m[8] = 1.0f;
    m[1] = std::sin(angle_);
    m[0] = std::cos(angle_);
    m[2] = -m[1];
    m[3] = m[0];
    swap_axes(m);
    transform.shadow = 0;
    transform.color = white_;

    for (int part = 1; part < static_cast<int>(s.model.parts.size()); ++part) {
        draw_part(target, s.model, part, transform, nullptr);
    }

    // the pixels the model wrote have a depth, the others keep 0xffff and let the page show
    for (int y = 0; y < kSize; ++y) {
        for (int x = 0; x < kSize; ++x) {
            if (surface.depth_at(x, y) == 0xffff) continue;
            sprite.image.pixels[static_cast<std::size_t>(y) * kSize + x] =
                0xff000000u | (palette_[surface.at(x, y)] & 0xffffffu);
            sprite.empty = false;
        }
    }
    return sprite;
}

void VehicleDisplay::compose(Image& page, const VehicleSprite& sprite, int x, int y) {
    const int left = x - VehicleSprite::kSize / 2;
    const int top = y - VehicleSprite::kSize / 2;
    for (int sy = 0; sy < VehicleSprite::kSize; ++sy) {
        const int py = top + sy;
        if (py < 0 || py >= page.height) continue;
        for (int sx = 0; sx < VehicleSprite::kSize; ++sx) {
            const int px = left + sx;
            if (px < 0 || px >= page.width) continue;
            const std::uint32_t pixel = sprite.image.pixels[static_cast<std::size_t>(sy) * VehicleSprite::kSize + sx];
            if ((pixel >> 24) != 0) page.pixels[static_cast<std::size_t>(py) * page.width + px] = pixel;
        }
    }
}

}  // namespace funk
