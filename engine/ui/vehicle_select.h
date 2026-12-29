#pragma once
// The pages where a player chooses the car (main_buggy, main_stadium, main_monster, main_baja) and paints it
// (paint_buggie, paint_stadium, paint_monster, paint_baja); src/menus/vehicleselect.cpp and paintshop.cpp.
#include "flow/session.h"
#include "ui/menu.h"

namespace funk::ui {

// The page file of the garage or the paint shop of a car type 1 to 4.
std::string garage_page(int car);
std::string paint_page(int car);

class Garage : public Menu {
public:
    Garage(Resources& resources, Session& session);

private:
    int on_command(int id, int input) override;
    int title_input(Control& title, int input);  // OnGarageTitle, 0x432460
    int car_input(Control& car, int input);      // OnGarageCar, 0x432560
    void draw_title(Control& title, Canvas&);    // DrawGarageTitle, 0x4324c0
    void choose(int car, int input);             // ChooseCar, 0x4326b0
    PlayerFile& profile() { return session_.profile(session_.player); }

    Session& session_;
    const TbFont* font_ = nullptr;
    int blinks_ = 4;
    bool title_shown_ = true;
    int blink_ticks_ = 0;  // 300 ms are 19 steps of 16 ms
};

// The dialog about the four cars (about_veh.tbi): a button per car shows its text.
class AboutCars : public Menu {
public:
    explicit AboutCars(Resources& resources);  // SetupAboutVehicle, 0x4321e0

private:
    int on_command(int id, int input) override;  // OnAboutVehicle, 0x432270
    void show(int text);                         // ShowAboutPage, 0x432200
};

class PaintShop : public Menu {
public:
    PaintShop(Resources& resources, Session& session);

private:
    int on_command(int id, int input) override;
    int animation_input(Control& car, int input);  // OnPaintAnimation, 0x432970
    int area_input(Control& area, int input);      // OnPaintArea, 0x432a50
    void paint(int color, int input);              // PaintCar, 0x4328e0
    void show(int id, bool shown);                 // ShowButton, 0x405150
    void next_player();                            // NextGaragePlayer, 0x432930
    PlayerFile& profile() { return session_.profile(session_.player); }

    Session& session_;
    const TbFont* font_ = nullptr;
    int state_ = 0;  // 0 the car rolls in, 1 choosing the colour, 2 back to the garage
};

}  // namespace funk::ui
