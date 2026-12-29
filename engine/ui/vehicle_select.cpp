#include "ui/vehicle_select.h"

#include "ui/text.h"

namespace funk::ui {

namespace {
// g_vehicleNames (0x46b764)
const char* const kVehicleNames[4] = {"BUGGY", "STADION-TRUCK", "MONSTER-TRUCK", "BAJA-BUG"};
// g_nextCar (0x463608): the car a click on the picture of the car leads to, minus one
constexpr int kNextCar[4] = {2, 3, 1, 0};

// the area the picture of the car takes on both pages: a click there counts as one on the car's button
bool over_car(const MouseState& m) {
    return m.x >= 0xe2 && m.x < 0x228 && m.y >= 0 && m.y < 0x110;
}

// OpenGarage (0x4322e0) loads the player first: the page depends on the car.
int load_car(Session& session) {
    PlayerFile& profile = session.profile(session.player);
    profile = session.players.load(session.player);
    return profile.car;
}

void set_flags(Page& page, int id, std::uint32_t flags) {
    if (Control* c = page.find(id)) c->flags |= flags;  // SetControlFlags (0x432f20)
}
}  // namespace

std::string garage_page(int car) {
    static const char* const pages[4] = {"main_buggy.tbi", "main_stadium.tbi", "main_monster.tbi", "main_baja.tbi"};
    return pages[(car - 1) & 3];
}

std::string paint_page(int car) {
    static const char* const pages[4] = {"paint_buggie.tbi", "paint_stadium.tbi", "paint_monster.tbi",
                                         "paint_baja.tbi"};
    return pages[(car - 1) & 3];
}

// 0x00432370
Garage::Garage(Resources& resources, Session& session)
    : Menu(resources, garage_page(load_car(session))), session_(session) {
    if (!ok()) return;
    font_ = resources.font("vselect.tbf");
    if (Control* c = page().find(0xa2a)) {
        c->on_change = [this](Control& b, int in) { return title_input(b, in); };
        c->on_draw = [this](Control& b, Canvas& canvas) { draw_title(b, canvas); };
    }
    for (const int id : {0xa2b, 0xa2c, 0xa2e, 0xa36}) set_flags(page(), id, 0xc);
    set_flags(page(), 0xa29, kFlagNoClick);
    page().set_frame(0xa35, profile().colors[static_cast<std::size_t>(profile().car - 1)] - 1);
    if (Control* c = page().find(0xa35)) c->on_change = [this](Control& b, int in) { return car_input(b, in); };
    open();
}

// 0x00432460: the title blinks four times
int Garage::title_input(Control& title, int input) {
    if (blinks_ > 0 && ++blink_ticks_ >= 19) {
        blink_ticks_ = 0;
        title_shown_ = !title_shown_;
        --blinks_;
        ++title.redraw;
    }
    return input;
}

// 0x00432560
int Garage::car_input(Control&, int input) {
    if ((input & 1) && (page().mouse.buttons & 6) && over_car(page().mouse)) input |= 0x300;
    return input;
}

// 0x004324c0
void Garage::draw_title(Control& title, Canvas& canvas) {
    title.draw(canvas);
    if (!title_shown_ || font_ == nullptr) return;
    const std::string text = profile().name + ", W\xc4HLEN  SIE  IHR   FAHRZEUG";
    const int x = (title.width - font_->text_width(text, -1, true)) / 2 + title.x;
    const int y = (title.height - font_->text_height(text, -1)) / 2 + title.y;
    draw_styled_text(canvas, palette(), *font_, text, x, y + 2, session_.player);
}

// 0x004326b0: a double click on a car goes on to the paint shop
void Garage::choose(int car, int input) {
    profile().car = car;
    session_.players.save(profile());
    if ((input & 1) && (page().mouse.buttons & 4))
        request_ = {Go::kOpen, 0, 0, paint_page(profile().car), ""};
    else
        request_ = {Go::kOpen, 0, 0, garage_page(profile().car), ""};
}

// 0x004325a0
int Garage::on_command(int id, int input) {
    switch (id) {
        case -1:
        case 0xa2d:  // PreviousGaragePlayer
            session_.players.save(profile());
            if (session_.player > 1) {
                --session_.player;
                request_ = {Go::kOpen, 0, 0, garage_page(session_.profile(session_.player).car), ""};
            } else {
                request_ = {Go::kGoBack, 3, 0, "", ""};
            }
            break;
        case 0xa2f:
            session_.players.save(profile());
            request_ = {Go::kOpen, 0, 0, paint_page(profile().car), ""};
            break;
        case 0xa30:
            request_ = {Go::kOpen, 0, 0, "", "about_veh.tbi"};
            break;
        case 0xa31:
            choose(3, input);
            break;
        case 0xa32:
            choose(2, input);
            break;
        case 0xa34:
            choose(1, input);
            break;
        case 0xa33:
            choose(4, input);
            break;
        case 0xa35:
            choose(kNextCar[(profile().car - 1) & 3] + 1, 0);
            break;
        default:
            break;
    }
    return input;
}

AboutCars::AboutCars(Resources& resources) : Menu(resources, "about_veh.tbi") {
    if (!ok()) return;
    show(0x1f49);
    open();
}

void AboutCars::show(int text) {
    for (const int id : {0x1f46, 0x1f47, 0x1f48, 0x1f49}) set_flags(page(), id, kFlagHidden | kFlagNoClick);
    if (Control* c = page().find(text)) c->flags &= ~static_cast<std::uint32_t>(kFlagHidden);
}

int AboutCars::on_command(int id, int input) {
    switch (id) {
        case 0x1f41:
            show(0x1f47);
            break;
        case 0x1f42:
            show(0x1f48);
            break;
        case 0x1f43:
            show(0x1f49);
            break;
        case 0x1f44:
            show(0x1f46);
            break;
        case 0x1f45:
            request_ = {Go::kClose, 0, 0, "", ""};
            break;
        default:
            break;
    }
    return input;
}

// 0x004327b0
PaintShop::PaintShop(Resources& resources, Session& session)
    : Menu(resources, paint_page(load_car(session))), session_(session) {
    if (!ok()) return;
    font_ = resources.font("paint.tbf");
    if (Control* c = page().find(0xa99)) {
        c->on_draw = [this](Control& b, Canvas& canvas) {
            b.draw(canvas);
            if (font_ == nullptr) return;
            const std::string text =
                profile().name + ", LACKIEREN  SIE  IHREN  " + kVehicleNames[(profile().car - 1) & 3];
            const int x = (b.width - font_->text_width(text, -1, true)) / 2 + b.x;
            const int y = (b.height - font_->text_height(text, -1)) / 2 + b.y;
            draw_styled_text(canvas, palette(), *font_, text, x, y + 2, session_.player);
        };
    }
    paint(profile().colors[static_cast<std::size_t>(profile().car - 1)], 0);
    for (const int id : {0xa93, 0xa92, 0xa91, 0xa94, 0xa95, 0xa96}) show(id, false);
    set_flags(page(), 0xa97, 0x201);
    if (Control* c = page().find(0xa97)) c->on_change = [this](Control& b, int in) { return animation_input(b, in); };
    set_flags(page(), session_.player < session_.human_count ? 0xa8f : 0xa98, 0xc);
    set_flags(page(), 0xa8d, 0xc);
    set_flags(page(), 0xa8e, 0xc);
    if (Control* c = page().find(0xa9a)) c->on_change = [this](Control& b, int in) { return area_input(b, in); };
    open();
}

// 0x00405150
void PaintShop::show(int id, bool shown) {
    if (Control* c = page().find(id)) {
        if (shown)
            c->flags &= ~static_cast<std::uint32_t>(kFlagHidden);
        else
            c->flags |= kFlagHidden;
        c->redraw = 1;
    }
}

// 0x004328e0: `color` from 1, a double click takes it
void PaintShop::paint(int color, int input) {
    page().set_frame(0xa9a, color - 1);
    profile().colors[static_cast<std::size_t>(profile().car - 1)] = color;
    if ((input & 1) && (page().mouse.buttons & 4)) next_player();
}

// 0x00432930
void PaintShop::next_player() {
    session_.players.save(profile());
    if (session_.player + 1 <= session_.human_count) {
        ++session_.player;
        request_ = {Go::kOpen, 0, 0, garage_page(session_.profile(session_.player).car), ""};
    } else {
        request_ = {Go::kGoOn, 3, 0, "", ""};
    }
}

// 0x00432970: the car rolls in frame by frame and out again; state 2 goes back to the garage
int PaintShop::animation_input(Control& car, int input) {
    if (state_ == 2) {
        if (car.frame > car.first_frame) {
            --car.frame;
            ++car.redraw;
        } else {
            session_.players.save(profile());
            request_ = {Go::kOpen, 0, 0, garage_page(profile().car), ""};
        }
    } else if (state_ == 0) {
        if (car.frame < car.frame_count - 1 + car.first_frame) {
            ++car.frame;
            ++car.redraw;
        } else {
            for (const int id : {0xa93, 0xa92, 0xa91, 0xa94, 0xa95, 0xa96}) show(id, true);
            state_ = 1;
        }
    }
    return input;
}

// 0x00432a50
int PaintShop::area_input(Control&, int input) {
    if (state_ == 1 && (input & 1) && (page().mouse.buttons & 6) && over_car(page().mouse)) input |= 0x300;
    return input;
}

// 0x00432b40
int PaintShop::on_command(int id, int input) {
    switch (id) {
        case 0xa93:
            paint(1, input);
            break;
        case 0xa92:
            paint(2, input);
            break;
        case 0xa91:
            paint(3, input);
            break;
        case 0xa94:
            paint(4, input);
            break;
        case 0xa95:
            paint(5, input);
            break;
        case 0xa96:
            paint(6, input);
            break;
        case -1:
        case 0xa90:
        case 0xa9a:
            state_ = 2;
            break;
        case 0xa8f:
        case 0xa98:
            next_player();
            break;
        default:
            break;
    }
    return input;
}

}  // namespace funk::ui
