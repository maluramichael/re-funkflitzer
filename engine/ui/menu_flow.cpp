#include "ui/menu_flow.h"

#include <algorithm>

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

namespace {

bool focusable(const Control& c) {
    return (c.flags & (kFlagFocusable | kFlagHidden | kFlagPassive)) == kFlagFocusable;
}

// NextControl (0x43c2e0) with the flags of HandleMenuKeys (0x400: round the end): the focusable controls in the order
// of FindFirstControl (0x43c260), by the field at 0x38 and then id; the one after `focus`, before it with `back`.
int next_control(Page& page, int focus, bool back) {
    std::vector<const Control*> order;
    for (const auto& c : page.controls()) {
        if (c->flags & kFlagFocusable) order.push_back(c.get());
    }
    std::stable_sort(order.begin(), order.end(), [](const Control* a, const Control* b) {
        const auto ka = static_cast<unsigned>(a->data.unknown38), kb = static_cast<unsigned>(b->data.unknown38);
        return ka != kb ? ka < kb : static_cast<unsigned>(a->id) < static_cast<unsigned>(b->id);
    });
    if (order.empty()) return 0;
    if (order.size() == 1) return order[0]->id;
    const int n = static_cast<int>(order.size());
    int at = -1;
    for (int k = 0; k < n; ++k) {
        if (order[static_cast<std::size_t>(k)]->id == focus) at = k;
    }
    if (at < 0 && back) at = 0;  // no focus: forward starts at the first, backward wraps from the first to the last
    for (int step = 1; step <= n; ++step) {
        const int k = at < 0 ? step - 1 : ((at + (back ? -step : step)) % n + n) % n;
        if (k == at) return 0;
        const Control* c = order[static_cast<std::size_t>(k)];
        if (!(c->flags & kFlagPassive)) return c->id;
    }
    return 0;
}

// FindControlInDirection (0x43c410): the focusable control nearest to the focus that way, along the axis first and
// across it as a penalty when it does not overlap.
int control_in_direction(Page& page, int focus_id, int dx, int dy) {
    const Control* focus = page.find(focus_id);
    if (focus == nullptr) return 0;
    const int fx = focus->x + focus->width / 2, fy = focus->y + focus->height / 2;
    const Control* best = nullptr;
    unsigned best_distance = 0xffffffffu;
    for (const auto& c : page.controls()) {
        if (c.get() == focus || !(c->flags & kFlagFocusable)) continue;
        const int cx = c->x + c->width / 2, cy = c->y + c->height / 2;
        int distance = dx ? (cx - fx) * dx : (cy - fy) * dy;
        if (!distance) distance = dx ? (cy - fy) * dx : (cx - fx) * dy;
        if (distance < 0) continue;
        if (dy && (c->x > fx || c->x + c->width < fx)) {
            distance += (cx - fx) * (cx - fx);
        } else if (dx && (c->y > fy || c->y + c->height < fy)) {
            distance += (cy - fy) * (cy - fy);
        }
        if (static_cast<unsigned>(distance) < best_distance) {
            best_distance = static_cast<unsigned>(distance);
            best = c.get();
        }
    }
    return best ? best->id : 0;
}

// Tab and the arrows: the control that takes the focus, 0 for none
int focus_target(Page& page, int focus, int vk, bool shift) {
    bool edit = false;  // left and right belong to a text field
    for (const auto& c : page.controls()) edit = edit || c->type == 4 || c->type == 0x41;
    switch (vk) {
        case 0x09:
            return next_control(page, focus, shift);  // Shift+Tab backwards (flag 4), a guess at g_keyModifiers
        case 0x26:
            return control_in_direction(page, focus, 0, -1);
        case 0x28:
            return control_in_direction(page, focus, 0, 1);
        case 0x25:
            return edit ? 0 : control_in_direction(page, focus, -1, 0);
        case 0x27:
            return edit ? 0 : control_in_direction(page, focus, 1, 0);
        default:
            return 0;
    }
}

// Return: the focusable control under the pointer, else the first one marked default; Escape: the first one marked
// cancel
const Control* pressed_by_key(Page& page, const MouseState& at, int vk) {
    if (vk == 0x0d && at.valid) {
        for (const auto& c : page.controls()) {
            if (focusable(*c) && c->contains(at.x, at.y)) return c.get();
        }
    }
    const int mark = vk == 0x0d ? kFlagDefault : kFlagCancel;
    for (const auto& c : page.controls()) {
        if (c->flags & mark) return c.get();
    }
    return nullptr;
}

}  // namespace

MouseState MenuFlow::pointer() const {
    MouseState s = mouse_;
    if (pointer_set_ && pointer_menu_ == menus_.back().get()) {  // a new page or dialog has its own pointer
        s.x = pointer_x_;
        s.y = pointer_y_;
        s.valid = true;
    }
    return s;
}

bool MenuFlow::mouse(const WindowInput& input) {
    if (menus_.empty() || !current().wants_mouse()) return false;
    current().mouse_input(input);
    return true;
}

// HandleMenuKeys (0x409660) with FindKeyControl (0x43bed0). Return presses the focusable control under the pointer,
// else the first one marked default (0x10); Escape the first one marked cancel (0x20) (FindControls, which asks for
// nothing else). Tab and the arrows take the focus on (NextControl, FindControlInDirection) and ShowControl puts the
// pointer over it, which shows the control the way the mouse would.
void MenuFlow::key_up(int vk) {
    if (!menus_.empty()) current().key_up(vk);
}

