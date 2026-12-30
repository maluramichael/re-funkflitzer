#include "flow_record.h"

#include <algorithm>
#include <string>
#include <vector>

#include "audio/sound_system.h"
#include "caption.h"
#include "data/font.h"
#include "data/resblock.h"
#include "flow/session.h"
#include "gfx/image.h"
#include "gfx/letterbox.h"
#include "gfx/view.h"
#include "re/log.h"
#include "re/video_recorder.h"
#include "record_sound.h"
#include "sim/race_picture.h"
#include "sim/race_runner.h"
#include "sim/race_sim.h"
#include "ui/canvas.h"
#include "ui/menu_flow.h"
#include "ui/menu_screen.h"
#include "ui/resources.h"
#include "video_race_picture.h"
#include "world/track.h"

namespace funk {

namespace {

constexpr int kWidth = 1920;
constexpr int kHeight = 1080;

// The video: a picture for 60 of the 62.5 logic steps of a second, the caption in the upper right corner.
class Recording {
public:
    bool open(const std::string& game_dir, const std::string& out, audio::SoundSystem* sound,
              audio::SoundLog* menu_sound) {
        sound_ = sound;
        menu_sound_ = menu_sound;
        std::string error;
        ResBlock block;
        if (!block.load(game_dir + "/Data/main.rbx") || !read_font(block.find("font1.fnx"), font_, error)) {
            re::log_line("record: font1.fnx: %s", error.c_str());
            return false;
        }
        re::VideoFormat format;
        format.width = kWidth;
        format.height = kHeight;
        format.fps = 60;
        format.audio_rate = audio::kMixRate;
        if (!recorder_.open(out, format)) {
            re::log_line("record: %s", recorder_.error().c_str());
            return false;
        }
        return true;
    }
    // What the logic step asked of the sound (the race's own commands).
    void sound(const audio::SoundCommands& commands) {
        if (sound_) sound_->apply(commands);
    }
    audio::SoundSystem* sound() { return sound_; }
    // Once per logic step; `draw` makes the 1920x1080 picture when the step is a picture of the video. The sound of the
    // picture is what has been asked of it until now, the sounds of the menu's animation frames included (they come
    // with the drawing).
    template <typename Draw>
    bool step(const std::string& caption, Draw draw) {
        flush_menu_sound();
        if (!pacer_.step()) return true;
        Image image = draw();
        flush_menu_sound();
        draw_caption(image, font_, caption, kWidth - 24, 16, kHeight / 480);
        std::vector<std::int16_t> pairs;
        if (sound_) pairs = sound_of_picture(recorder_, *sound_);
        return recorder_.frame(image.pixels.data(), image.pixels.size() * 4, sound_ ? pairs.data() : nullptr);
    }
    bool finish() { return recorder_.finish(); }
    long long frames() const { return recorder_.frames(); }

private:
    void flush_menu_sound() {
        if (sound_ && menu_sound_ && !menu_sound_->commands.empty()) sound_->apply(menu_sound_->take());
    }

    audio::SoundSystem* sound_ = nullptr;
    audio::SoundLog* menu_sound_ = nullptr;
    BitmapFont font_;
    re::VideoRecorder recorder_;
    re::VideoPacer pacer_{62.5 / 60.0};
};

// A small white arrow with a black edge where the pointer is, in page pixels.
void draw_pointer(Image& image, int x, int y) {
    for (int row = 0; row < 14; row++) {
        for (int col = 0; col <= row / 2 + 1; col++) {
            const int px = x + col;
            const int py = y + row;
            if (px < 0 || py < 0 || px >= image.width || py >= image.height) continue;
            const bool edge = col == 0 || col == row / 2 + 1 || row == 13;
            image.pixels[static_cast<std::size_t>(py) * image.width + px] = edge ? 0xFF000000u : 0xFFFFFFFFu;
        }
    }
}

// The race of the flow in the video, the human car steered by the computer driver.
class RecordRaceRunner : public RaceRunner {
public:
    RecordRaceRunner(Recording& recording, std::string game_dir, std::uint32_t seed)
        : recording_(recording), game_dir_(std::move(game_dir)), seed_(seed) {}

