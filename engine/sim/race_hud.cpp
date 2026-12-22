#include "sim/race_hud.h"

#include <cstdio>
#include <string>

#include "gfx/model_draw.h"

namespace funk::sim {

namespace {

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

void draw_race_hud(Image& image, const HudFonts& fonts, const RaceSim& sim, const Vehicle& car,
                   const std::vector<NameTag>& names) {
    static const int kVehicleColors[4] = {11, 15, 10, 12};  // g_vehicleColors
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
