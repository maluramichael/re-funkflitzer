// The performance display (ui/performance.h): its key, the runs that never show it and its two settings. No game data.
#include <utility>

#include "core/settings.h"
#include "re/test.h"
#include "re/vk.h"
#include "ui/performance.h"

using re::perf::Corner;
using re::perf::Level;
using re::test::check;

namespace {

funk::WindowInput ctrl_f11() {
    funk::WindowInput input;
    input.keys.push_back({re::kVkF11, 0, false, true});
    return input;
}

}  // namespace

RE_TEST(performance_ctrl_f11_cycles_and_leaves_the_input) {
    funk::Performance performance(false, false);
    int stored = 0;
    performance.store = [&stored](Level) { ++stored; };
    funk::WindowInput input;
    input.keys = {{re::kVkF11, 0, false, false}, {re::kVkF11, 0, false, true}, {'A', 0, false, true}};
    performance.take_keys(input);
    check(performance.display.level() == Level::Small && stored == 1, "Ctrl+F11: small");
    check(input.keys.size() == 2 && input.keys[0].vk == re::kVkF11 && input.keys[1].vk == 'A',
          "F11 alone and Ctrl+A stay with the game");
    for (const Level want : {Level::Detailed, Level::Off}) {
        input = ctrl_f11();
        performance.take_keys(input);
        check(performance.display.level() == want && input.keys.empty(), "then detailed and off");
    }
    check(stored == 3, "every change is kept");
}

RE_TEST(performance_never_in_unattended_and_autopilot_runs) {
    funk::DisplaySettings settings;
    settings.performance = Level::Detailed;
    for (const auto& [unattended, autopilot] : {std::pair(true, false), std::pair(false, true)}) {
        funk::Performance performance(unattended, autopilot);
        performance.apply(settings);
        funk::WindowInput input = ctrl_f11();
        performance.take_keys(input);
        check(input.keys.size() == 1, "the key is left alone");
        check(performance.display.image(800, 600) == nullptr, "nothing to draw");
    }
    funk::Performance played(false, false);
    played.apply(settings);
    check(played.display.image(800, 600) != nullptr, "a player sees it");
}

RE_TEST(performance_settings_of_the_ini) {
    const funk::Settings none = funk::parse_settings("");
    check(none.display.performance == Level::Off && none.display.performance_corner == Corner::TopRight,
          "off, top right");
    const funk::Settings chosen =
        funk::parse_settings("[display]\nperformance_display = detailed\nperformance_corner = bottom_left\n");
    check(chosen.display.performance == Level::Detailed && chosen.display.performance_corner == Corner::BottomLeft,
          "read from [display]");
}
