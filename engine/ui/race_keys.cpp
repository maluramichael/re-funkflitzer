#include "ui/race_keys.h"

#include <algorithm>
#include <array>
#include <utility>

#include "ui/text.h"
#include "ui/widgets.h"

namespace funk::ui {

RaceKeys::RaceKeys(Resources& resources, Session& session)
    : Menu(resources, "race_setup.tbi"), session_(session), fields_(session) {
    if (!ok()) return;
    font_ = resources.font("race_setup.tbf");
    // the device of each player
    constexpr std::array<int, 2> kDevicePictures{0xc81, 0xc82}, kLabelPictures{0xc93, 0xc94};
    for (std::size_t i = 0; i < session.bindings.size(); ++i) {
        if (!session.original)
            use_present_device(session.bindings[i], [&session](int n) { return session.joystick_present(n); });
        const int device = session.bindings[i].device;
        page().set_frame(kDevicePictures[i], device);
        page().set_frame(kLabelPictures[i], device == kMouseDevice ? 1 : 0);
    }
    for (const auto& [id, seat] : {std::pair<int, int>{0xc91, 1}, {0xc92, 2}}) {
        if (Control* c = page().find(id))
            c->on_draw = [this, seat = seat](Control& b, Canvas& canvas) { draw_name(b, seat, canvas); };
    }
    // DrawBindingButton (0x42f7c0) and the colours of DrawBinding (0x42f870). In the original the fields only show the
    // keys, a click on them does nothing; binding them here is an addition that original mode turns off.
    const auto color = [this](std::uint32_t rgb) { return find_nearest(palette(), rgb, 10, 0xec); };
    fields_.attach(page(),
                   {{0xc88, DriveControl::kAccelerate, 0},
                    {0xc8a, DriveControl::kBrake, 0},
                    {0xc87, DriveControl::kTurnLeft, 0},
                    {0xc89, DriveControl::kTurnRight, 0},
                    {0xc8b, DriveControl::kFire, 0},
                    {0xc8c, DriveControl::kAccelerate, 1},
                    {0xc8f, DriveControl::kBrake, 1},
                    {0xc8d, DriveControl::kTurnLeft, 1},
                    {0xc8e, DriveControl::kTurnRight, 1},
                    {0xc90, DriveControl::kFire, 1}},
                   resources.font("calculator.tbf"), {color(0x004008), color(0x54e311), color(0xfcfcfc)},
                   !session.original);
    // OnSwapStatus (0x42fb80) on g_swapStatusChoices
    const std::vector<int> sides = {0xc83, 0xc84};
    for (const int id : sides) {
        Control* c = page().find(id);
        if (c == nullptr) continue;
        c->on_change = [this, sides](Control& b, int in) {
            int chosen = std::clamp(session_.prefs.flip_view, 0, 1);
            const int out = choice_input(b, in, sides, chosen, page().mouse.buttons);
            session_.prefs.flip_view = chosen;
            return out;
        };
        c->on_change(*c, 0);
    }
    open();
}

// A name that is too long keeps its end inside the box.
void RaceKeys::draw_name(Control& box, int seat, Canvas& canvas) {
    box.draw(canvas);
    if (font_ == nullptr) return;
    const std::string name = session_.players.load(seat).name;
    const int spare = box.width - font_->text_width(name, -1, true);
    const int x = box.x + (spare < 0 ? spare : spare / 2);
    const int y = box.y + (box.height - font_->text_height(name, -1)) / 2 - 1;
    draw_styled_text(canvas, palette(), *font_, name, x, y, seat);
}

int RaceKeys::on_command(int id, int input) {
    if (fields_.start(id)) return input;
    fields_.finish();
    if (id == -1 || id == 0xc85)
        request_ = {Go::kKeysDone, 1, 0, "", ""};
    else if (id == 0xc86)
        request_ = {Go::kKeysDone, 0, 0, "", ""};
    return input;
}

void RaceKeys::step(const MouseState& state) {
    Menu::step(state);
    fields_.step();
}

void RaceKeys::key(int vk, int, bool, bool) {
    fields_.key(vk);
}

void RaceKeys::key_up(int vk) {
    fields_.key_up(vk);
}

}  // namespace funk::ui