    RaceResult run(const RaceSetup& setup) override {
        std::string error;
        Track track;
        sim::RaceSim race;
        if (!load_track(game_dir_ + "/Data", setup.track, track, error) ||
            !race.load(sim::options_for(setup, game_dir_, seed_, true), error)) {
            re::log_line("record: race %s: %s", setup.track.c_str(), error.c_str());
            failed = true;
            return {};
        }
        // the track as far and the cars as big as the game shows them in a window of the video's size
        const RaceView view = race_view(kWidth, kHeight, track.backdrop.width, track.backdrop.height, 1.0f);
        // GammaOffset of game.ini: tenths of the slider per track
        apply_gamma(track.palette, setup.gamma + race.game_ini.get_int("GammaOffset", race.track_name, 0) * 10);
        sim::RacePicture picture(race, track, game_dir_ + "/Data", view.width, view.height);
        picture.show_map = setup.show_map;
        picture.flip_view = setup.flip_view;
        picture.show_ambient(setup.ambient);
        picture.settle();
        HudFonts fonts;
        if (!fonts.load(game_dir_ + "/Data", error)) {
            re::log_line("record: race %s: %s", setup.track.c_str(), error.c_str());
            failed = true;
            return {};
        }
        begin_race_sound(race, picture, setup.track);
        int tail = 0;
        for (int step = 0; step < 63 * 60 * 3 * (race.race.laps + 1) && tail < 3 * 63; step++) {
            if (race.is_over()) {
                tail++;
            } else {
                race.step();
                recording_.sound(race.sound.take());
            }
            if (step % 625 == 0) {
                for (const sim::Vehicle& v : race.vehicles) {
                    re::log_line("record: step %d %s lap %u waypoint %d at %.1f %.1f", step, v.view_name.c_str(), v.lap,
                                 v.waypoint, v.position.x, v.position.y);
                }
            }
            picture.follow();
            // no caption: lap and place are in the picture, in the corner of the captions
            const bool ok = recording_.step("", [&] {
                return enlarge_view(video_race_picture(picture, race, track.palette, fonts, setup.show_names), view,
                                    track.palette, kWidth, kHeight);
            });
            if (!ok) {
                failed = true;
                return {};
            }
        }
        for (const sim::Vehicle& v : race.vehicles) {
            re::log_line("record: %s place %d time %d laps %u", v.view_name.c_str(), v.view_rank, v.view_time,
                         v.view_laps);
        }
        if (audio::SoundSystem* sound = recording_.sound()) sound->end_race(false);
        return sim::result_of(race, race.is_over());
    }

    bool failed = false;

private:
    void begin_race_sound(sim::RaceSim& race, const sim::RacePicture& picture, const std::string& track) {
        audio::SoundSystem* sound = recording_.sound();
        if (!sound) return;
        race.sound.enabled = true;
        race.sound.loudness = [&picture](float x, float y, float z) { return picture.loudness(Vec3{x, y, z}); };
        race.sound.announcer_done = [sound] { return sound->announcer_done(); };
        sound->begin_race(track, race.game_ini.get_int(race.track_name, "MusicID", 0));
        sound->start_race_music();
    }

