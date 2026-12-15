#include "ui/track_select.h"

#include <cctype>
#include <cstdio>

#include "ui/text.h"

namespace funk::ui {

namespace {
// g_trackButtons (0x4635d4): the buttons of the tracks of the cups, in their order
constexpr int kTrackButtons[8] = {0x9c5, 0x9c6, 0x9c8, 0x9c7, 0x9ca, 0x9c9, 0x9cb, 0x9cc};
constexpr int kMainMenu = 0x9cd;
constexpr int kGo = 0x9ce;
constexpr int kInfo = 0x9cf;
constexpr int kDesert = 0x9d0;
const char* const kDifficulty[4] = {"Einfach", "Mittel", "Schwer", "H\xf6llisch"};  // g_difficultyNames (0x46b580)

std::string upper(std::string s) {
    for (char& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return s;
}
}  // namespace

// 0x00430860
TrackSelect::TrackSelect(Resources& resources, Session& session)
    : Menu(resources, "track_select.tbi"), session_(session) {
    if (!ok()) return;
    font_ = resources.font("edit.tbf");
    for (const int id : kTrackButtons) {
        if (Control* c = page().find(id)) c->on_change = [this](Control& b, int in) { return track_input(b, in); };
    }
    if (Control* c = page().find(kDesert)) c->flags |= kFlagNoClick;
    if (Control* c = page().find(kInfo)) c->on_draw = [this](Control& b, Canvas& canvas) { draw_info(b, canvas); };
    select(button_);
    open();
}

// 0x00430960
void TrackSelect::select(int button) {
    button_ = button;
    chosen_ = nullptr;
    if (button == kDesert) return;  // the track "desert" of the original is not in the installation
    for (int cup = 1; cup < 9; ++cup) {
        if (kTrackButtons[cup - 1] == button) chosen_ = session_.tracks.cup(cup);
    }
}

// 0x004309e0: the track shows its second picture while the mouse is over it, the last one when it is chosen
int TrackSelect::track_input(Control& button, int input) {
    if ((input & 1) && (page().mouse.buttons & 6)) input |= 0x300;
    const unsigned before = button.frame;
    const unsigned count = button.frame_count;
    if (count > 0) {
        if (button.id == button_)
            button.frame = button.first_frame + count - 1;
        else if (input & 1)
            button.frame = button.first_frame + (count > 1);
        else
            button.frame = button.first_frame;
    }
    if (before != button.frame) button.redraw = 1;
    return input;
}

// 0x00430a50: title, difficulty and description of the chosen track, the last one broken into lines
void TrackSelect::draw_info(Control& control, Canvas& canvas) {
    control.draw(canvas);
    if (chosen_ == nullptr || font_ == nullptr) return;
    const Palette& palette = this->palette();
    const int x = control.x + 0x1c;
    int y = control.y + 0x12;
    auto center = [&](const std::string& text) {
        return (control.width - font_->text_width(text, -1, true) - 0x38) / 2 + x;
    };
    auto line = [&](const std::string& text) {
        draw_rgb_text(canvas, palette, *font_, text, center(text), y, 0xff00);
        y += font_->text_height(text, -1);
    };
    // "Gartenkurs" is a garden course already, the others are named "<title> Strecke"
    const bool garden = upper(chosen_->title) == "GARTENKURS";
    line(upper("= " + chosen_->title + (garden ? "" : " Strecke") + " ="));
    line(std::string("Schwierigkeitsgrad: ") + kDifficulty[chosen_->difficulty & 3]);

    const std::string text = chosen_->description;
    std::size_t at = 0;
    while (at < text.size()) {
        while (at < text.size() && text[at] == ' ') ++at;
        if (at >= text.size()) break;
        std::size_t next = at + 1;
        std::size_t end = text.size();
        while (true) {
            if (next >= text.size()) {
                end = next;
                break;
            }
            if (font_->text_width(text.substr(at, next - at), -1, true) > control.width - 0x38) break;
            if (text[next] == ' ') end = next;
            ++next;
        }
        const std::string row = text.substr(at, end - at);
        line(row);
        if (end >= text.size()) break;
        at = end + 1;
    }
}

// 0x00430d40
void TrackSelect::start() {
    if (chosen_ == nullptr) return;
    session_.race.track = chosen_->name;
    session_.race.track_title = chosen_->title;
    request_ = {Go::kGoOn, 1, 0, "", ""};
}

// 0x00430cc0
int TrackSelect::on_command(int id, int input) {
    if (id == -1 || id == kMainMenu) {
        request_ = {Go::kGoBack, 1, 0, "", ""};
        return input;
    }
    if (id == kGo) {
        start();
        return input;
    }
    bool is_track = id == kDesert;
    for (const int b : kTrackButtons) is_track = is_track || id == b;
    if (is_track) {
        select(id);
        if ((input & 1) && (page().mouse.buttons & 4)) start();  // a double click starts the race
    }
    return input;
}

}  // namespace funk::ui
