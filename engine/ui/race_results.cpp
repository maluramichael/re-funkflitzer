#include "ui/race_results.h"

#include <cstdio>

#include "ui/text.h"

namespace funk::ui {

namespace {
constexpr int kStepMs = 16;  // MenuScreen steps the flow every 16 ms
constexpr int kMainMenu = 0x8fd;
constexpr int kAgain = 0x8fe;
constexpr int kNewTrack = 0x8ff;
constexpr int kTable = 0x901;

// ticks of 1/60 s as the page shows them: "m:ss:hh" or "s:hh"
std::string time_text(std::uint32_t time) {
    const unsigned hundredths = time % 60 * 100 / 60;
    unsigned seconds = time / 60;
    const unsigned minutes = seconds / 60;
    seconds %= 60;
    char out[32];
    if (minutes)
        std::snprintf(out, sizeof(out), "%u:%02u:%02u", minutes, seconds, hundredths);
    else
        std::snprintf(out, sizeof(out), "%u:%02u", seconds, hundredths);
    return out;
}
}  // namespace

RaceResults::RaceResults(Resources& resources, Session& session)
    : Menu(resources, "race_results.tbi"), resources_(resources), session_(session) {
    if (!ok()) return;
    title_font_ = resources.font("race_results1.tbf");
    font_ = resources.font("race_results2.tbf");
    friend_font_ = resources.font("friend_results.tbf");
    if (const ResBlock* block = resources.block("results.rbx")) {
        cars_.open(*block, [&resources](const std::string& name) { return resources.find(name); });
    }
    if (Control* c = page().find(kTable)) c->on_draw = [this](Control& b, Canvas& canvas) { draw_results(b, canvas); };
    open();
}

std::vector<RaceResults::Row> RaceResults::rows() const {
    std::vector<Row> out;
    const RaceSetup& race = session_.race;
    int place = 0;
    for (const RacerResult& r : session_.result.order) {
        const RacerEntry& e = race.entries[static_cast<std::size_t>(r.entry)];
        Row row;
        row.place = std::to_string(++place) + ".";
        row.name = e.name;
        row.value =
            (session_.prefs.race_type == 0 ? std::to_string(r.laps_done) + " - " : std::string()) + time_text(r.time);
        // computer cars grey, the first human cyan, the second yellow
        const bool first = !session_.profiles.empty() && session_.profiles[0].name == e.name;
        row.color = !e.human ? 0xa0a0a0 : (first ? 0xffff00 : 0xffff);
        out.push_back(row);
    }
    return out;
}

// 0x0042f220
void RaceResults::draw_results(Control& control, Canvas& canvas) {
    control.draw(canvas);
    const std::vector<Row> table = rows();
    if (table.empty() || title_font_ == nullptr || font_ == nullptr || friend_font_ == nullptr) return;
    auto centered = [&](const TbFont& f, const std::string& text, int y, std::uint32_t color) {
        draw_rgb_text(canvas, palette(), f, text, (800 - f.text_width(text, -1, true)) / 2, y, color);
    };
    centered(*title_font_, table[0].name + " gewinnt auf dem", 0x7a, 0xffffff);
    centered(*title_font_, session_.race.track_title + "-Kurs!", 0xa8, 0xffffff);
    centered(*font_, "RENNERGEBNISSE", 0xde, 0xa0a0a0);
    int y = 0x10a;
    for (const Row& row : table) {
        if (session_.mode == 2) {
            draw_rgb_text(canvas, palette(), *friend_font_, row.place, 0x8e, y, row.color);
            draw_rgb_text(canvas, palette(), *friend_font_, row.name, 0xb2, y, row.color);
            draw_rgb_text(canvas, palette(), *friend_font_, row.value, 0x174, y, row.color);
        } else {
            draw_rgb_text(canvas, palette(), *font_, row.place, 0xac, y, row.color);
            draw_rgb_text(canvas, palette(), *font_, row.name, 0xe2, y, row.color);
            draw_rgb_text(canvas, palette(), *font_, row.value, 0x200, y, row.color);
        }
        y += 0x34;
    }
    control.redraw++;
}

void RaceResults::step(const MouseState& state) {
    Menu::step(state);
    cars_.advance(kStepMs);
}

// 0x0042f220 (the Load and Draw calls)
void RaceResults::overlay(Image& page) {
    if (!cars_.is_open()) return;
    const RaceSetup& race = session_.race;
    const std::vector<RacerResult>& order = session_.result.order;
    int y = 0x10a;
    for (int place = 0; place < static_cast<int>(order.size()) && place < VehicleDisplay::kSlots; ++place, y += 0x34) {
        const RacerEntry& e = race.entries[static_cast<std::size_t>(order[static_cast<std::size_t>(place)].entry)];
        if (!cars_.load(place, (e.vehicle - 1) & 3, e.paint, !e.human)) continue;
        VehicleDisplay::compose(page, cars_.draw(place), session_.mode == 2 ? 0x5a : 0x84, y + 0x1a);
    }
}

// 0x0042f650
int RaceResults::on_command(int id, int input) {
    if (id == -1 || id == kMainMenu || id == kNewTrack || id == kAgain) {
        resources_.sound.stop_all();  // CloseRaceResults
        if (id == kNewTrack) resources_.sound.music(10);
    }
    switch (id) {
        case -1:
        case kMainMenu:
            request_ = {Go::kOpen, 0, 0, "MainMenu.tbi", ""};
            break;
        case kNewTrack:  // Unk0x00430300: the track page, the cup goes on elsewhere
            request_ = session_.mode == 1 ? Request{Go::kOpen, 0, 0, "MainMenu.tbi", ""}
                                          : Request{Go::kOpen, 0, 0, "track_select.tbi", ""};
            break;
        case kAgain:
            request_ = {Go::kRace, 0, 0, "", ""};
            break;
        default:
            break;
    }
    return input;
}

}  // namespace funk::ui
