#include "sim/race_hud.h"

#include <cstdio>
#include <cstdlib>
#include <string>

#include "gfx/model_draw.h"

namespace funk::sim {

namespace {

constexpr int kVehicleColors[4] = {11, 15, 10, 12};  // g_vehicleColors

std::uint8_t palette_index(const Palette& palette, int fixed) {
    const std::uint32_t color = fixed_color(fixed);
    return static_cast<std::uint8_t>(find_color(palette, (color >> 16) & 0xff, (color >> 8) & 0xff, color & 0xff));
}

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

}  // namespace

void draw_race_map(Surface& view, const IndexedImage& map, const RaceSim& sim, const Camera& camera,
                   const Palette& palette, int backdrop_width, int backdrop_height) {
    // the corner of the whole map; a frame is cut to its content, its origin says where
    const int left = view.width - 133, top = view.height - 101;
    view.stipple = true;
    view.draw(map, left + map.origin_x, top + map.origin_y);
    view.stipple = false;

    const std::uint8_t edge = palette_index(palette, 0);
    for (const Vehicle& v : sim.vehicles) {
        LinePoint point;
        if (!camera.project_point(v.position, 0, 0, point)) continue;  // scroll 0: a pixel of the backdrop
        const int x = point.x * 128 / backdrop_width + left;
        const int y = point.y * 96 / backdrop_height + top;
        if (x - 2 < 0 || x + 2 >= view.width || y - 2 < 0 || y + 2 >= view.height) continue;
        // 5 x 5: the colour of the car inside a black edge
        const std::uint8_t color = palette_index(palette, kVehicleColors[v.index & 3]);
        for (int dy = -2; dy <= 2; ++dy) {
            for (int dx = -2; dx <= 2; ++dx)
                view.at(x + dx, y + dy) = std::abs(dx) < 2 && std::abs(dy) < 2 ? color : edge;
        }
    }
}

void draw_race_hud(Image& image, const HudFonts& fonts, const RaceSim& sim, const Vehicle& car,
                   const std::vector<NameTag>& names) {
    for (const NameTag& tag : names) {
        draw_text(image, fonts.small, tag.x, tag.y, tag.name, fixed_color(kVehicleColors[tag.vehicle & 3]));
    }
    const std::uint32_t color = fixed_color(kVehicleColors[car.index & 3]);
    const std::uint32_t white = fixed_color(16);
    const int line_height = fonts.name.height - 2;
    print(image, fonts.name, car.view_name, 5, 5, color);
    if (!car.is_finished()) {
        const int laps = sim.race.laps;
        char text[64];
        if (sim.vehicles.size() == 1) {
            std::snprintf(text, sizeof text, "Runde: %u/%d", car.lap + 1, laps);
        } else {
            std::snprintf(text, sizeof text, "Runde: %u/%d  Pos.: %u/%zu", car.lap + 1, laps, car.rank,
                          sim.vehicles.size());
        }
        print(image, fonts.status, text, 5, 5 + line_height, color);
    }

    const int center = (image.width - text_width(fonts.status, "Time: 00:00")) / 2;
    print(image, fonts.status, clock_text(sim.race_time), center + 7, 5, white);
    const bool blink = (sim.frames >> 4) & 1;
    if (blink && car.lap + 1 == static_cast<unsigned>(sim.race.laps) && !car.is_finished()) {
        print(image, fonts.status, "Letzte Runde", (image.width - text_width(fonts.status, "Letzte Runde")) / 2,
              fonts.status.height + 6, white);
    }

    if (car.is_finished()) {
        print(image, fonts.large, "Ziel! Platz " + std::to_string(car.view_rank), 0, image.height / 4, white);
    }
}

void draw_race_hud(std::vector<std::uint8_t>& pixels, int width, int height, const Palette& palette,
                   const HudFonts& fonts, const RaceSim& sim, const Vehicle& car, const std::vector<NameTag>& names) {
    // The text goes onto a transparent picture first; what it sets is only the 17 fixed colours.
    Image overlay(width, height, 0);
    draw_race_hud(overlay, fonts, sim, car, names);
    std::uint32_t fixed[17];
    std::uint8_t index[17];
    for (int i = 0; i < 17; ++i) {
        fixed[i] = fixed_color(i);
        index[i] = static_cast<std::uint8_t>(
            find_color(palette, (fixed[i] >> 16) & 0xff, (fixed[i] >> 8) & 0xff, fixed[i] & 0xff));
    }
    for (std::size_t i = 0; i < overlay.pixels.size() && i < pixels.size(); ++i) {
        if ((overlay.pixels[i] >> 24) == 0) continue;
        for (int c = 0; c < 17; ++c) {
            if (overlay.pixels[i] == fixed[c]) {
                pixels[i] = index[c];
                break;
            }
        }
    }
}

}  // namespace funk::sim
