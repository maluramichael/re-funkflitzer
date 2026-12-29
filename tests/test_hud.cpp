// The text over the race picture: the game's fonts, drawn like Font::DrawChar and Messages::Print.
#include <filesystem>
#include <fstream>
#include <set>

#include "flow/prefs.h"
#include "flow/tracks.h"
#include "gfx/hud.h"
#include "gfx/model_draw.h"
#include "re/test.h"
#include "sim/race_hud.h"
#include "sim/race_sim.h"
#include "video_race_picture.h"
#include "world/track.h"
#ifndef _WIN32
#include "sdl_race.h"
#endif

using re::test::check;

RE_TEST_DATA(hud_draws_with_the_game_fonts) {
    funk::HudFonts fonts;
    std::string error;
    check(fonts.load(game_dir + "/Data", error), "load: " + error);

    // the width is the sum of the character widths plus height / 8 for the shadow
    int a = 0, b = 0;
    fonts.status.glyph('A', a);
    fonts.status.glyph('B', b);
    check(funk::text_width(fonts.status, "AB") == a + b + (fonts.status.height >> 3), "width of AB");
    check(funk::text_width(fonts.status, "") == fonts.status.height >> 3, "width of nothing is the shadow");

    // a text sets pixels of its colour and black shadow pixels, and nothing outside its box
    funk::Image image(200, 60, 0xFF123456u);
    funk::draw_text(image, fonts.status, 10, 10, "Zeit", 0xFFFFFFFFu);
    int white = 0, black = 0, outside = 0;
    const int width = funk::text_width(fonts.status, "Zeit");
    for (int y = 0; y < image.height; ++y) {
        for (int x = 0; x < image.width; ++x) {
            const std::uint32_t p = image.at(x, y);
            const bool inside = x >= 10 && x < 10 + width && y >= 10 && y < 10 + fonts.status.height;
            if (p == 0xFFFFFFFFu)
                ++white;
            else if (p == 0xFF000000u)
                ++black;
            else if (p != 0xFF123456u)
                ++outside;
            if (!inside && p != 0xFF123456u) ++outside;
        }
    }
    check(white > 20 && black > 5 && outside == 0, "white " + std::to_string(white) + ", black " +
                                                       std::to_string(black) + ", outside " + std::to_string(outside));

    // Messages::Print: 0 centres, a negative value counts from the right edge
    funk::Image centred(200, 60, 0xFF123456u), right(200, 60, 0xFF123456u);
    funk::print(centred, fonts.status, "Zeit", 0, 5, 0xFFFFFFFFu);
    funk::print(right, fonts.status, "Zeit", -5, 5, 0xFFFFFFFFu);
    auto first_white = [](const funk::Image& i) {
        for (int x = 0; x < i.width; ++x)
            for (int y = 0; y < i.height; ++y)
                if (i.at(x, y) == 0xFFFFFFFFu) return x;
        return -1;
    };
    check(first_white(centred) >= (200 - width) / 2 && first_white(centred) < (200 - width) / 2 + 6, "centred");
    check(first_white(right) >= 200 - width - 5 && first_white(right) < 200 - width - 5 + 6, "from the right edge");
}

// Vehicles::DrawNames: every car carries the driver's name at its right, the own one blinks until the start.
RE_TEST_DATA(race_names_next_to_the_cars) {
    funk::sim::SimOptions options;
    options.game_dir = game_dir;
    options.seed = 0x00dc046e;
    options.vehicle_count = 4;
    funk::sim::RaceSim sim;
    std::string error;
    check(sim.load(options, error), "load: " + error);
    funk::Track track;
    check(funk::load_track(game_dir + "/Data", sim.track_name, track, error), "track: " + error);
    funk::sim::RacePicture picture(sim, track, game_dir + "/Data");
    picture.settle();

    sim.running = true;
    const auto tags = picture.name_tags();
    check(tags.size() == 4, "a name for every car: " + std::to_string(tags.size()));
    for (const funk::sim::NameTag& t : tags) {
        check(t.name == sim.vehicles[static_cast<std::size_t>(t.vehicle)].view_name, "name " + t.name);
        if (t.vehicle != static_cast<int>(sim.player())) continue;
        // the camera holds the own car in the middle of the view (the start is away from the backdrop's edges)
        check(std::abs(t.x - 400) < 100 && std::abs(t.y - 300) < 100,
              "own name at " + std::to_string(t.x) + "," + std::to_string(t.y));
    }
    sim.running = false;
    sim.frames = 0;
    check(picture.name_tags().size() == 3, "the own name is off in this half of the blink");
    sim.frames = 16;
    check(picture.name_tags().size() == 4, "and on in the other");
}

