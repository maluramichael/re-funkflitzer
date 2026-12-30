#pragma once
// The pages of a cup (circuit, mode 1): the sign-in (circ_signin.tbi, src/menus/cupsignin.cpp), the question whether a
// cup under way goes on (cont_circuit.tbi) and the choice of the cup kind (circuit_sel.tbi, src/menus/trackmenu.cpp),
// the upgrade shop (upgrade.tbi, src/menus/upgradeshop.cpp), the ranking before a track (NextRace.tbi), the lists of
// qualifying, heats and the end of the cup (heat_results.tbi) and the winners rostrum (circuit_results.tbi,
// src/menus/cupresults.cpp). The sign-in shows the turning car models of the player; the other pages leave
// them out. The lists start where the original puts their scroll bar, which moves them.
#include <vector>

#include "flow/cheats.h"
#include "flow/session.h"
#include "gfx/vehicle_display.h"
#include "ui/menu.h"
#include "ui/widgets.h"

namespace funk::ui {

class CupSignIn : public Menu {
public:
    CupSignIn(Resources& resources, Session& session);
    void step(const MouseState& state) override;
    void key(int vk, int ch, bool shift, bool ctrl) override;
    // OnDrawPlayerStats (0x429a70): the four cars of the selected player, turning, over the page.
    void overlay(Image& page) override;
    // CollectPlayers: the players with a cup under way or finished, sorted by name
    std::vector<PlayerFile> listed() const;

private:
    int on_command(int id, int input) override;
    void draw_list(Control& control, Canvas& canvas);   // OnDrawPlayerList, 0x429340
    int list_input(Control& control, int input);        // OnPlayerListClick, 0x4297f0
    void draw_stats(Control& control, Canvas& canvas);  // OnDrawPlayerStats, 0x429a70, without the cars
    // The selected player when a cup is under way or finished, else null (the file is read once per name).
    const PlayerFile* stats_player();

    Session& session_;
    EditField edit_;
    int difficulty_ = 0;  // g_signInDifficulty
    int first_ = 0;       // the value of the scroll bar 0x2714: the first row of the list
    const TbFont* title_font_ = nullptr;
    const TbFont* list_font_ = nullptr;
    const TbFont* stat_font_ = nullptr;  // g_signInStatFont, chat.tbf
    VehicleDisplay cars_;
    std::string stats_name_;
    PlayerFile stats_;
    bool stats_valid_ = false;
    int stats_age_ = 0;  // steps since it was read
};

// delete_player.tbi: "delete the player?", the answer closes it (AskDeletePlayer, 0x429040)
class DeletePlayer : public Menu {
public:
    DeletePlayer(Resources& resources, Session& session);

private:
    int on_command(int id, int input) override;
    Session& session_;
};

class ContinueCup : public Menu {
public:
    ContinueCup(Resources& resources, Session& session);

private:
    int on_command(int id, int input) override;  // OnContinueDialog, 0x4288b0
    Session& session_;
};

class CupSelect : public Menu {
public:
    CupSelect(Resources& resources, Session& session);

private:
    int on_command(int id, int input) override;  // OnTrackKindDialog, 0x428e70
    int kind_input(Control& button, int input);  // OnTrackKindButton, 0x428bb0
    void draw_kind(Control& control, Canvas& canvas);
    void select(int kind);  // SelectTrackKind, 0x428e40
    std::vector<CupTrack> tracks_of(int kind);

    Session& session_;
    std::vector<CupTrack> random_tracks_;  // g_randomTracks, drawn again with every choice of the random cup
    const TbFont* font_ = nullptr;
};

class UpgradeShop : public Menu {
public:
    UpgradeShop(Resources& resources, Session& session);
    void buy(int part);  // BuyUpgrade, 0x431a30
    void key(int vk, int ch, bool shift, bool ctrl) override;

private:
    int on_command(int id, int input) override;  // OnUpgradeShop, 0x4318d0
    void show_levels();

    Resources& resources_;
    Session& session_;
    const TbFont* title_font_ = nullptr;
    const TbFont* price_font_ = nullptr;
    const TbFont* message_font_ = nullptr;
    const char* message_ = "";
    int message_time_ = 0;
    Cheats cheats_;  // empty: SetupUpgradeShop clears them
};

class CupRanking : public Menu {
public:
    CupRanking(Resources& resources, Session& session);

private:
    int on_command(int id, int input) override;  // OnRanking, 0x42c830
    void show_stages();                          // ShowCupStages, 0x42c6e0

    Session& session_;
    const TbFont* title_font_ = nullptr;
    const TbFont* font_ = nullptr;
    int first_ = 0;
};

// heat_results.tbi with the handlers of session.cup_stage: qualifying (0x42c8d0), heats (0x42bcd0), end (0x42cf50)
class HeatResults : public Menu {
public:
    HeatResults(Resources& resources, Session& session);

private:
    int on_command(int id, int input) override;
    void draw_list(Control& control, Canvas& canvas);

    Session& session_;
    int stage_ = 0;
    const TbFont* title_font_ = nullptr;
    const TbFont* font_ = nullptr;
    int first_ = 0;
};

class CupReward : public Menu {
public:
    CupReward(Resources& resources, Session& session);

private:
    int on_command(int id, int input) override;  // OnCupReward, 0x42d6b0
    Session& session_;
    const TbFont* font_ = nullptr;
};

}  // namespace funk::ui
