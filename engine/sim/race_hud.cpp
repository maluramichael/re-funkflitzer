#include "sim/race_hud.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <string>

#include "gfx/model_draw.h"

namespace funk::sim {

namespace {

constexpr int kVehicleColors[4] = {11, 15, 10, 12};  // g_vehicleColors
constexpr int kStatusMargin = 5;                     // of the status text from the edges (GetStatusPositions)

// FormatTime of the original: the race time is counted in frames of 1/60 s.
std::string clock_text(std::uint32_t frames) {
    const unsigned hundredths = frames % 60 * 100 / 60;
    unsigned seconds = frames / 60;
    const unsigned minutes = seconds / 60;
    seconds %= 60;
    char text[48];
    if (minutes) {
        std::snprintf(text, sizeof text, "Zeit: %u:%02u:%02u", minutes, seconds, hundredths);
    } else {
        std::snprintf(text, sizeof text, "Zeit: %u:%02u", seconds, hundredths);
    }
    return text;
}

// The second half of Vehicles::DrawStatus (0x00421df0): the carried weapon beside the name, on the side of the middle
// of the view, and from two shots on their number in the corner of the icon.
void draw_pickup(Image& image, const HudFonts& fonts, const Vehicle& car, const Image& icon, bool at_right) {
    if (icon.pixels.empty()) return;
    const int name_width = text_width(fonts.name, car.view_name);
    const int left = at_right ? image.width - kStatusMargin - name_width - 37 : name_width + kStatusMargin + 5;
    const int top = kStatusMargin + 5;
    const auto set = [&image](int x, int y, std::uint32_t color) {
        if (x < 0 || y < 0 || x >= image.width || y >= image.height) return;
        image.pixels[static_cast<std::size_t>(y) * image.width + x] = color;
    };
    for (int y = 0; y < icon.height; ++y) {
        for (int x = 0; x < icon.width; ++x) {
            if (icon.at(x, y) >> 24) set(left + x, top + y, icon.at(x, y));
        }
    }
    if (car.pickup.count <= 1) return;
    // Surface::FillBox (0x0044c260) of 10 x 10 fills its last row and column too
    for (int y = 0; y <= 10; ++y) {
        for (int x = 0; x <= 10; ++x) set(left + x, top + y, fixed_color(0));
    }
    const std::string number = std::to_string(car.pickup.count);
    print(image, fonts.small, number, (10 - text_width(fonts.small, number)) / 2 + left + 2,
          (10 - fonts.small.height) / 2 + top, fixed_color(kVehicleColors[car.index & 3]));
}

// Name, lap and place of the driver in the corner
void draw_driver(Image& image, const HudFonts& fonts, const RaceSim& sim, const Vehicle& car, bool at_right) {
    const std::uint32_t color = fixed_color(kVehicleColors[car.index & 3]);
    const int x = at_right ? -kStatusMargin : kStatusMargin;
    print(image, fonts.name, car.view_name, x, kStatusMargin, color);
    if (car.is_finished()) return;
    const int laps = sim.race.laps;
    char text[64];
    if (sim.vehicles.size() == 1) {
        std::snprintf(text, sizeof text, "Runde: %u/%d", car.lap + 1, laps);
    } else {
        std::snprintf(text, sizeof text, "Runde: %u/%d  Pos.: %u/%zu", car.lap + 1, laps, car.rank,
                      sim.vehicles.size());
    }
    print(image, fonts.status, text, x, kStatusMargin + fonts.name.height - 2, color);
}

// Vehicles::DrawStatus, which ends with DrawNames: the names next to the cars lie over the rest
void draw_status(Image& image, const HudFonts& fonts, const RaceSim& sim, const Vehicle& car,
                 const std::vector<NameTag>& names, bool at_right, const Image& icon) {
    draw_driver(image, fonts, sim, car, at_right);
    draw_pickup(image, fonts, car, icon, at_right);
    for (const NameTag& tag : names) {
        draw_text(image, fonts.small, tag.x, tag.y, tag.name, fixed_color(kVehicleColors[tag.vehicle & 3]));
    }
}

// Vehicles::DrawTime; `last_lap`: a human drives the last one
void draw_time(Image& image, const HudFonts& fonts, const RaceSim& sim, bool last_lap) {
    const std::uint32_t white = fixed_color(16);
    const int center = (image.width - text_width(fonts.status, "Time: 00:00")) / 2;
    print(image, fonts.status, clock_text(sim.race_time), center + 7, 5, white);
    const bool blink = (sim.frames >> 4) & 1;
    if (blink && last_lap) {
        print(image, fonts.status, "Letzte Runde", (image.width - text_width(fonts.status, "Letzte Runde")) / 2,
              fonts.status.height + 6, white);
    }
}

bool in_last_lap(const RaceSim& sim, const Vehicle& car) {
    return car.is_human() && car.lap + 1 == static_cast<unsigned>(sim.race.laps) && !car.is_finished();
}

// Messages::OnDraw (0x00414e30)
void draw_demo_message(Image& image, const HudFonts& fonts, const RaceSim& sim) {
    if (!sim.is_demo() || ((sim.frames >> 4) & 1) == 0) return;
    print(image, fonts.small,
          "DEMO-MODUS - Dr\xfc"
          "cken Sie eine Taste, um die Demo abzubrechen.",
          0, -1, fixed_color(16));
}

// Messages::OnDraw (0x00414e30): the line of a cheat blinks over the race
void draw_message(Image& image, const HudFonts& fonts, const RaceSim& sim) {
    if (sim.message.empty() || sim.frames > sim.message_end || ((sim.frames >> 4) & 1) == 0) return;
    print(image, fonts.large, sim.message, 0, 100, fixed_color(16));
}

// The entry of the palette with exactly this colour, 0 if it has none.
std::uint8_t exact_palette_index(const Palette& palette, std::uint32_t color) {
    for (std::size_t i = 0; i < palette.size(); ++i) {
        if (((palette[i] ^ color) & 0xffffffu) == 0) return static_cast<std::uint8_t>(i);
    }
    return 0;
}

// The text on a transparent picture into palette indices: the texts set the 17 fixed colours, the icon of the carried
// weapon has colours of the palette.
void put_overlay(std::vector<std::uint8_t>& pixels, const Image& overlay, const Palette& palette) {
    std::uint32_t fixed[17];
    std::uint8_t index[17];
    for (int i = 0; i < 17; ++i) {
        fixed[i] = fixed_color(i);
        index[i] = fixed_palette_index(palette, i);
    }
    for (std::size_t i = 0; i < overlay.pixels.size() && i < pixels.size(); ++i) {
        if ((overlay.pixels[i] >> 24) == 0) continue;
        const auto* const found = std::find(std::begin(fixed), std::end(fixed), overlay.pixels[i]);
        pixels[i] = found != std::end(fixed) ? index[found - std::begin(fixed)]
                                             : exact_palette_index(palette, overlay.pixels[i]);
    }
}

// Surface::FillRect (0x0044c140) stippled in black. right and bottom belong to the box, which lies in the picture.
void darken(IndexedImage& frame, const Palette& palette, const Rect& box) {
    const std::uint8_t black = fixed_palette_index(palette, 0);
    for (int y = box.y; y <= box.bottom; ++y) {
        for (int x = box.x; x <= box.right; ++x) {
            if (((x + y) & 1) != 0) frame.pixels[static_cast<std::size_t>(y) * frame.width + x] = black;
        }
    }
}

}  // namespace

std::uint8_t fixed_palette_index(const Palette& palette, int fixed) {
    const std::uint32_t color = fixed_color(fixed);
    return static_cast<std::uint8_t>(find_color(palette, (color >> 16) & 0xff, (color >> 8) & 0xff, color & 0xff));
}

void draw_race_map(Surface& view, const IndexedImage& map, const RaceSim& sim, const Camera& camera,
                   const Palette& palette, int backdrop_width, int backdrop_height) {
    // the corner of the whole map; a frame is cut to its content, its origin says where
    const int left = view.width - 133, top = view.height - 101;
    view.stipple = true;
    view.draw(map, left + map.origin_x, top + map.origin_y);
    view.stipple = false;

    const std::uint8_t edge = fixed_palette_index(palette, 0);
    for (const Vehicle& v : sim.vehicles) {
        LinePoint point;
        if (!camera.project_point(v.position, 0, 0, point)) continue;  // scroll 0: a pixel of the backdrop
        const int x = point.x * 128 / backdrop_width + left;
        const int y = point.y * 96 / backdrop_height + top;
        if (x - 2 < 0 || x + 2 >= view.width || y - 2 < 0 || y + 2 >= view.height) continue;
        // 5 x 5: the colour of the car inside a black edge
        const std::uint8_t color = fixed_palette_index(palette, kVehicleColors[v.index & 3]);
        for (int dy = -2; dy <= 2; ++dy) {
            for (int dx = -2; dx <= 2; ++dx)
                view.at(x + dx, y + dy) = std::abs(dx) < 2 && std::abs(dy) < 2 ? color : edge;
        }
    }
}

void draw_race_hud(Image& image, const HudFonts& fonts, const RaceSim& sim, const Vehicle& car,
                   const std::vector<NameTag>& names, bool text_right, const Image& icon) {
    draw_status(image, fonts, sim, car, names, text_right, icon);
    draw_time(image, fonts, sim, in_last_lap(sim, car));
}

void draw_race_hud(std::vector<std::uint8_t>& pixels, int width, int height, const Palette& palette,
                   const HudFonts& fonts, const RaceSim& sim, const Vehicle& car, const std::vector<NameTag>& names,
                   bool text_right) {
    Image overlay(width, height, 0);
    draw_race_hud(overlay, fonts, sim, car, names, text_right);
    put_overlay(pixels, overlay, palette);
}

void draw_race_texts(Image& image, const HudFonts& fonts, const RaceSim& sim, RacePicture& picture, bool names) {
    const std::vector<ViewPart> views = picture.parts();
    const auto tags = [&](std::size_t view) { return names ? picture.name_tags(view) : std::vector<NameTag>{}; };
    const auto car = [&](const ViewPart& part) -> const Vehicle& {
        return sim.vehicles[static_cast<std::size_t>(part.vehicle)];
    };
    if (!picture.is_split()) {
        const Vehicle& followed = car(views[0]);
        draw_race_hud(image, fonts, sim, followed, tags(0), views[0].text_right, picture.pickup_icon(followed));
        draw_message(image, fonts, sim);
        draw_demo_message(image, fonts, sim);
        return;
    }

    bool last_lap = false;
    for (std::size_t i = 0; i < views.size(); ++i) {
        const ViewPart& part = views[i];
        last_lap = last_lap || in_last_lap(sim, car(part));
        // a picture of its own cuts the texts at the edges of the view
        Image half(part.width, image.height, 0);
        draw_status(half, fonts, sim, car(part), tags(i), part.text_right, picture.pickup_icon(car(part)));
        for (int y = 0; y < half.height; ++y) {
            for (int x = 0; x < half.width; ++x) {
                const std::uint32_t color = half.at(x, y);
                if ((color >> 24) == 0 || picture.covered(part.left + x, y)) continue;
                image.pixels[static_cast<std::size_t>(y) * image.width + part.left + x] = color;
            }
        }
    }
    draw_time(image, fonts, sim, last_lap);
    draw_message(image, fonts, sim);
}

void draw_race_texts(std::vector<std::uint8_t>& pixels, const Palette& palette, const HudFonts& fonts,
                     const RaceSim& sim, RacePicture& picture, bool names) {
    Image overlay(picture.view_width, picture.view_height, 0);
    draw_race_texts(overlay, fonts, sim, picture, names);
    put_overlay(pixels, overlay, palette);
}

void draw_race_notice(IndexedImage& frame, const Palette& palette, const HudFonts& fonts, const std::string& text) {
    constexpr int kMargin = 10;
    const int width = frame.width, height = frame.height;
    const int text_w = text_width(fonts.large, text), text_h = fonts.large.height;
    // right and bottom belong to the box, as in Surface::FillRect (0x0044c140)
    const int left = std::max((width - text_w) / 2 - kMargin, 0);
    const int top = std::max((height - text_h) / 2 - kMargin, 0);
    const int right = std::min((width + text_w) / 2 + kMargin, width - 1);
    const int bottom = std::min((height + text_h) / 2 + kMargin, height - 1);
    darken(frame, palette, {left, top, right, bottom});
    Image overlay(width, height, 0);
    print(overlay, fonts.large, text, 0, 0, fixed_color(16));
    put_overlay(frame.pixels, overlay, palette);
}

void draw_race_title(IndexedImage& frame, const Palette& palette, const HudFonts& fonts,
                     const std::string (&lines)[3]) {
    const int center_x = frame.width / 2, center_y = frame.height / 2;
    darken(frame, palette, {center_x - 200, center_y - 75, center_x + 200, center_y + 75});
    Image overlay(frame.width, frame.height, 0);
    int y = center_y - fonts.large.height * 3 / 2;
    for (const std::string& line : lines) {
        print(overlay, fonts.large, line, 0, y, fixed_color(16));
        y += fonts.large.height + 1;
    }
    put_overlay(frame.pixels, overlay, palette);
}

}  // namespace funk::sim