    Recording& recording_;
    std::string game_dir_;
    std::uint32_t seed_;
};

// What a player clicks on each page, how long the page stays before the pointer moves (logic steps), and the caption.
struct Click {
    const char* page;  // the page name, or the start of it
    int control;
    int read;
    const char* caption;
    bool optional = false;  // skipped when the page or the control is not there (a dialog that may not come)
};

const std::vector<Click> kWay = {
    {"MainMenu.tbi", 0x837, 110, "Hauptmenü"},   {"enter_name.tbi", 0x70c, 110, "Name"},
    {"track_select.tbi", 0x9ce, 150, "Strecke"}, {"main_", 0xa2f, 110, "Auto"},
    {"paint_", 0xa98, 110, "Lackiererei"},       {"race_results.tbi", 0x8fd, 320, "Ergebnis"},
};

// A cup of the four amateur tracks: a new cup if one is under way, tires and shocks bought on the way.
std::vector<Click> cup_way() {
    std::vector<Click> way = {
        {"MainMenu.tbi", 0x838, 110, "Hauptmenü"},
        {"circ_signin.tbi", 0x2712, 150, "Anmeldung"},
        {"circ_signin.tbi", 0x1fa6, 90, "Cup fortsetzen?", true},
        {"circuit_sel.tbi", 0x6a6, 200, "Cup wählen"},
        {"main_", 0xa2f, 110, "Auto"},
        {"paint_", 0xa98, 110, "Lackiererei"},
    };
    constexpr int kParts[4] = {0xaf3, 0xaf2, 0xaf3, 0xaf1};  // tires, shocks, tires, motor
    for (int track = 0; track < 4; ++track) {
        way.push_back({"upgrade.tbi", kParts[track], 120, "Werkstatt"});
        way.push_back({"upgrade.tbi", 0xaf5, 60, "Werkstatt"});
        way.push_back({"NextRace.tbi", 0x89a, 200, "Rangliste"});
        way.push_back({"heat_results.tbi", 0x76d, 260, "Qualifizierung"});
        way.push_back({"heat_results.tbi", 0x76d, 320, "Hauptrennen"});
    }
    way.push_back({"heat_results.tbi", 0x76d, 400, "Endergebnis"});
    way.push_back({"circuit_results.tbi", 0x44d, 400, "Siegerehrung", true});
    return way;
}

}  // namespace

int run_flow_record(const FlowRecordOptions& options) {
    std::string error;
    ui::Resources resources;
    if (!resources.open(options.game_dir, error)) {
        re::log_line("record: %s", error.c_str());
        return 1;
    }
    Session session(options.game_dir, options.save_dir);
    session.random.seed(options.seed);
    if (options.laps > 0) session.prefs.race_length = options.laps;

    // the effects of the game into the video; the menus' sounds come from the log of the resources
    audio::SoundSystem sound(options.game_dir, recording_volumes(options.music));
    resources.sound.enabled = true;
    Recording recording;
    if (!recording.open(options.game_dir, options.out, &sound, &resources.sound)) return 1;
    RecordRaceRunner runner(recording, options.game_dir, options.seed);
    ui::MenuFlow flow(resources, session, runner);
    flow.start();

    // per page: a moment to read it, the pointer moves over the control, a press, then wait for the next page
    const std::vector<Click> way = options.cup ? cup_way() : kWay;
    constexpr int kHover = 30;
    std::size_t next = 0;
    int on_page = 0;
    std::string page = flow.page();
    ui::MouseState mouse;
    mouse.x = 400;
    mouse.y = 300;
    int ending = -1;  // steps left in the main menu after the way
    bool done = false;
    for (int step = 0; step < 63 * 60 * 30; step++) {
        if (flow.page() != page) {
            page = flow.page();
            on_page = 0;
        }
        on_page++;
        mouse.buttons = 0;
        while (next < way.size() && way[next].optional &&
               (page.rfind(way[next].page, 0) != 0 ||
                (on_page > 60 && flow.current().page().find(way[next].control) == nullptr))) {
            next++;  // the dialog did not come
        }
        if (next < way.size() && page.rfind(way[next].page, 0) == 0) {
            ui::Control* c = flow.current().page().find(way[next].control);
            if (c == nullptr && !way[next].optional) {
                re::log_line("record: no control %x on %s", way[next].control, page.c_str());
                return 1;
            }
            const int tx = c ? c->x + c->width / 2 : mouse.x;  // no control yet: the dialog is still to come
            const int ty = c ? c->y + c->height / 2 : mouse.y;
            const int read = c ? way[next].read : on_page + 1;
            if (on_page > read) {
                const int left = std::max(1, read + kHover - on_page);
                mouse.x += (tx - mouse.x) / left;
                mouse.y += (ty - mouse.y) / left;
            }
            if (on_page == read + kHover + 10) {
                mouse.buttons = 2;
                re::log_line("record: %s, click %x at step %d", page.c_str(), way[next].control, step);
                next++;
                on_page = -1;  // the next click may be on the same page (a dialog, or the list after a race)
            }
        } else if (next == way.size() && page == "MainMenu.tbi" && ending < 0) {
            ending = 3 * 63;
        } else if (on_page > 600) {
            re::log_line("record: stuck on %s", page.c_str());
            return 1;
        }
        flow.step(mouse);
        if (runner.failed) return 1;
        if (ending == 0) {
            done = true;
            break;
        }
        if (ending > 0) ending--;

        // the page the player is on; after the way the main menu again
        const char* caption = "Hauptmenü";
        if (ending < 0) {
            const bool waiting = next < way.size() && page.rfind(way[next].page, 0) == 0;
            caption = way[waiting ? next : std::min(next, way.size()) - 1].caption;
        }
        const bool ok = recording.step(caption, [&] {
            int dx = 0, dy = 0;
            Image page_image = ui::flow_picture(flow, &dx, &dy);
            draw_pointer(page_image, mouse.x + dx, mouse.y + dy);  // the pointer is in the pixels of a dialog
            return letterbox(page_image, kWidth, kHeight, place(kWidth, kHeight, page_image.width, page_image.height),
                             true);
        });
        if (!ok) return 1;
    }
    if (!recording.finish()) return 1;
    re::log_line("record %s: %lld pictures, way %s", options.out.c_str(), recording.frames(),
                 done ? "ended in the main menu" : "not finished");
    return done ? 0 : 1;
}

}  // namespace funk
