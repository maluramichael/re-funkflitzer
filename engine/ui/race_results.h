#pragma once
// The page with the results of a race (race_results.tbi, SetupRaceResults 0x42f0d0, DrawRaceResults 0x42f220 and
// OnRaceResults 0x42f650 in src/menus/results.cpp). The turning car models of the original are not drawn.
#include "flow/session.h"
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

private:
    int on_command(int id, int input) override;
    void draw_results(Control& control, Canvas& canvas);

    Resources& resources_;
    Session& session_;
    const TbFont* title_font_ = nullptr;
    const TbFont* font_ = nullptr;
    const TbFont* friend_font_ = nullptr;
};

}  // namespace funk::ui
