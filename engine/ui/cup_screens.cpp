#include "ui/cup_screens.h"

#include <algorithm>
#include <cctype>
#include <cstdio>

#include "ui/scroll_bar.h"
#include "ui/text.h"

namespace funk::ui {

namespace {
constexpr int kStepMs = 16;  // MenuScreen steps the flow every 16 ms

const char* const kVehicleNames[4] = {"BUGGY", "STADION-TRUCK", "MONSTER-TRUCK", "BAJA-BUG"};  // GetVehicleName
const char* const kPartNames[3] = {"Reifen",
                                   ("Sto\xdf"
                                    "d\xe4mpfer"),
                                   "Motor"};
constexpr int kPartPrices[3] = {1000, 1000, 1500};              // g_partPrices, 0x46b6ec, in cents
constexpr int kPartSounds[3] = {0xef8, 0xef9, 0xed9};           // g_unk0x004635f4
constexpr int kCupWinSounds[4] = {0xcda, 0xcdb, 0xcd9, 0xcdc};  // g_cupWinSounds, 0x4634ac
constexpr int kRewardColors[3] = {0xe, 0xf, 0xd};               // g_rewardColors, 0x4634a0
constexpr int kStageButtons[8] = {0x89b, 0x89c, 0x89d, 0x89e, 0x89f, 0x8a0, 0x8a1, 0x8a2};
constexpr int kCupButtons[8] = {0x6ab, 0x6ac, 0x6ad, 0x6ae, 0x6af, 0x6b0, 0x6b1, 0x6b2};
constexpr int kSignInCars[4] = {2, 1, 3, 0};                  // g_signInCars: the order the four cars stand in
const std::vector<int> kSignInDifficulty = {0x2719, 0x271a};  // g_difficultyChoices, 0x463414
constexpr int kResultMusic = 11;                              // PlayResultMusic

std::string upper(std::string s) {
    for (char& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return s;
}

std::string money(int cents) {
    char out[32];
    std::snprintf(out, sizeof(out), "$%d,%02d", cents / 100, cents % 100);
    return out;
}

std::string cup_time(const CupPlayer& p, int race_type) {
    char out[48];
    const unsigned time = static_cast<unsigned>(p.time);
    const unsigned hundredths = time % 60 * 100 / 60;
    const unsigned seconds = time / 60;
    const int n = race_type == 1 ? std::snprintf(out, sizeof(out), "%d - ", p.laps) : 0;
    std::snprintf(out + n, sizeof(out) - static_cast<std::size_t>(n), "%u:%02u:%02u", seconds / 60, seconds % 60,
                  hundredths);
    return out;
}

// p_text in the middle of the control, white (DrawTitle of cupresults.cpp)
void draw_title(Canvas& canvas, const Palette& palette, const TbFont* font, const std::string& text, const Control& c) {
    if (font == nullptr) return;
    const int x = (c.width - font->text_width(text, -1, true)) / 2 + c.x;
    const int y = (c.height - font->text_height(text, -1)) / 2 + c.y;
    draw_rgb_text(canvas, palette, *font, text, x, y, 0xffffff);
}

// SetColor, SetMode(8), DrawRect and AddClip of the lists: the control filled, the drawing kept inside it
class ListBox {
public:
    ListBox(Canvas& canvas, const Palette& palette, const Control& c) : canvas_(canvas) {
        had_clip_ = canvas.clip_is_set();
        before_ = canvas.clip();
        canvas.fill_rect(c.x, c.y, c.width, c.height, find_nearest(palette, 0x002400, 10, 0xec));
        canvas.set_clip({c.x, c.y, c.width, c.height});
    }
    ~ListBox() { canvas_.set_clip(had_clip_ ? before_ : ClipBox{0, 0, canvas_.width, canvas_.height}); }

private:
    Canvas& canvas_;
    ClipBox before_;
    bool had_clip_ = false;
};

int own_place(const std::vector<int>& order) {
    for (std::size_t i = 0; i < order.size(); ++i) {
        if (order[i] == 0) return static_cast<int>(i);
    }
    return 0;
}

// PlayCupSound, 0x42f080: the cheer, then the name of the track
void play_cup_sound(audio::SoundLog& sound, const std::string& track) {
    sound.start(0xbc3);
    const int cup = TrackList::cup_number(track);
    if (cup) sound.start(0xcd0 + cup);
}

const CupTrack* current_track(const Cup& cup) {
    if (cup.current < 0 || cup.current >= static_cast<int>(cup.tracks.size())) return nullptr;
    return &cup.tracks[static_cast<std::size_t>(cup.current)];
}

}  // namespace

// ---- circ_signin.tbi

// 0x004290b0
CupSignIn::CupSignIn(Resources& resources, Session& session) : Menu(resources, "circ_signin.tbi"), session_(session) {
    if (!ok()) return;
    resources.sound.music(kResultMusic);
    PlayerFile& profile = session_.profile(1);
    profile = session_.players.load(1);
    difficulty_ = profile.difficulty;
    const Palette& pal = palette();
    const int text_color = find_nearest(pal, 0x000000, 10, 0xec);
    edit_.text = profile.name;
    edit_.max_length = 11;
    edit_.text_color = text_color;
    edit_.back_color = -1;
    edit_.sel_text_color = find_nearest(pal, 0x90f0d8, 10, 0xec);
    edit_.sel_back_color = text_color;
    edit_.cursor_color = find_nearest(pal, 0xe8e0e0, 10, 0xec);
    edit_.margin_x = 0x13;
    edit_.margin_y = 0xd;
    edit_.flags = 1;
    edit_.font = resources.font("edit.tbf");
    title_font_ = resources.font("heat_results1.tbf");
    list_font_ = resources.font("circuit_signin.tbf");
    stat_font_ = resources.font("chat.tbf");
    if (const ResBlock* block = resources.block("c_signin.rbx")) {
        cars_.open(*block, [&resources](const std::string& name) { return resources.find(name); });
    }
    if (Control* stats = page().find(0x2718)) {
        stats->on_draw = [this](Control& c, Canvas& canvas) { draw_stats(c, canvas); };
    }
    if (Control* edit = page().find(0x2716)) {
        edit->on_draw = [this](Control& c, Canvas& canvas) {
            c.draw(canvas);
            edit_.draw(c, canvas);
        };
        edit->on_change = [this](Control& c, int in) {
            if (page().mouse.buttons & 2) {
                if (in & 1)
                    edit_.click(c, page().mouse.x, true);
                else
                    edit_.active = false;
            }
            return in;
        };
    }
    if (Control* title = page().find(0x2717)) {
        title->on_draw = [this](Control& c, Canvas& canvas) {
            c.draw(canvas);
            draw_title(canvas, palette(), title_font_, "F\xdcR RENNSTRECKE ANMELDEN", c);
        };
    }
    if (Control* list = page().find(0x2715)) {
        list->on_draw = [this](Control& c, Canvas& canvas) { draw_list(c, canvas); };
        list->on_change = [this](Control& c, int in) { return list_input(c, in); };
    }
    // UpdatePlayerScroll, 0x4299b0: one row per step
    const int count = static_cast<int>(listed().size());
    attach_scroll_bar(page(), 0x2714, {0, count - 1, 1}, first_, [this] {
        if (Control* list = page().find(0x2715)) list->redraw = 1;
    });
    for (const int id : kSignInDifficulty) {
        if (Control* c = page().find(id)) {
            c->on_change = [this](Control& b, int in) {
                return choice_input(b, in, kSignInDifficulty, difficulty_, page().mouse.buttons);
            };
            c->on_change(*c, 0);
        }
    }
    open();
}

void CupSignIn::step(const MouseState& state) {
    Menu::step(state);
    edit_.tick();
    cars_.advance(kStepMs);
    if (++stats_age_ >= 30) stats_valid_ = false;  // the file may have changed (a player was deleted); read it again
}

const PlayerFile* CupSignIn::stats_player() {
    if (!stats_valid_ || stats_name_ != edit_.text) {
        stats_name_ = edit_.text;
        stats_age_ = 0;
        stats_ = session_.players.read(stats_name_);
        stats_valid_ = true;
    }
    return stats_.cup.active || stats_.won_place ? &stats_ : nullptr;
}

// 0x00429a70: the frame round the car of the cup under way and the upgrade levels under each car
void CupSignIn::draw_stats(Control& c, Canvas& canvas) {
    c.draw(canvas);
    c.redraw++;
    const PlayerFile* p = stats_player();
    if (p == nullptr || stat_font_ == nullptr) return;
    const Palette& pal = palette();
    const int black = find_nearest(pal, 0x000000, 10, 0xec);
    const int white = find_nearest(pal, 0xffffff, 10, 0xec);
    const int grey = find_nearest(pal, 0x555555, 10, 0xec);
    const int red = find_nearest(pal, 0xa80000, 10, 0xec);
    // DrawFrame: the outline of the rectangle, right and bottom included
    const auto frame = [&canvas](int x, int y, int right, int bottom, int color) {
        canvas.fill_rect(x, y, right - x + 1, 1, color);
        canvas.fill_rect(x, bottom, right - x + 1, 1, color);
        canvas.fill_rect(x, y, 1, bottom - y + 1, color);
        canvas.fill_rect(right, y, 1, bottom - y + 1, color);
    };
    int x = c.x;
    for (int n = 0; n < 4; ++n) {
        const int car = kSignInCars[n];
        x += c.width / 5;
        if (p->cup.active && !p->cup.players.empty() && p->cup.players[0].car == car + 1) {
            frame(x - 0x30, 0xbc, x - 0x30 + 0x5e, 0x103, black);
            frame(x - 0x30 + 1, 0xbc - 1, x - 0x30 + 0x5e + 1, 0x103 - 1, white);
        }
        int y = 0x106;
        for (int part = 2; part >= 0; --part) {
            canvas.color = black;
            draw_string(canvas, *stat_font_, kPartNames[part], x - stat_font_->text_width(kPartNames[part]) - 10, y);
            for (int level = 0; level < 4; ++level) {
                const int bx = x - 4 + level * 13;
                frame(bx, y + 3, bx + 10, y + 3 + 10, grey);
                if (level < p->levels[static_cast<std::size_t>(car)][static_cast<std::size_t>(part)]) {
                    canvas.fill_rect(bx + 1, y + 2, 10, 10, red);
                }
            }
            y += stat_font_->text_height(kPartNames[part]) + 1;
        }
    }
}

// 0x00429a70 (the Load and Draw calls): the cars stand over the frames and levels drawn above
void CupSignIn::overlay(Image& page) {
    const Control* stats = this->page().find(0x2718);
    const PlayerFile* p = stats_player();
    if (stats == nullptr || p == nullptr || !cars_.is_open()) return;
    int x = stats->x;
    for (int n = 0; n < 4; ++n) {
        const int car = kSignInCars[n];
        x += stats->width / 5;
        if (!cars_.load(car, car, p->colors[static_cast<std::size_t>(car)], false)) continue;
        VehicleDisplay::compose(page, cars_.draw(car), x, 0xe8);
    }
}

void CupSignIn::key(int vk, int ch, bool shift, bool ctrl) {
    if (Control* edit = page().find(0x2716)) {
        edit_.key(*edit, vk, ch, shift, ctrl);
        edit->redraw = 1;
    }
}

std::vector<PlayerFile> CupSignIn::listed() const {
    std::vector<PlayerFile> out;
    for (const std::string& file : session_.players.names()) {
        PlayerFile p = session_.players.read(file);
        if (p.cup.active || p.won_place) out.push_back(std::move(p));
    }
    auto lower = [](std::string s) {
        for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return s;
    };
    std::stable_sort(out.begin(), out.end(),
                     [&](const PlayerFile& a, const PlayerFile& b) { return lower(a.name) < lower(b.name); });
    return out;
}

void CupSignIn::draw_list(Control& c, Canvas& canvas) {
    c.draw(canvas);
    const ListBox box(canvas, palette(), c);
    if (list_font_ == nullptr) return;
    const std::vector<PlayerFile> players = listed();
    int y = c.y + 7;
    const std::size_t last = std::min(static_cast<std::size_t>(first_) + 3, players.size());
    for (std::size_t row = static_cast<std::size_t>(first_); row < last; ++row, y += 0x1c) {
        const PlayerFile& p = players[row];
        if (p.name == edit_.text) canvas.fill_rect(c.x, y, c.width, 0x19, find_nearest(palette(), 0x003000, 10, 0xec));
        draw_rgb_text(canvas, palette(), *list_font_, p.name, 0x5a, y, 0xff00);
        if (p.cup.active) {
            draw_rgb_text(canvas, palette(), *list_font_, cup_kind_name(p.cup.mode), 0xd5, y, 0xff00);
            draw_rgb_text(canvas, palette(), *list_font_, "L\xe4uft", 0x1c2, y, 0xff00);
        } else {
            draw_rgb_text(canvas, palette(), *list_font_, cup_kind_name(p.won_cup), 0xd5, y, 0xff00);
            draw_rgb_text(canvas, palette(), *list_font_, "Beendet " + std::to_string(p.won_place) + ".", 0x1c2, y,
                          0xff00);
        }
        draw_rgb_text(canvas, palette(), *list_font_, money(p.credits), 0x264, y, 0xff00);
    }
    c.redraw = 1;
}

int CupSignIn::list_input(Control& c, int input) {
    if ((input & 1) && (page().mouse.buttons & 6)) {
        const std::vector<PlayerFile> players = listed();
        if (players.empty()) return input;
        const int row = std::clamp((page().mouse.y - c.y - 7) / 28 + first_, 0, static_cast<int>(players.size()) - 1);
        const PlayerFile& p = players[static_cast<std::size_t>(row)];
        edit_.text = p.name;
        difficulty_ = p.difficulty;
        for (const int id : kSignInDifficulty) page().click_control(id, 0);
    }
    return input;
}

// 0x00429d00
int CupSignIn::on_command(int id, int input) {
    if (id == 0x2713) {
        request_ = {Go::kGoBack, 0, 0, "", ""};
    } else if (id == 0x2712) {
        PlayerFile& profile = session_.profile(1);
        profile = session_.players.read(edit_.text);
        profile.difficulty = difficulty_;
        if (session_.players.register_player(1, profile)) {
            session_.players.save(profile);
            request_ = {Go::kGoOn, 0, 0, "", ""};
        }
    }
    if (id == 0x2711) {  // a player of the list goes after the question of delete_player.tbi
        const PlayerFile p = session_.players.read(edit_.text);
        if (p.cup.active || p.won_place) {
            session_.delete_name = p.name;
            request_ = {Go::kOpen, 0, 0, "circ_signin.tbi", "delete_player.tbi"};
        }
    }
    return input;
}

// ---- delete_player.tbi

// SetupDeleteDialog (0x428f80), OnDeleteBar (0x428fc0): the bar runs out, a button closes the dialog
DeletePlayer::DeletePlayer(Resources& resources, Session& session)
    : Menu(resources, "delete_player.tbi"), session_(session) {
    if (!ok()) return;
    if (Control* bar = page().find(0xc1f)) {
        bar->flags |= kFlagTick | kFlagFollow;
        bar->on_change = [this](Control& b, int in) {
            if (b.frame < b.first_frame + b.frame_count - 1) {
                ++b.frame;
                ++b.redraw;
                if (Control* c = page().find(0xc1c)) c->redraw = 1;
            }
            return in;
        };
    }
    open();
}

// OnDeleteDialog (0x429010) and the end of AskDeletePlayer: the answer closes the dialog, "yes" deletes
int DeletePlayer::on_command(int id, int input) {
    if (id != 0xc1e && id != 0xc1d) return input;
    if (id == 0xc1e) session_.players.remove(session_.delete_name);
    session_.delete_name.clear();
    request_ = {Go::kClose, 0, 0, "", ""};
    return input;
}

// ---- cont_circuit.tbi

// 0x00428820
ContinueCup::ContinueCup(Resources& resources, Session& session)
    : Menu(resources, "cont_circuit.tbi"), session_(session) {
    if (!ok()) return;
    if (Control* bar = page().find(0x1fa7)) {  // the bar runs out, a frame a step
        bar->flags |= kFlagTick | kFlagFollow;
        bar->on_change = [](Control& b, int in) {
            if (b.frame < b.first_frame + b.frame_count - 1) {
                ++b.frame;
                ++b.redraw;
            }
            return in;
        };
    }
    open();
}

// 0x004288b0 and what GoOn (0x430550) does with the answer
int ContinueCup::on_command(int id, int input) {
    if (id == 0x1fa5) {  // go on with the cup
        if (session_.profile(1).cup.in_heats) {
            session_.cup_stage = 0;
            request_ = {Go::kOpen, 0, 0, "heat_results.tbi", ""};
        } else {
            request_ = {Go::kOpen, 0, 0, "upgrade.tbi", ""};
        }
    } else if (id == 0x1fa6) {  // a new one: ShowCupScreen
        request_ = {Go::kOpen, 0, 0, "circuit_sel.tbi", ""};
    }
    return input;
}

// ---- circuit_sel.tbi

// ShowCupScreen (0x428f50) and SetupCupScreen (0x428910)
CupSelect::CupSelect(Resources& resources, Session& session) : Menu(resources, "circuit_sel.tbi"), session_(session) {
    if (!ok()) return;
    PlayerFile& profile = session_.profile(1);
    clear_cup(profile);
    session_.players.save(profile);
    random_tracks_ = cup_tracks(3, session_.game_ini, session_.tracks, session_.random);
    font_ = resources.font("edit.tbf");
    for (int id = 0x6a7; id <= 0x6aa; ++id) {
        if (Control* c = page().find(id)) c->on_change = [this](Control& b, int in) { return kind_input(b, in); };
    }
    for (int cup = 1; cup <= 8; ++cup) {
        Control* c = page().find(kCupButtons[cup - 1]);
        if (c == nullptr) continue;
        c->flags |= kFlagNoClick;
        c->on_draw = [this, cup](Control& b, Canvas& canvas) {  // OnDrawCupButton, 0x428af0: lit when in the cup
            const TrackInfo* info = session_.tracks.cup(cup);
            if (info != nullptr) {
                const std::vector<CupTrack> list = tracks_of(session_.cup_kind);
                const bool in_cup = std::any_of(list.begin(), list.end(),
                                                [&](const CupTrack& t) { return upper(t.name) == upper(info->name); });
                b.frame = b.first_frame + (in_cup ? 2 : 0);
            }
            b.draw(canvas);
        };
    }
    if (Control* c = page().find(0x6b3)) c->on_draw = [this](Control& b, Canvas& canvas) { draw_kind(b, canvas); };
    select(session_.cup_kind);
    open();
}

std::vector<CupTrack> CupSelect::tracks_of(int kind) {
    if (kind == 0x6aa) return random_tracks_;
    return cup_tracks(kind - 0x6a7, session_.game_ini, session_.tracks, session_.random);
}

void CupSelect::select(int kind) {
    session_.cup_kind = kind;
    if (kind == 0x6aa) random_tracks_ = cup_tracks(3, session_.game_ini, session_.tracks, session_.random);
    for (auto& c : page().controls()) c->redraw = 1;
}

int CupSelect::kind_input(Control& button, int input) {
    if ((input & 1) && (page().mouse.buttons & 6)) input |= 0x300;
    const unsigned before = button.frame;
    if (button.id == session_.cup_kind) {
        if (!(input & 0x200))
            button.frame = button.first_frame + 3;
        else if (before < button.first_frame + 3)
            button.frame = before + 1;
    } else {
        button.frame = button.first_frame + ((input & 1) ? 1 : 0);
    }
    if (button.frame != before) button.redraw = 1;
    return input;
}

// OnDrawTrackKind, 0x428c50: name and description of the kind, wrapped to the width of the control
void CupSelect::draw_kind(Control& c, Canvas& canvas) {
    c.draw(canvas);
    if (font_ == nullptr) return;
    const int mode = session_.cup_kind - 0x6a7;
    const int left = c.x + 0x17;
    const int room = c.width - 0x2e;
    int y = c.y + 0x12;
    auto line = [&](const std::string& text) {
        draw_rgb_text(canvas, palette(), *font_, text, (room - font_->text_width(text, -1, true)) / 2 + left, y,
                      0x3be125);
        y += font_->text_height(text, -1);
    };
    line(upper(std::string("= ") + cup_kind_name(mode) + " ="));
    const std::string text = std::string("   ") + cup_kind_text(mode);
    std::size_t at = 0;
    while (at < text.size()) {
        while (at < text.size() && text[at] == ' ') ++at;
        if (at >= text.size()) break;
        std::size_t end = text.size();
        for (std::size_t next = at + 1; next < text.size(); ++next) {
            if (font_->text_width(text.substr(at, next - at), -1, true) > room) break;
            if (text[next] == ' ') end = next;
            if (next + 1 == text.size()) end = text.size();
        }
        line(text.substr(at, end - at));
        at = end;
    }
}

// 0x00428e70
int CupSelect::on_command(int id, int input) {
    if (id == -1 || id == 0x6a5) {
        clear_cup(session_.profile(1));
        session_.players.save(session_.profile(1));
        request_ = {Go::kGoBack, 2, 0, "", ""};
    } else if (id == 0x6a6) {  // StartCup, 0x428ed0
        const int kind = session_.cup_kind;
        if (session_.cup().begin(session_.profile(1), kind - 0x6a7, tracks_of(kind))) {
            session_.players.save(session_.profile(1));
            request_ = {Go::kGoOn, 2, 0, "", ""};
        }
    } else if (id >= 0x6a7 && id <= 0x6aa) {
        select(id);
    }
    return input;
}

// ---- upgrade.tbi

// 0x00431460
UpgradeShop::UpgradeShop(Resources& resources, Session& session)
    : Menu(resources, "upgrade.tbi"), resources_(resources), session_(session) {
    if (!ok()) return;
    resources.sound.music(kResultMusic);
    title_font_ = resources.font("heat_results1.tbf");
    price_font_ = resources.font("heat_results2.tbf");
    message_font_ = resources.font("tselect.tbf");
    const PlayerFile& profile = session_.profile(1);
    page().set_frame(0xafa, profile.cup.mode);
    if (Control* c = page().find(0xafa)) {
        c->on_draw = [this](Control& b, Canvas& canvas) {
            b.draw(canvas);
            const PlayerFile& p = session_.profile(1);
            draw_title(canvas, palette(), title_font_,
                       p.name + ", MODERNISIEREN SIE IHREN " + kVehicleNames[(p.car - 1) & 3], b);
        };
    }
    for (const int id : {0xafb, 0xafc, 0xafd}) {
        if (Control* c = page().find(id)) {
            const int part = id == 0xafb ? 2 : (id == 0xafc ? 1 : 0);
            c->on_draw = [this, part](Control& b, Canvas& canvas) {
                b.draw(canvas);
                draw_title(canvas, palette(), price_font_,
                           upper(std::string(kPartNames[part]) + " $" + std::to_string(kPartPrices[part] / 100)), b);
            };
        }
    }
    if (Control* c = page().find(0xaf9)) {
        c->on_draw = [this](Control& b, Canvas& canvas) {
            b.draw(canvas);
            const Cup& cup = session_.profile(1).cup;
            draw_title(canvas, palette(), price_font_, money(cup.players.empty() ? 0 : cup.players[0].credits), b);
        };
    }
    if (Control* c = page().find(0xb01)) {
        c->on_draw = [this](Control& b, Canvas& canvas) {  // the message blinks for its last frames
            b.draw(canvas);
            const ListBox box(canvas, palette(), b);
            if (message_time_ > 0 && message_font_ != nullptr) {
                if ((~(message_time_ >> 2) & 1) || message_time_ < 30) {
                    const int x = b.width + b.x - message_font_->text_width(message_, -1, true) - 15;
                    const int y = (b.height - message_font_->text_height(message_, -1)) / 2 + b.y + 3;
                    draw_rgb_text(canvas, palette(), *message_font_, message_, x, y, 0xff);
                }
                message_time_--;
            }
            b.redraw = 1;
        };
    }
    show_levels();
    open();
}

void UpgradeShop::show_levels() {
    const auto& levels = session_.profile(1).levels[static_cast<std::size_t>((session_.profile(1).car - 1) & 3)];
    page().set_frame(0xaf6, levels[2]);
    page().set_frame(0xaf8, levels[0]);
    page().set_frame(0xaf7, levels[1]);
}

// The typed characters of the shop: MONEY gives 'i cheat' 200 dollars (OnUpgradeShop, 0x4318d0; the original pays
// within a second, with the next message of its timer).
void UpgradeShop::key(int vk, int ch, bool /*shift*/, bool /*ctrl*/) {
    const Cheats::Toggle toggle = cheats_.key(vk, ch);
    if (toggle.message.empty()) return;
    resources_.sound.start(toggle.sound);
    PlayerFile& profile = session_.profile(1);
    if (!cheats_.money || !may_cheat(profile.name) || profile.cup.players.empty()) return;
    int& credits = profile.cup.players[0].credits;
    credits = std::min(credits + 20000, 99999);
    cheats_.money = false;
    for (auto& c : page().controls()) c->redraw = 1;
}

void UpgradeShop::buy(int part) {
    PlayerFile& profile = session_.profile(1);
    if (profile.cup.players.empty()) return;
    int& level = profile.levels[static_cast<std::size_t>((profile.car - 1) & 3)][static_cast<std::size_t>(part)];
    int& credits = profile.cup.players[0].credits;
    if (level >= 4) {
        resources_.sound.start(0xbc2);
        message_ = "KEINE MODERNISIERUNG M\xd6GLICH.";
        message_time_ = 60;
    } else if (kPartPrices[part] > credits) {
        resources_.sound.start(0xbc2);
        message_ = "LEIDER NICHT GENUG GELD.";
        message_time_ = 60;
    } else {
        resources_.sound.start(kPartSounds[part]);
        credits -= kPartPrices[part];
        ++level;
        show_levels();
        for (auto& c : page().controls()) c->redraw = 1;
    }
}

int UpgradeShop::on_command(int id, int input) {
    PlayerFile& profile = session_.profile(1);
    switch (id) {
        case 0xaf2:
            buy(1);
            break;
        case 0xaf1:
            buy(2);
            break;
        case 0xaf3:
            buy(0);
            break;
        case 0xaf5:
        case 0xaf4:
        case -1:
            if (!profile.cup.players.empty()) profile.credits = profile.cup.players[0].credits;
            session_.players.save(profile);
            request_ = {Go::kOpen, 0, 0, id == 0xaf5 ? "NextRace.tbi" : "MainMenu.tbi", ""};
            break;
        default:
            break;
    }
    return input;
}

// ---- NextRace.tbi

// 0x0042c390
CupRanking::CupRanking(Resources& resources, Session& session) : Menu(resources, "NextRace.tbi"), session_(session) {
    if (!ok()) return;
    resources.sound.music(kResultMusic);
    title_font_ = resources.font("heat_results1.tbf");
    font_ = resources.font("heat_results2.tbf");
    const Cup& cup = session_.profile(1).cup;
    page().set_frame(0x8a6, cup.mode);
    if (Control* c = page().find(0x8a6)) {
        c->on_draw = [this](Control& b, Canvas& canvas) {
            b.draw(canvas);
            draw_title(canvas, palette(), title_font_,
                       upper(std::string(cup_kind_name(session_.profile(1).cup.mode)) + " RANGLISTE"), b);
        };
    }
    if (Control* c = page().find(0x8a5)) {
        c->on_draw = [this](Control& b, Canvas& canvas) {  // DrawRankingList, 0x42c530
            b.draw(canvas);
            const ListBox box(canvas, palette(), b);
            if (font_ == nullptr) return;
            const Cup& cup = session_.profile(1).cup;
            const std::vector<int> order = sort_cup(cup, compare_points);
            int y = b.y + 2;
            const int last = std::min(first_ + 5, static_cast<int>(order.size()));
            for (int i = first_; i < last; ++i, y += 0x1c) {
                const int index = order[static_cast<std::size_t>(i)];
                const CupPlayer& p = cup.players[static_cast<std::size_t>(index)];
                const std::uint32_t color = index == 0 ? 0xffffff : 0xff00;
                draw_rgb_text(canvas, palette(), *font_, std::to_string(i + 1) + ".", b.x + 4, y, color);
                draw_rgb_text(canvas, palette(), *font_, p.name, b.x + 0x65, y, color);
                draw_rgb_text(canvas, palette(), *font_, std::to_string(p.points), b.x + 0xe9, y, color);
            }
        };
    }
    show_stages();
    first_ = own_place(sort_cup(cup, compare_points)) - 2;
    attach_scroll_bar(page(), 0x8a4, {0, 0xf, 5}, first_, [this] {
        if (Control* list = page().find(0x8a5)) list->redraw = 1;
    });
    first_ = std::clamp(first_, 0, 0xf);
    open();
}

void CupRanking::show_stages() {
    const Cup& cup = session_.profile(1).cup;
    auto state = [&](int stage) { return stage > cup.current ? 1 : (stage == cup.current ? 2 : 0); };
    if (Control* c = page().find(0x8a3)) c->flags |= kFlagNoClick;
    for (const int id : kStageButtons) {
        if (Control* c = page().find(id)) c->flags |= kFlagNoClick;
    }
    if (cup.tracks.size() == 4) {
        for (int i = 0; i <= 3; i++) {
            if (Control* c = page().find(kStageButtons[i])) c->flags |= kFlagHidden | kFlagPassive;
        }
        for (int i = 5; i <= 8; i++) {
            const int number = TrackList::cup_number(cup.tracks[static_cast<std::size_t>(i - 5)].name);
            page().set_frame(kStageButtons[i - 1], number * 3 + state(i - 5) - 3);
        }
    } else {
        for (int i = 1; i <= 4; i++) page().set_frame(kStageButtons[i - 1], state(i - 1));
        for (int i = 5; i <= 8; i++) page().set_frame(kStageButtons[i - 1], i * 3 + state(i - 1) - 3);
    }
    if (const CupTrack* track = current_track(cup)) page().set_frame(0x8a3, 8 - TrackList::cup_number(track->name));
}

// 0x0042c830
int CupRanking::on_command(int id, int input) {
    if (id == 0x899) {
        session_.players.save(session_.profile(1));
        request_ = {Go::kOpen, 0, 0, "MainMenu.tbi", ""};
    } else if (id == -1 || id == 0x89a) {
        request_ = {Go::kRace, 0, 0, "", ""};
    }
    return input;
}

// ---- heat_results.tbi

HeatResults::HeatResults(Resources& resources, Session& session)
    : Menu(resources, "heat_results.tbi"), session_(session), stage_(session.cup_stage) {
    if (!ok()) return;
    title_font_ = resources.font("heat_results1.tbf");
    font_ = resources.font("heat_results2.tbf");
    PlayerFile& profile = session_.profile(1);
    const Cup& cup = profile.cup;
    page().set_frame(0x76f, cup.mode);
    const std::string track_title = current_track(cup) ? current_track(cup)->title : "";
    if (Control* c = page().find(0x76f)) {
        c->on_draw = [this, track_title](Control& b, Canvas& canvas) {
            b.draw(canvas);
            const char* what[3] = {"QUALIFIZIERUNGSERGEBNISSE", "HAUPTERGEBNISSE", "ENDERGEBNISSE"};
            const std::string head =
                stage_ == 2 ? std::string(cup_kind_name(session_.profile(1).cup.mode)) : track_title;
            draw_title(canvas, palette(), title_font_, upper(head + " - " + what[stage_]), b);
        };
    }
    if (Control* c = page().find(0x76c)) {
        c->on_draw = [this](Control& b, Canvas& canvas) {
            b.draw(canvas);
            if (font_ == nullptr) return;
            const bool laps = session_.prefs.race_type == 1;
            auto text = [&](const std::string& s, int x) {
                draw_rgb_text(canvas, palette(), *font_, s, x, 0xa3, 0xff00);
            };
            if (stage_ == 2) {
                text("NAME", 0x93);
                text("PUNKTE", 0x12b);
                text("PR\xc4MIE", 0x18d);
                return;
            }
            text("NAME", 0x87);
            if (laps)
                text("RUNDEN-ZEIT", stage_ == 0 ? 0x13d : 0x133);
            else
                text("ZEIT", 0x147);
            text("PUNKTE", stage_ == 0 ? 0x1e7 : 0x1c9);
            if (stage_ == 1) text("PR\xc4MIE", 0x241);
        };
    }
    if (Control* c = page().find(0x770)) c->on_draw = [this](Control& b, Canvas& canvas) { draw_list(b, canvas); };

    if (stage_ == 0) {  // SetupQualifyingResults, 0x42c8d0
        resources.sound.music(kResultMusic);
        first_ = own_place(sort_cup(cup, compare_times)) / 4 * 5;
    } else if (stage_ == 1) {  // SetupHeatResults, 0x42bcd0
        resources.sound.music(kResultMusic);
        const int place = own_place(sort_cup(cup, compare_heats));
        if (!place && current_track(cup)) play_cup_sound(resources.sound, current_track(cup)->name);
        first_ = place / 4 * 5;
        if (Control* menu = page().find(0x76e)) menu->flags |= kFlagHidden | kFlagPassive;
    } else {  // SetupFinalResults, 0x42cf50
        const int place = own_place(sort_cup(cup, compare_points));
        profile.won_cup = cup.mode;
        profile.won_place = place + 1;
        session_.players.save(profile);
        first_ = place - 4;
        resources.sound.music(0);
        resources.sound.start(0xbbc);
        resources.sound.music_after(kResultMusic, 0xbbc);
    }
    const ScrollRange range = stage_ == 2 ? ScrollRange{0, 0xf, 4} : ScrollRange{0, 0x13, 5};
    attach_scroll_bar(page(), 0x771, range, first_, [this] {
        if (Control* list = page().find(0x770)) list->redraw = 1;
    });
    first_ = std::clamp(first_, range.min, range.max);
    open();
}

// DrawQualifyingList (0x42cb20), DrawHeatList (0x42bf60) and DrawFinalList (0x42d1a0)
void HeatResults::draw_list(Control& b, Canvas& canvas) {
    b.draw(canvas);
    const ListBox box(canvas, palette(), b);
    if (font_ == nullptr) return;
    const Cup& cup = session_.profile(1).cup;
    const int header = find_nearest(palette(), 0x003000, 10, 0xec);
    const int border = find_nearest(palette(), 0x00ff00, 10, 0xec);
    int y = b.y + 2;
    if (stage_ == 2) {
        const std::vector<int> order = sort_cup(cup, compare_points);
        const int last = std::min(first_ + 9, static_cast<int>(order.size()));
        for (int i = first_; i < last; ++i, y += 0x1c) {
            const int index = order[static_cast<std::size_t>(i)];
            const CupPlayer& p = cup.players[static_cast<std::size_t>(index)];
            const std::uint32_t color = index == 0 ? 0xffffff : 0xff00;
            draw_rgb_text(canvas, palette(), *font_, std::to_string(i + 1) + ".", b.x + 4, y, color);
            draw_rgb_text(canvas, palette(), *font_, p.name, b.x + 0x28, y, color);
            draw_rgb_text(canvas, palette(), *font_, std::to_string(p.points), b.x + 0xd4, y, color);
            if (i < 3)
                draw_rgb_text(canvas, palette(), *font_, money(CupRules::prize(cup, -1 - i)), b.x + 0x118, y, color);
        }
        return;
    }
    const std::vector<int> order = sort_cup(cup, stage_ == 0 ? compare_times : compare_heats);
    const int last = std::min(first_ + 9, 20);
    const char* const groups[4] = {"A-HAUPT", "B-HAUPT", "C-HAUPT", "D-HAUPT"};
    for (int i = first_; i < last; ++i, y += 0x1c) {
        const int rank = i % 5;
        if (rank == 0) {
            canvas.fill_rect(b.x, y, b.width, 0x19, header);
            canvas.color = border;
            draw_string(canvas, *font_, groups[i / 5 & 3], b.x + 4, y);
            continue;
        }
        const std::size_t at = static_cast<std::size_t>(i / 5 * 4 + rank - 1);
        if (at >= order.size()) continue;
        const int index = order[at];
        const CupPlayer& p = cup.players[static_cast<std::size_t>(index)];
        const std::uint32_t color = index == 0 ? 0xffffff : 0xff00;
        draw_rgb_text(canvas, palette(), *font_, std::to_string(rank) + ".", b.x + 4, y, color);
        draw_rgb_text(canvas, palette(), *font_, p.name, b.x + 0x1c, y, color);
        draw_rgb_text(canvas, palette(), *font_, cup_time(p, session_.prefs.race_type), b.x + 0xc8, y, color);
        if (stage_ == 1) {
            draw_rgb_text(canvas, palette(), *font_, std::to_string(p.gain), b.x + 0x172, y, color);
            draw_rgb_text(canvas, palette(), *font_, money(p.prize), b.x + 0x1cc, y, color);
        } else if (at == 0) {
            draw_rgb_text(canvas, palette(), *font_, std::to_string(p.gain) + " - Beste Zeit", b.x + 0x168, y, color);
        }
    }
}

// OnQualifyingResults (0x42cec0), OnHeatResults (0x42c320), OnFinalResults (0x42d420)
int HeatResults::on_command(int id, int input) {
    PlayerFile& profile = session_.profile(1);
    const bool on = id == -1 || id == 0x76d;
    if (stage_ == 0) {
        if (id == 0x76e) {
            session_.players.save(profile);
            request_ = {Go::kOpen, 0, 0, "MainMenu.tbi", ""};
        } else if (on) {
            request_ = {Go::kRace, 0, 0, "", ""};
        }
    } else if (stage_ == 1) {
        if (on) {
            if (session_.cup().next_track(profile)) {
                session_.players.save(profile);
                request_ = {Go::kOpen, 0, 0, "upgrade.tbi", ""};
            } else {
                session_.cup_stage = 2;
                request_ = {Go::kOpen, 0, 0, "heat_results.tbi", ""};
            }
        }
    } else if (on || id == 0x76e) {
        if (on && profile.won_place <= 3) {
            request_ = {Go::kOpen, 0, 0, "circuit_results.tbi", ""};
        } else {
            clear_cup(profile);
            session_.players.save(profile);
            request_ = {Go::kOpen, 0, 0, "MainMenu.tbi", ""};
        }
    }
    return input;
}

// ---- circuit_results.tbi

// 0x0042d4e0
CupReward::CupReward(Resources& resources, Session& session)
    : Menu(resources, "circuit_results.tbi"), session_(session) {
    if (!ok()) return;
    font_ = resources.font("circuit_reward.tbf");
    const PlayerFile& profile = session_.profile(1);
    page().set_frame(0x44c, profile.cup.mode);
    for (const int id : {0x44d, 0x44e, 0x44f}) {
        Control* c = page().find(id);
        if (c == nullptr) continue;
        const int place = id - 0x44d;
        c->on_draw = [this, place](Control& b, Canvas& canvas) {  // DrawCupReward, 0x42d5a0
            b.draw(canvas);
            const Cup& cup = session_.profile(1).cup;
            const std::vector<int> order = sort_cup(cup, compare_points);
            if (font_ == nullptr || static_cast<int>(order.size()) <= place) return;
            const std::string& name =
                cup.players[static_cast<std::size_t>(order[static_cast<std::size_t>(place)])].name;
            const int x = (b.width - font_->text_width(name, -1, true)) / 2 + b.x;
            const int y = (b.height - font_->text_height(name, -1)) / 2 + b.y;
            canvas.color = 0xc;
            draw_string(canvas, *font_, name, x + 1, y + 1);
            canvas.color = kRewardColors[place];
            draw_string(canvas, *font_, name, x, y);
        };
    }
    resources.sound.stop_all();
    if (profile.won_place <= 3) {
        resources.sound.music(0);
        resources.sound.start(0xbc3);
        resources.sound.music_after(kResultMusic, 0xbc3);
    } else {
        resources.sound.music(kResultMusic);
    }
    if (profile.won_place == 1) resources.sound.start(kCupWinSounds[profile.cup.mode & 3]);
    open();
}

int CupReward::on_command(int id, int input) {
    if (id == -1 || (id >= 0x44c && id <= 0x44f)) {
        clear_cup(session_.profile(1));
        session_.players.save(session_.profile(1));
        request_ = {Go::kOpen, 0, 0, "MainMenu.tbi", ""};
    }
    return input;
}

}  // namespace funk::ui