#ifndef _WIN32
// The picture of -shot follows the option 'Namen'; that of the race window is in test_race_loop.cpp.
RE_TEST_DATA(sdl_race_frame_follows_the_names_option) {
    funk::HudFonts fonts;
    std::string error;
    check(fonts.load(game_dir + "/Data", error), "fonts: " + error);
    funk::sim::SimOptions options;
    options.game_dir = game_dir;
    options.seed = 0x00dc046e;
    options.vehicle_count = 4;
    funk::sim::RaceSim sim;
    check(sim.load(options, error), "load: " + error);
    funk::Track track;
    check(funk::load_track(game_dir + "/Data", sim.track_name, track, error), "track: " + error);
    funk::sim::RacePicture picture(sim, track, game_dir + "/Data");
    picture.settle();
    for (int step = 0; step < 100; ++step) {
        sim.step();
        picture.follow();
    }

    const funk::Image with = funk::race_frame(picture, track, &fonts, sim, true);
    const funk::Image without = funk::race_frame(picture, track, &fonts, sim, false);
    check(with.pixels != without.pixels, "the names change the picture");

    const funk::Image bare = funk::race_frame(picture, track, nullptr, sim, true);
    funk::Image expected = bare;
    funk::sim::draw_race_texts(expected, fonts, sim, picture, false);
    check(without.pixels == expected.pixels, "names off: the other texts, no names");
    check(bare.pixels != without.pixels, "no fonts: no text");
}
#endif

// The race of the Windows program draws its picture as palette indices: the status text has to land in them, in the
// colours of the 32-bit picture, and leave everything else alone.
RE_TEST_DATA(hud_race_text_in_the_indexed_picture) {
    funk::HudFonts fonts;
    std::string error;
    check(fonts.load(game_dir + "/Data", error), "fonts: " + error);
    funk::sim::SimOptions options;
    options.game_dir = game_dir;
    options.seed = 0x00dc046e;
    funk::sim::RaceSim sim;
    check(sim.load(options, error), "load: " + error);
    funk::Track track;
    check(funk::load_track(game_dir + "/Data", sim.track_name, track, error), "track: " + error);

    const int w = 800, h = 600;
    const std::uint8_t background = 100;
    std::vector<std::uint8_t> pixels(static_cast<std::size_t>(w) * h, background);
    funk::sim::draw_race_hud(pixels, w, h, track.palette, fonts, sim, sim.vehicles[sim.player()]);

    funk::Image overlay(w, h, 0);
    funk::sim::draw_race_hud(overlay, fonts, sim, sim.vehicles[sim.player()]);
    int changed = 0, wrong = 0;
    std::set<int> used;
    for (std::size_t i = 0; i < pixels.size(); ++i) {
        const bool set = (overlay.pixels[i] >> 24) != 0;
        if (set) {
            ++changed;
            used.insert(pixels[i]);
            const std::uint32_t rgb = track.palette[pixels[i]] & 0xffffffu;
            const int index = funk::find_color(track.palette, (overlay.pixels[i] >> 16) & 0xff,
                                               (overlay.pixels[i] >> 8) & 0xff, overlay.pixels[i] & 0xff);
            if (pixels[i] != index || rgb != (track.palette[index] & 0xffffffu)) ++wrong;
        } else if (pixels[i] != background) {
            ++wrong;
        }
    }
    check(changed > 200, "the text sets pixels: " + std::to_string(changed));
    check(wrong == 0, "every pixel is the palette entry of its colour: " + std::to_string(wrong) + " wrong");
    check(used.size() >= 2, "text colour and shadow");
}

