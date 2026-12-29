#include "sim/race_hud.h"

#include <cstdio>
#include <cstdlib>
#include <string>

#include "gfx/model_draw.h"

namespace funk::sim {

namespace {

constexpr int kVehicleColors[4] = {11, 15, 10, 12};  // g_vehicleColors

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

// Vehicles::DrawStatus and DrawNames: the names next to the cars, then name, lap and place of the driver in the corner
void draw_status(Image& image, const HudFonts& fonts, const RaceSim& sim, const Vehicle& car,
                 const std::vector<NameTag>& names, bool at_right) {
    for (const NameTag& tag : names) {
        draw_text(image, fonts.small, tag.x, tag.y, tag.name, fixed_color(kVehicleColors[tag.vehicle & 3]));
    }
    const std::uint32_t color = fixed_color(kVehicleColors[car.index & 3]);
    const int x = at_right ? -5 : 5;
    print(image, fonts.name, car.view_name, x, 5, color);
    if (car.is_finished()) return;
    const int laps = sim.race.laps;
    char text[64];
    if (sim.vehicles.size() == 1) {
        std::snprintf(text, sizeof text, "Runde: %u/%d", car.lap + 1, laps);
    } else {
        std::snprintf(text, sizeof text, "Runde: %u/%d  Pos.: %u/%zu", car.lap + 1, laps, car.rank,
                      sim.vehicles.size());
    }
    print(image, fonts.status, text, x, 5 + fonts.name.height - 2, color);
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
    return car.lap + 1 == static_cast<unsigned>(sim.race.laps) && !car.is_finished();
}

void draw_finish(Image& image, const HudFonts& fonts, const Vehicle& car) {
    if (!car.is_finished()) return;
    print(image, fonts.large, "Ziel! Platz " + std::to_string(car.view_rank), 0, image.height / 4, fixed_color(16));
}

// The text on a transparent picture into palette indices; what the texts set is only the 17 fixed colours.
void put_overlay(std::vector<std::uint8_t>& pixels, const Image& overlay, const Palette& palette) {
    std::uint32_t fixed[17];
    std::uint8_t index[17];
    for (int i = 0; i < 17; ++i) {
        fixed[i] = fixed_color(i);
        index[i] = fixed_palette_index(palette, i);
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
                   const std::vector<NameTag>& names, bool text_right) {
    draw_status(image, fonts, sim, car, names, text_right);
    draw_time(image, fonts, sim, in_last_lap(sim, car));
    draw_finish(image, fonts, car);
}

void draw_race_hud(std::vector<std::uint8_t>& pixels, int width, int height, const Palette& palette,
                   const HudFonts& fonts, const RaceSim& sim, const Vehicle& car, const std::vector<NameTag>& names,
                   bool text_right) {
    Image overlay(width, height, 0);
    draw_race_hud(overlay, fonts, sim, car, names, text_right);
    put_overlay(pixels, overlay, palette);
}

void draw_race_texts(Image& image, const HudFonts& fonts, const RaceSim& sim, const RacePicture& picture, bool names) {
    const std::vector<ViewPart> views = picture.parts();
    const auto tags = [&](std::size_t view) { return names ? picture.name_tags(view) : std::vector<NameTag>{}; };
    const auto car = [&](const ViewPart& part) -> const Vehicle& {
        return sim.vehicles[static_cast<std::size_t>(part.vehicle)];
    };
    if (!picture.is_split()) return draw_race_hud(image, fonts, sim, car(views[0]), tags(0), views[0].text_right);

    bool last_lap = false;
    for (std::size_t i = 0; i < views.size(); ++i) {
        const ViewPart& part = views[i];
        last_lap = last_lap || in_last_lap(sim, car(part));
        // a picture of its own cuts the texts at the edges of the view
        Image half(part.width, image.height, 0);
        draw_status(half, fonts, sim, car(part), tags(i), part.text_right);
        draw_finish(half, fonts, car(part));
        for (int y = 0; y < half.height; ++y) {
            for (int x = 0; x < half.width; ++x) {
                const std::uint32_t color = half.at(x, y);
                if ((color >> 24) == 0 || picture.covered(part.left + x, y)) continue;
                image.pixels[static_cast<std::size_t>(y) * image.width + part.left + x] = color;
            }
        }
    }
    draw_time(image, fonts, sim, last_lap);
}

void draw_race_texts(std::vector<std::uint8_t>& pixels, const Palette& palette, const HudFonts& fonts,
                     const RaceSim& sim, const RacePicture& picture, bool names) {
    Image overlay(picture.view_width, picture.view_height, 0);
    draw_race_texts(overlay, fonts, sim, picture, names);
    put_overlay(pixels, overlay, palette);
}

}  // namespace funk::sim
