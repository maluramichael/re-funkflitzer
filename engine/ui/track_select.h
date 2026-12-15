#pragma once
// The page where one of the eight tracks is chosen (track_select.tbi, SetupTrackSelect 0x430860 and OnTrackSelect
// 0x430cc0 in src/menus/trackselect.cpp).
#include "flow/session.h"
#include "ui/menu.h"

namespace funk::ui {

class TrackSelect : public Menu {
public:
    TrackSelect(Resources& resources, Session& session);
    const TrackInfo* chosen() const { return chosen_; }

private:
    int on_command(int id, int input) override;
    void select(int button);                           // SelectTrackButton, 0x430960
    int track_input(Control& button, int input);       // OnTrackButton, 0x4309e0
    void draw_info(Control& control, Canvas& canvas);  // DrawTrackInfo, 0x430a50
    void start();                                      // StartChosenTrack, 0x430d40

    Session& session_;
    const TbFont* font_ = nullptr;
    int button_ = 0x9c5;  // g_trackButton, kept for the next time the page opens
    const TrackInfo* chosen_ = nullptr;
};

}  // namespace funk::ui
