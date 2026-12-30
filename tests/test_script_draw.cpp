// The sprites and props of the track scripts in the race picture (sim/script_draw).
#include <algorithm>
#include <string>
#include <vector>

#include "re/test.h"
#include "sim/race_picture.h"
#include "sim/race_sim.h"
#include "sim/script_draw.h"
#include "world/track.h"

using funk::sim::SpriteLayers;
using re::test::check;

namespace {

// One computer car on `name`, and the picture that follows it.
struct Race {
    funk::sim::RaceSim sim;
    funk::Track track;
    std::string error;
    std::string data_dir;

    Race(const std::string& game_dir, const std::string& name) : data_dir(game_dir + "/Data") {
        funk::sim::SimOptions options;
        options.game_dir = game_dir;
        options.track = name;
        options.seed = 0x00dc046e;
        if (sim.load(options, error)) funk::load_track(data_dir, name, track, error);
        check(error.empty(), name + ": " + error);
    }
};

// Pixels that change when the script shows neither sprites nor props.
int pixels_of_the_script(Race& race, funk::sim::RacePicture& picture) {
    const std::vector<std::uint8_t> with = picture.render().pixels;
    const auto sprites = race.sim.script.sprites;
    const auto props = race.sim.script.props;
    for (auto& sprite : race.sim.script.sprites) sprite.flags &= ~2u;
    for (auto& prop : race.sim.script.props) prop.flags &= ~1u;
    const std::vector<std::uint8_t> without = picture.render().pixels;
    race.sim.script.sprites = sprites;
    race.sim.script.props = props;
    int changed = 0;
    for (std::size_t i = 0; i < with.size(); ++i) changed += with[i] != without[i];
    return changed;
}

}  // namespace

// The comb sort of the original (0x00415b40) does not keep the order of equal layers. Recordings of the original draw
// the sprites 3, 2, 1 on ULTIMATE and 8, 3, 6, 7, 9, 10 of the eleven on MINIGOLF.
RE_TEST(race_picture_sorts_the_sprites_like_the_original) {
    const auto order_of = [](const std::vector<int>& layers) {
        std::vector<funk::sim::ScriptSprite> sprites(1);  // entry 0 is not used
        for (const int layer : layers) {
            sprites.emplace_back();
            sprites.back().layer = layer;
        }
        return funk::sim::sprite_order(sprites);
    };
    check(order_of({-1, 0, 0}) == std::vector<std::size_t>({3, 2, 1}), "ULTIMATE");
    std::vector<std::size_t> minigolf = order_of({-1, -1, 1, -1, 1, -1, -1, 1, -1, -1, -1});
    check(minigolf.size() == 11, "every sprite once");
    for (const std::size_t hidden : {1, 2, 4, 5, 11}) {
        minigolf.erase(std::remove(minigolf.begin(), minigolf.end(), hidden), minigolf.end());
    }
    check(minigolf == std::vector<std::size_t>({8, 3, 6, 7, 9, 10}), "MINIGOLF, the ones shown");
    check(order_of({}).empty(), "a track without sprites");
    check(funk::sim::sprite_order({}).empty(), "a script without a table");
}

// HAUNTED: the original shows the six sprites 144 to 154 above the cars from the start, a mask belongs to 156 and 162.
RE_TEST_DATA(race_picture_draws_the_sprites_of_the_script) {
    Race race(game_dir, "HAUNTED");
    if (!race.error.empty()) return;
    funk::sim::RacePicture picture(race.sim, race.track, race.data_dir);
    picture.settle();
    funk::Assets assets(race.data_dir);
    bool masked = false;
    for (int step = 0; step < 2400; ++step) {
        race.sim.step();
        picture.follow();
        if (step % 100 != 99) continue;
        funk::DrawList below;
        funk::DrawList above;
        append_sprite_calls(race.sim, assets, SpriteLayers::below, below);
        append_sprite_calls(race.sim, assets, SpriteLayers::above, above);
        check(above.calls.size() == 6, "above the cars: " + std::to_string(above.calls.size()));
        for (const funk::DrawCall& c : below.calls) {
            masked = masked || (c.entry == "file0156.bmx" && c.mask_entry == "file0157.zbx" && !c.mask_archive.empty());
        }
        if (step == 599) {
            const int changed = pixels_of_the_script(race, picture);
            check(changed > 1000, "pixels of the sprites: " + std::to_string(changed));
        }
    }
    check(masked, "the sprite with a mask is shown below the cars");
}

// Sprite::Draw, 0x004156c0: with "Animationen" off the sprites with flag 4 are not drawn.
RE_TEST_DATA(race_picture_leaves_out_the_ambient_sprites_when_off) {
    int ambient = 0;
    for (const char* track : {"BACKYARD", "FROGPOND", "HAUNTED", "MINIGOLF", "ULTIMATE"}) {
        Race race(game_dir, track);
        if (!race.error.empty()) return;
        for (int step = 0; step < 600; ++step) race.sim.step();
        funk::Assets assets(race.data_dir);
        funk::DrawList on;
        funk::DrawList off;
        for (const SpriteLayers layers : {SpriteLayers::below, SpriteLayers::above}) {
            append_sprite_calls(race.sim, assets, layers, on);
        }
        off = on;
        funk::sim::remove_ambient_sprites(off);
        const auto marked = std::count_if(on.calls.begin(), on.calls.end(), [](const auto& c) { return c.flags & 4; });
        ambient += static_cast<int>(marked);
        check(off.calls.size() + marked == on.calls.size(), std::string(track) + ": the others stay");
        check(std::none_of(off.calls.begin(), off.calls.end(), [](const auto& c) { return c.flags & 4; }),
              std::string(track) + ": no ambient sprite");
    }
    check(ambient > 0, "the tracks have ambient sprites");
}

// FROGPOND shows its prop, fixed to a part of the track, only now and then.
RE_TEST_DATA(race_picture_draws_the_prop_of_frogpond) {
    Race race(game_dir, "FROGPOND");
    if (!race.error.empty()) return;
    const auto shown = [&] {
        const auto& props = race.sim.script.props;
        return std::any_of(props.begin(), props.end(), [](const auto& p) { return (p.flags & 1) && p.frame > 0; });
    };
    funk::Assets assets(race.data_dir);
    funk::DrawList list;
    append_prop_calls(race.sim, assets, list);
    check(list.calls.empty(), "nothing at the start");
    for (int step = 0; step < 6000 && !shown(); ++step) race.sim.step();
    check(shown(), "the script shows it");
    append_prop_calls(race.sim, assets, list);
    check(!list.calls.empty(), "a draw call per part of its model");
    if (list.calls.empty()) return;
    const funk::DrawCall& call = list.calls.front();
    check(call.entry == "file0394.mod" && call.texture_entry == "file0395.bmx" && call.transparent,
          "model and texture");

    funk::sim::RacePicture picture(race.sim, race.track, race.data_dir);
    funk::Camera camera;
    camera.set_model(race.track.model, race.track.backdrop.width, race.track.backdrop.height);
    funk::LinePoint at;
    check(camera.project_point(call.transform.position, 0, 0, at), "in front of the camera");
    picture.scroll[0] = {std::clamp(at.x - 400, 0, race.track.backdrop.width - 800),
                         std::clamp(at.y - 300, 0, race.track.backdrop.height - 600)};
    for (auto& sprite : race.sim.script.sprites) sprite.flags &= ~2u;
    const int changed = pixels_of_the_script(race, picture);
    check(changed > 20, "pixels of the prop: " + std::to_string(changed));
}