void MenuFlow::key(int vk, int ch, bool shift, bool ctrl) {
    if (menus_.empty()) return;
    const bool all = current().wants_all_keys();
    current().key(vk, ch, shift, ctrl);
    if (all) return;
    Page& page = current().page();
    if (page.find(focus_) == nullptr) focus_ = 0;
    const int to = focus_target(page, focus_, vk, shift);
    if (to != 0) {
        if (const Control* c = page.find(to)) {
            focus_ = to;
            pointer_set_ = true;
            pointer_menu_ = &current();
            pointer_x_ = c->x + c->width / 2;
            pointer_y_ = c->y + c->height / 2;
        }
        return;
    }
    if (vk != 0x0d && vk != 0x1b) return;
    const Control* found = pressed_by_key(page, pointer(), vk);
    if (found == nullptr) return;
    key_press_ = found->id;
    key_press_steps_ = 3;  // over it, pressed, let go over it
}

void MenuFlow::ask_quit() {
    if (menus_.empty() || dialog_open()) return;
    auto dialog = open_menu(resources_, session_, "exit_rc.tbi");
    if (!dialog->ok()) {
        quit_ = true;
        return;
    }
    after_dialog_.clear();
    menus_.push_back(std::move(dialog));
}

void MenuFlow::step(const MouseState& state) {
    if (menus_.empty()) return;
    // the pointer the keys put on a control holds until the mouse moves
    if (pointer_set_ && (state.x != mouse_.x || state.y != mouse_.y || state.buttons)) pointer_set_ = false;
    mouse_ = state;
    MouseState s = pointer();
    s.buttons = state.buttons;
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
                else if (!request.page.empty())
                    open(request.page);
            }
            break;
        case Go::kClose:
            if (menus_.size() > 1) menus_.pop_back();
            if (!after_dialog_.empty()) open(after_dialog_);  // else the page under the dialog stays
            break;
        case Go::kSettings:  // OpenControlPrefs, 0x42aeb0
            prefs_before_ = session_.prefs;
            bindings_before_ = session_.bindings;
            open("prefs_controls.tbi");
            break;
        case Go::kPrefsDone:
            leave_prefs(request.a != 0);
            break;
        case Go::kKeysDone:  // OnRaceSetup, 0x42fc60
            if (request.a) {
                save_settings();
                run_race();
            } else {
                session_.bindings = bindings_before_;
                open("MainMenu.tbi");
            }
            break;
        case Go::kQuit:
            quit_ = true;
            break;
        case Go::kDemo:
            run_demo();
            break;
    }
}

// The result of the demo counts for nothing and no player file is written.
void MenuFlow::run_demo() {
    if (!session_.demo_allowed) return;
    runner_.run(demo_field(session_));
    ++races_;
    open("MainMenu.tbi");
}

void MenuFlow::leave_prefs(bool save) {
    if (save) {
        save_settings();
    } else {
        session_.prefs = prefs_before_;
        session_.bindings = bindings_before_;
    }
    open("MainMenu.tbi");
}

void MenuFlow::save_settings() {
    session_.prefs.save(session_.save_dir);
    for (int i = 0; i < 2; i++) save_control_bindings(session_.save_dir, i + 1, session_.bindings[i]);
    if (on_prefs) on_prefs(session_.prefs);
}

// 0x00430350
void MenuFlow::start_game(int mode, int players) {
    jump_.reset();
    session_.mode = mode;
    session_.player = 1;
    session_.human_count = mode == 1 ? 1 : players;
    session_.race = {};
    session_.race.kind = mode == 2 ? RaceKind::Friend : (mode == 1 ? RaceKind::Cup : RaceKind::Single);
    open(mode == 1 ? "circ_signin.tbi" : "enter_name.tbi");  // OpenCircuitSignIn, 0x429e10
}

// 0x00430550
void MenuFlow::go_on(int stage) {
    if (stage != 3) jump_.reset();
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
            if (session_.mode == 2) {  // OpenRaceSetup, 0x42fcf0
                bindings_before_ = session_.bindings;
                open("race_setup.tbi");
                break;
            }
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
    apply_jump();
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

void MenuFlow::jump(const Jump& to) {
    session_.mode = 0;
    session_.player = 1;
    session_.human_count = 1;
    PlayerFile& profile = session_.profile(1);
    if (profile.name.empty()) profile = session_.players.load(1);  // the last player, only read
    if (profile.name.empty()) profile.name = PlayerBook::default_name(1);
    session_.race = {};
    session_.race.kind = RaceKind::Single;
    session_.race.track = to.track;
    session_.race.track_title = to.title;
    jump_ = to;
    run_race();
}

void MenuFlow::apply_jump() {
    if (!jump_) return;
    const PlayerFile& profile = session_.profile(1);
    for (RacerEntry& e : session_.race.entries) {
        if (!e.human) continue;
        e.vehicle = jump_->car ? jump_->car : profile.car;
        const auto car = static_cast<std::size_t>(e.vehicle - 1);
        e.paint = profile.colors[car];
        const auto level = [&](int part) {
            if (jump_->kit == Kit::Carried) return profile.levels[car][static_cast<std::size_t>(part)];
            return jump_->kit == Kit::Full ? 4 : 0;
        };
        e.tires = level(0);
        e.shocks = level(1);
        e.motor = level(2);
    }
}

// OnRanking and OnQualifyingResults start the race of the player's group (SetupViews, 0x427d30), ShowRaceResults
// (0x42f720) evaluates it (Players::Evaluate, 0x428270) and shows the list of the qualifying or the heats.
void MenuFlow::run_cup_race() {
    PlayerFile& profile = session_.profile(1);
    session_.race = session_.cup().race(profile, session_.tracks, session_.prefs.race_length);
    apply_prefs(session_.race, session_.prefs);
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
