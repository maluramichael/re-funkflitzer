#include "ui/menu_flow.h"

#include "flow/field.h"
#include "ui/vehicle_select.h"

namespace funk::ui {

MenuFlow::MenuFlow(Resources& resources, Session& session, RaceRunner& runner)
    : resources_(resources), session_(session), runner_(runner) {}

void MenuFlow::start(const std::string& page) {
    open(page);
}

void MenuFlow::open(const std::string& page) {
    auto menu = open_menu(resources_, session_, page);
    if (!menu->ok()) {
        // a page that cannot be read ends the flow in the main menu instead of a black screen
        if (lower(page) != "mainmenu.tbi") return open("MainMenu.tbi");
        quit_ = true;
        return;
    }
    menus_.clear();
    menus_.push_back(std::move(menu));
    page_ = page;
    if (lower(page) == "mainmenu.tbi") resources_.sound.music(10);  // SetupMainMenu: PlayMenuMusic
}

// HandleMenuKeys (0x409660) with FindKeyControl (0x43bed0) for Return and Escape: Return presses the focusable control
// under the pointer, else the first one marked default (0x10); Escape the first one marked cancel (0x20)
// (FindControls, which asks for nothing else). Tab and the arrows, which move a focus frame, are not ported.
void MenuFlow::key(int vk, int ch, bool shift, bool ctrl) {
    if (menus_.empty()) return;
    const bool all = current().wants_all_keys();
    current().key(vk, ch, shift, ctrl);
    if (all || (vk != 0x0d && vk != 0x1b)) return;
    auto& controls = current().page().controls();
    const Control* found = nullptr;
    if (vk == 0x0d && mouse_.valid) {
        for (const auto& c : controls) {
            if ((c->flags & (kFlagFocusable | kFlagHidden | kFlagPassive)) == kFlagFocusable && mouse_.x >= c->x &&
                mouse_.y >= c->y && mouse_.x < c->x + c->width && mouse_.y < c->y + c->height) {
                found = c.get();
                break;
            }
        }
    }
    const int mark = vk == 0x0d ? kFlagDefault : kFlagCancel;
    for (const auto& c : controls) {
        if (found == nullptr && (c->flags & mark)) found = c.get();
    }
    if (found == nullptr) return;
    key_press_ = found->id;
    key_press_steps_ = 3;  // over it, pressed, let go over it
}

void MenuFlow::step(const MouseState& state) {
    if (menus_.empty()) return;
    mouse_ = state;
    MouseState s = state;
    if (key_press_steps_ > 0) {
        if (Control* c = current().page().find(key_press_)) {
            s.x = c->x + c->width / 2;
            s.y = c->y + c->height / 2;
            s.valid = true;
            s.buttons = key_press_steps_ == 2 ? 2 : 0;
        }
        --key_press_steps_;
    }
    current().step(s);
    if (menus_.empty()) return;
    const Request request = current().take_request();
    if (request.go != Go::kNone) handle(request);
}

void MenuFlow::handle(const Request& request) {
    switch (request.go) {
        case Go::kNone:
            break;
        case Go::kStartGame:
            start_game(request.a, request.b);
            break;
        case Go::kGoOn:
            go_on(request.a);
            break;
        case Go::kGoBack:
            go_back(request.a);
            break;
        case Go::kRace:
            run_race();
            break;
        case Go::kOpen:
            if (request.dialog.empty()) {
                open(request.page);
            } else {  // the dialog is modal, the page comes back when it closes
                after_dialog_ = request.page;
                auto dialog = open_menu(resources_, session_, request.dialog);
                if (dialog->ok())
                    menus_.push_back(std::move(dialog));
                else
                    open(request.page);
            }
            break;
        case Go::kClose:
            if (menus_.size() > 1) menus_.pop_back();
            open(after_dialog_);
            break;
        case Go::kSettings:  // OpenControlPrefs, 0x42aeb0
            prefs_before_ = session_.prefs;
            keys_before_ = session_.keys;
            open("prefs_controls.tbi");
            break;
        case Go::kPrefsDone:
            if (request.a) {
                session_.prefs.save(session_.save_dir);
                for (int i = 0; i < 2; i++) save_player_keys(session_.save_dir, i + 1, session_.keys[i]);
                if (on_prefs) on_prefs(session_.prefs);
            } else {
                session_.prefs = prefs_before_;
                session_.keys = keys_before_;
            }
            open("MainMenu.tbi");
            break;
        case Go::kQuit:
            quit_ = true;
            break;
    }
}

// 0x00430350
void MenuFlow::start_game(int mode, int players) {
    session_.mode = mode;
    session_.player = 1;
    session_.human_count = mode == 1 ? 1 : players;
    session_.race = {};
    session_.race.kind = mode == 2 ? RaceKind::Friend : (mode == 1 ? RaceKind::Cup : RaceKind::Single);
    open(mode == 1 ? "circ_signin.tbi" : "enter_name.tbi");  // OpenCircuitSignIn, 0x429e10
}

// 0x00430550
void MenuFlow::go_on(int stage) {
    switch (stage) {
        case 0:
            if (session_.mode == 2) {
                for (int seat = 1; seat <= 2; ++seat) {  // the friends start counting from nothing
                    PlayerFile& profile = session_.profile(seat);
                    profile = session_.players.load(seat);
                    profile.races = 0;
                    profile.wins = 0;
                    session_.players.save(profile);
                }
            }
            if (session_.mode == 1) {  // a cup under way goes on if the player wants (AskContinueCup, 0x4288e0)
                session_.profile(1) = session_.players.load(1);
                if (session_.profile(1).cup.active)
                    handle({Go::kOpen, 0, 0, page_, "cont_circuit.tbi"});
                else
                    open("circuit_sel.tbi");
                break;
            }
            open("track_select.tbi");
            break;
        case 1:
        case 2:
            session_.player = 1;
            open(garage_page(session_.profile(1).car));
            break;
        case 3:
            if (session_.mode == 1) {  // the car of the cup is the one just chosen, then the upgrades
                PlayerFile& profile = session_.profile(1);
                if (!profile.cup.players.empty()) {
                    profile.cup.players[0].car = profile.car;
                    profile.cup.players[0].color = profile.colors[static_cast<std::size_t>(profile.car - 1)];
                }
                session_.players.save(profile);
                open("upgrade.tbi");
                break;
            }
            // against a friend the original asks for the keys of both players first (race_setup.tbi, not ported)
            run_race();
            break;
        default:
            break;
    }
}

// 0x004304c0
void MenuFlow::go_back(int stage) {
    if (stage == 3)
        open(session_.mode == 1 ? "circuit_sel.tbi" : "track_select.tbi");
    else
        open("MainMenu.tbi");
}

// 0x00430030, 0x0042f720
void MenuFlow::run_race() {
    if (session_.mode == 1) return run_cup_race();
    build_field(session_);
    session_.result = runner_.run(session_.race);
    ++races_;
    if (!session_.result.finished) return open("MainMenu.tbi");
    if (session_.mode == 2) {  // every friend gets a race and, for the first place, a win
        for (std::size_t i = 0; i < session_.result.order.size(); ++i) {
            const RacerEntry& e = session_.race.entries[static_cast<std::size_t>(session_.result.order[i].entry)];
            for (int seat = 1; seat <= session_.human_count; ++seat) {
                PlayerFile& profile = session_.profile(seat);
                if (profile.name != e.name) continue;
                ++profile.races;
                if (i == 0) ++profile.wins;
                session_.players.save(profile);
            }
        }
    }
    play_result_sound();
    open("race_results.tbi");
}

// OnRanking and OnQualifyingResults start the race of the player's group (SetupViews, 0x427d30), ShowRaceResults
// (0x42f720) evaluates it (Players::Evaluate, 0x428270) and shows the list of the qualifying or the heats.
void MenuFlow::run_cup_race() {
    PlayerFile& profile = session_.profile(1);
    session_.race = session_.cup().race(profile, session_.tracks, session_.prefs.race_length);
    session_.race.power_ups = session_.prefs.power_ups != 0;
    session_.race.fixed_laps = session_.prefs.race_type == 0;
    if (session_.race.entries.empty()) return open("MainMenu.tbi");
    session_.result = runner_.run(session_.race);
    ++races_;
    if (!session_.result.finished) return open("MainMenu.tbi");
    const bool heats = profile.cup.in_heats != 0;
    session_.cup().evaluate(profile, session_.race, session_.result, session_.race.fixed_laps);
    session_.players.save(profile);
    session_.cup_stage = heats ? 1 : 0;
    open("heat_results.tbi");
}

// SetupRaceResults (0x0042f0d0): the winner gets a cheer and the name of the track, the last places a groan, the others
// the music of the results
void MenuFlow::play_result_sound() {
    audio::SoundLog& sound = resources_.sound;
    if (session_.mode == 2) return sound.music(11);
    int place = 0;
    for (std::size_t i = 0; i < session_.result.order.size() && !place; ++i) {
        const RacerEntry& e = session_.race.entries[static_cast<std::size_t>(session_.result.order[i].entry)];
        if (e.human) place = static_cast<int>(i) + 1;
    }
    constexpr int kWinSounds[5] = {0xbbd, 0xbbe, 0xbbf, 0xbc0, 0xbc1};  // g_winSounds
    if (place == 1) {
        const int cheer = kWinSounds[session_.random() % 5];
        sound.music(0);
        sound.start(cheer);
        sound.start(0xbc3);  // PlayCupSound: then the sound that names the track, g_cupSounds by g_trackNames
        constexpr const char* kTracks[8] = {"FROGPOND", "UNDERCON", "HILLBILLY", "BACKYARD",
                                            "EXTREME",  "MINIGOLF", "HAUNTED",   "ULTIMATE"};
        for (int cup = 0; cup < 8; cup++) {
            if (lower(session_.race.track) != lower(kTracks[cup])) continue;
            sound.start(0xcd1 + cup);
            break;
        }
        sound.music_after(11, cheer);
    } else if (place > 2) {
        sound.music(0);
        sound.start(0xbc4);
        sound.music_after(11, 0xbc4);
    } else {
        sound.music(11);
    }
}

}  // namespace funk::ui
