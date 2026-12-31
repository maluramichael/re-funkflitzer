// The sound as the game plays it, on the game's data and without a device: the places the sounds come from, the sounds
// of the menus and the results.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <map>
#include <string>
#include <thread>
#include <vector>

#include "audio/sound_system.h"
#include "flow/race_setup.h"
#include "re/test.h"
#include "re/win32/audio_output.h"
#include "ui/menu_flow.h"

using funk::audio::SoundCommand;
using re::test::check;

namespace {

int peak_of(funk::audio::SoundSystem& system, std::size_t frames) {
    std::vector<std::int16_t> out(frames * 2);
    system.mix(out.data(), frames);
    int peak = 0;
    for (const std::int16_t s : out) peak = std::max(peak, std::abs(static_cast<int>(s)));
    return peak;
}

// Moves the pointer over the control, presses and releases, then lets the page run until it goes on (or 400 steps).
std::string click(funk::ui::MenuFlow& flow, int id) {
    const std::string before = flow.page();
    const int races = flow.races();
    funk::ui::Control* c = flow.current().page().find(id);
    if (c == nullptr) return "no control " + std::to_string(id) + " on " + before;
    funk::ui::MouseState over;
    over.x = c->x + c->width / 2;
    over.y = c->y + c->height / 2;
    flow.step(over);
    over.buttons = 2;
    flow.step(over);
    over.buttons = 0;
    for (int i = 0; i < 400 && flow.page() == before && flow.races() == races && !flow.quit(); ++i) flow.step(over);
    return flow.page();
}

bool has(const funk::audio::SoundCommands& commands, SoundCommand::Kind kind, int sound) {
    return std::any_of(commands.begin(), commands.end(),
                       [&](const SoundCommand& c) { return c.kind == kind && c.sound == sound; });
}

}  // namespace

RE_TEST_DATA(sound_system_plays_the_sounds_of_the_game_files) {
    funk::audio::SoundSystem system(game_dir, funk::audio::Volumes{});
    check(peak_of(system, 4410) == 0, "silent at first");

    // an announcer line from main.rbx, then the sound of the track from its archive
    SoundCommand ready;
    ready.sound = 0xc81;
    system.apply({ready});
    check(peak_of(system, 22050) > 500, "the announcer is heard");
    check(!system.announcer_done() || peak_of(system, 44100) == 0, "and it ends");

    system.begin_race("FROGPOND", 4003);
    SoundCommand track;
    track.sound = 3507;
    system.apply({track});
    check(peak_of(system, 22050) > 0, "a sound only the archive of the track has");
    system.end_race(false);
    system.apply({track});
    check(peak_of(system, 22050) == 0, "gone with the track");

    // a menu sound from RCRacers.tbv through an animation frame command
    SoundCommand click;
    click.kind = SoundCommand::Kind::device_play;
    click.sound = 3801;
    click.priority = 1;
    system.apply({click});
    check(peak_of(system, 11025) > 0, "a sound of the volume");
}

RE_TEST_DATA(menu_flow_asks_for_the_music_and_sounds_of_the_results) {
    funk::ui::Resources resources;
    std::string error;
    check(resources.open(game_dir, error), "open: " + error);
    resources.sound.enabled = true;
    funk::Session session(game_dir, "");
    session.random.seed(1);
    funk::StubRaceRunner runner;
    funk::ui::MenuFlow flow(resources, session, runner);
    flow.start();
    check(has(resources.sound.commands, SoundCommand::Kind::music, 10), "the main menu plays the menu music");
    resources.sound.commands.clear();

    click(flow, 0x837);
    click(flow, 0x70c);
    click(flow, 0x9ce);
    click(flow, 0xa2f);
    resources.sound.commands.clear();
    check(click(flow, 0xa98) == "race_results.tbi", "the race ran");
    // the place of the human decides: a cheer and the cup sound, a groan, or only the music of the results
    const funk::audio::SoundCommands& results = resources.sound.commands;
    const bool cheer = has(results, SoundCommand::Kind::start, 0xbc3);
    const bool groan = has(results, SoundCommand::Kind::start, 0xbc4);
    const bool music = has(results, SoundCommand::Kind::music, 11);
    check(cheer || groan || music, "the results sound");
    check(cheer == has(results, SoundCommand::Kind::music_after, 11) || groan, "a cheer is followed by the music");
    // the track of the race is UNDERCON, the second of the cups
    check(!cheer || has(results, SoundCommand::Kind::start, 0xcd2), "a cheer names the track");

    resources.sound.commands.clear();
    check(click(flow, 0x8fd) == "MainMenu.tbi", "back in the main menu");
    check(has(resources.sound.commands, SoundCommand::Kind::stop_all, 0), "leaving the results stops every sound");
    check(has(resources.sound.commands, SoundCommand::Kind::music, 10), "and the menu music is back");
}

// The sound commands of an animation frame run when the frame comes up, not at every redraw.
RE_TEST_DATA(menu_buttons_play_their_sounds_once_per_frame) {
    funk::ui::Resources resources;
    std::string error;
    check(resources.open(game_dir, error), "open: " + error);
    resources.sound.enabled = true;
    funk::Session session(game_dir, "");
    funk::StubRaceRunner runner;
    funk::ui::MenuFlow flow(resources, session, runner);
    flow.start();
    funk::ui::Control* c = flow.current().page().find(0x837);
    check(c != nullptr, "the first choice");
    funk::ui::Canvas canvas(flow.current().width(), flow.current().height());
    flow.current().draw(canvas);
    resources.sound.commands.clear();

    funk::ui::MouseState over;
    over.x = c->x + c->width / 2;
    over.y = c->y + c->height / 2;
    for (int i = 0; i < 5; i++) {
        flow.step(over);
        flow.current().draw(canvas);
    }
    const auto plays = [&] {
        return std::count_if(resources.sound.commands.begin(), resources.sound.commands.end(),
                             [](const SoundCommand& s) { return s.kind == SoundCommand::Kind::device_play; });
    };
    check(plays() >= 1, "the pointer on a button plays a sound");
    const auto once = plays();
    for (int i = 0; i < 5; i++) {
        flow.step(over);
        flow.current().draw(canvas);
    }
    check(plays() == once, "and not again while the button stays as it is");
}

// In background mode no device is opened, yet the mix is pulled at the pace of the clock (the intro film times itself
// by it).
RE_TEST(audio_output_pulls_silently_in_background_mode) {
    std::atomic<std::size_t> pulled{0};
    {
        const re::win32::AudioOutput output(
            funk::audio::kMixRate, [&pulled](std::int16_t*, std::size_t n) { pulled += n; },
            re::AudioOutputOptions{"FUNKFLITZER_BACKGROUND"});
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        check(!output.has_output(), "no device");
    }
    const std::size_t frames = pulled;
    // half a second at 44100 Hz, with room for a slow machine
    check(frames > 11000 && frames < 30000, "as much as half a second holds: " + std::to_string(frames));
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    check(pulled == frames, "nothing after the output is gone");
}