// A video shows the race like the window: the texts are on its picture, not only the track.
RE_TEST_DATA(hud_video_race_picture_has_the_texts) {
    funk::HudFonts fonts;
    std::string error;
    check(fonts.load(game_dir + "/Data", error), "fonts: " + error);
    funk::sim::SimOptions options;
    options.game_dir = game_dir;
    options.seed = 0x00dc046e;
    funk::sim::RaceSim sim;
    check(sim.load(options, error), "load: " + error);
    funk::Track track;
    check(funk::load_track(game_dir + "/Data", sim.track_name, track, error), "track: " + error);
    funk::sim::RacePicture picture(sim, track, game_dir + "/Data");
    picture.settle();
    const std::vector<std::uint8_t> with = funk::video_race_picture(picture, sim, track.palette, fonts, false);
    const std::vector<std::uint8_t> without = picture.render().pixels;

    check(with.size() == without.size(), "same size");
    int changed = 0;
    for (std::size_t y = 0; y < 60; ++y) {  // the name, lap and place at the top left, the time at the top
        for (std::size_t x = 0; x < 800; ++x) changed += with[y * 800 + x] != without[y * 800 + x];
    }
    check(changed > 200, "texts at the top: " + std::to_string(changed));
}

// Vehicles::DrawMap: the track map at the bottom right with a dot per car, off with showMap=0.
RE_TEST_DATA(race_track_map) {
    funk::sim::SimOptions options;
    options.game_dir = game_dir;
    options.seed = 0x00dc046e;
    options.vehicle_count = 4;
    funk::sim::RaceSim sim;
    std::string error;
    check(sim.load(options, error), "load: " + error);
    funk::Track track;
    check(funk::load_track(game_dir + "/Data", sim.track_name, track, error), "track: " + error);
    funk::sim::RacePicture picture(sim, track, game_dir + "/Data");
    picture.settle();
    const funk::Surface with = picture.render();
    picture.show_map = false;
    const funk::Surface without = picture.render();

    int changed = 0, outside = 0;
    for (int y = 0; y < with.height; ++y) {
        for (int x = 0; x < with.width; ++x) {
            if (with.at(x, y) == without.at(x, y)) continue;
            ++changed;
            if (x < 800 - 133 - 2 || x >= 800 - 5 + 2 || y < 600 - 101 - 2 || y >= 600 - 5 + 2) ++outside;
        }
    }
    check(changed > 500 && outside == 0, "changed " + std::to_string(changed) + ", outside " + std::to_string(outside));

    // the last car's dot is on top: 5 x 5, its colour inside a black edge, where the car is on the track
    funk::Camera camera;
    camera.set_model(track.model, track.backdrop.width, track.backdrop.height);
    funk::LinePoint point;
    check(camera.project_point(sim.vehicles[3].position, 0, 0, point), "the car is in front of the camera");
    const int cx = point.x * 128 / track.backdrop.width + 800 - 133;
    const int cy = point.y * 96 / track.backdrop.height + 600 - 101;
    const std::uint32_t red = funk::fixed_color(12);  // g_vehicleColors[3]
    const int color = funk::find_color(track.palette, (red >> 16) & 0xff, (red >> 8) & 0xff, red & 0xff);
    const int black = funk::find_color(track.palette, 0, 0, 0);
    int wrong = 0;
    for (int dy = -2; dy <= 2; ++dy) {
        for (int dx = -2; dx <= 2; ++dx) {
            const bool edge = dx == -2 || dx == 2 || dy == -2 || dy == 2;
            if (with.at(cx + dx, cy + dy) != (edge ? black : color)) ++wrong;
        }
    }
    check(wrong == 0, "the dot at " + std::to_string(cx) + "," + std::to_string(cy) + ": " + std::to_string(wrong));

    // showMap in [Prefs], on unless the ini says otherwise
    const std::string dir = (std::filesystem::temp_directory_path() / "funk_showmap").string();
    std::filesystem::create_directories(dir);
    check(funk::Prefs::load(dir).show_map == 1, "on by default");
    std::ofstream(dir + "/RCRacers.ini") << "[Prefs]\r\nshowMap=0\r\n";
    check(funk::Prefs::load(dir).show_map == 0, "off by the ini");
    std::filesystem::remove_all(dir);
}
