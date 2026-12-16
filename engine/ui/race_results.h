#pragma once
// The page with the results of a race (race_results.tbi, SetupRaceResults 0x42f0d0, DrawRaceResults 0x42f220 and
// OnRaceResults 0x42f650 in src/menus/results.cpp). The turning car models of the original sit next to each place;
// they are put over the page (overlay).
#include "flow/session.h"
#include "gfx/vehicle_display.h"
#include "ui/menu.h"

namespace funk::ui {

class RaceResults : public Menu {
public:
    RaceResults(Resources& resources, Session& session);
    // The lines of the table as the page draws them: "1.", the name and the time (or the points).
    struct Row {
        std::string place, name, value;
        std::uint32_t color = 0;  // COLORREF
    };
    std::vector<Row> rows() const;
    // The page redraws its table with every step (the draw handler asks for another redraw), and that turns the cars
    // by one angle.
    void step(const MouseState& state) override;
    // DrawRaceResults: a car for every place, at (0x84, y + 0x1a), in the friends mode at 0x5a.
    void overlay(Image& page) override;

private:
    int on_command(int id, int input) override;
    void draw_results(Control& control, Canvas& canvas);

    Resources& resources_;
    Session& session_;
    const TbFont* title_font_ = nullptr;
    const TbFont* font_ = nullptr;
    const TbFont* friend_font_ = nullptr;
    VehicleDisplay cars_;
};

}  // namespace funk::ui
