#include "ui/page.h"

#include <algorithm>

namespace funk::ui {

// 0x0043d2b0
Control::Control(Page& p, const ButtonData& d)
    : data(d),
      type(d.type),
      id(d.id),
      x(d.x),
      y(d.y),
      width(d.width),
      height(d.height),
      flags(d.flags),
      state(d.state),
      origin_x(d.origin_x),
      origin_y(d.origin_y),
      page(p) {
    const Anim* anim = p.anim();
    first_frame = anim ? static_cast<unsigned>(anim->data.sequence_start(d.sequence)) : 0;
    frame_count = anim ? static_cast<unsigned>(anim->data.sequence_length(d.sequence)) : 0;
    frame = first_frame + (state ? frame_count - 1 : 0);
}

// 0x0043d510
void Control::draw(Canvas& canvas) {
    const Anim* anim = page.anim();
    if ((flags & kFlagHidden) || anim == nullptr) return;
    if (frame || data.sequence) {
        const unsigned saved = canvas.mode;
        // a passive control is drawn stippled, every second pixel
        canvas.mode =
            (flags & kFlagPassive) ? (canvas.mode | kStipple) : (canvas.mode & ~static_cast<unsigned>(kStipple));
        anim->draw(canvas, frame, origin_x + x, origin_y + y, 0, static_cast<int>(frame) != last_frame);
        canvas.mode = saved;
        last_frame = static_cast<int>(frame);
    }
}

int Control::input(int in) {
    MouseState& m = page.mouse;
    switch (type) {
        case 3:  // toggle button
        {
            bool toggled = false;
            if ((m.buttons & 6) && this != page.active && (in & 1)) {
                state = !state;
                toggled = true;
            }
            const unsigned target = first_frame + (state ? frame_count - 1 : 0);
            if (frame < target) {
                ++frame;
                redraw = 1;
            } else if (frame > target) {
                --frame;
                redraw = 1;
            }
            if (frame == target) {
                if (page.active == this || toggled) {
                    in |= 0x200;
                    page.active = nullptr;
                }
            } else {
                page.active = this;
            }
            return in | 0x100;
        }
        case 1:  // push buttons
        case 2:
        case 5:
        case 6:
            return input_push(in);
        default:  // TBHotspot::OnInput
            if (m.buttons & 2) in |= 0x200;
            return in;
    }
}

// 0x0044af70
int Control::input_push(int in) {
    MouseState& m = page.mouse;
    if (in & 4) return 0;
    const unsigned last = first_frame + frame_count - 1;
    switch (type) {
        case 1: {
            if (m.buttons) {
                page.pressed_on_active = false;
            } else if (in & 1) {
                if (this == page.active) page.pressed_on_active = true;
            } else if (this == page.active) {
                in = in ? in | 1 : 0;
            }
            const unsigned before = frame;
            if ((in & 1) && m.buttons) {
                if (before < last) frame = before + 1;
            } else {
                frame = first_frame;
            }
            if (before != frame) redraw = 1;
            page.active = m.buttons ? this : nullptr;
            if (m.buttons) return in | 0x100;
            if (in & 1) return in | 0x200;
            break;
        }
        case 2:
            if (in & 1) {
                ++frame;
                if (frame >= first_frame + frame_count) frame = first_frame + 1;
                redraw = 1;
                in |= 0x100;
                if (m.buttons & 2) return in | 0x200;
            } else if (frame != first_frame) {
                redraw = 1;
                frame = first_frame;
                return in;
            }
            break;
        case 5:
            if ((in & 1) || page.active == this) {
                redraw = 1;
                ++frame;
                if (frame >= first_frame + frame_count) {
                    if (m.buttons & 8) {
                        frame = first_frame + 1;
                        return in | 0x300;
                    }
                    if (!m.buttons) {
                        page.active = nullptr;
                        frame = first_frame;
                        return in;
                    }
                    --frame;
                    return in;
                }
                page.active = this;
                return in;
            }
            break;
        case 6: {
            if (m.buttons) {
                page.pressed_on_active = false;
            } else if (in) {
                if (this == page.active) page.pressed_on_active = true;
            } else if (this == page.active) {
                in = page.pressed_on_active ? 1 : 0;
            }
            const unsigned before = frame;
            if (!(in & 1)) {
                frame = first_frame;
                if (this == page.active && !m.buttons) page.active = nullptr;
            } else if (this == page.active) {
                if (before < last) {
                    frame = before + 1;
                } else if (!m.buttons) {
                    frame = first_frame;
                    redraw = 1;
                    page.active = nullptr;
                    in |= 0x300;
                }
            } else if (!m.buttons) {
                frame = (1 < frame_count) + first_frame;
            } else if (m.buttons & 2) {
                page.active = this;
            }
            if (before != frame) redraw = 1;
            in |= page.active == this ? 0x100 : 0;
            break;
        }
        default:
            break;
    }
    return in;
}

Page::Page(Resources& resources, const std::string& name, bool to_origin) : resources_(resources) {
    const PageData* data = resources.page(name);
    if (data == nullptr) {
        error_ = resources.error();
        return;
    }
    anim_ = resources.anim(data->anim);
    if (anim_ == nullptr) {
        error_ = resources.error();
        return;
    }
    for (const ButtonData& b : data->buttons) controls_.push_back(std::make_unique<Control>(*this, b));
    // the original keeps the list by page and id; the controls are drawn from the lowest id up
    std::stable_sort(controls_.begin(), controls_.end(), [](const auto& a, const auto& b) { return a->id < b->id; });
    // TBInterface::Load: the box around all controls
    int left = 0x1e61, top = 0x1e61, right = 0, bottom = 0;
    for (const auto& c : controls_) {
        left = std::min(left, c->x);
        top = std::min(top, c->y);
        right = std::max(right, c->x + c->width);
        bottom = std::max(bottom, c->y + c->height);
    }
    if (to_origin) {
        for (auto& c : controls_) {
            c->x -= left;
            c->y -= top;
        }
        right -= left;
        bottom -= top;
        left = top = 0;
    }
    width_ = right - left;
    height_ = bottom - top;
    ok_ = true;
}

Control* Page::find(int id) {
    for (auto& c : controls_) {
        if (c->id == id) return c.get();
    }
    return nullptr;
}

void Page::draw(Canvas& canvas) {
    for (auto& c : controls_) {
        if (c->on_draw)
            c->on_draw(*c, canvas);
        else
            c->draw(canvas);
    }
}

// 0x00433240
int Page::click_control(int id, int input) {
    Control* c = find(id);
    if (c == nullptr) return 0;
    if (!(c->flags & kFlagNoClick)) input = c->on_change ? c->on_change(*c, input) : c->input(input);
    if (input & 0x200) {
        if (c->on_release)
            input = c->on_release(c->id, input);
        else if (on_command)
            input = on_command(c->id, input);
    }
    return input;
}

// 0x004332b0: the controls after `id` that ask for the click of the one before
void Page::click_following(int id) {
    bool after = id == 0;
    for (std::size_t i = controls_.size(); i-- > 0;) {
        Control* c = controls_[i].get();
        if (!after) {
            after = c->id == id;
            continue;
        }
        if (c->flags & kFlagFollow) click_control(c->id, 0);
    }
}

// 0x00433000
void Page::step(const MouseState& state) {
    mouse = state;
    if (active != nullptr) {
        Control* button = active;
        const int inside = mouse.valid && button->contains(mouse.x, mouse.y);
        if (click_control(button->id, inside) & 0x100) {
            click_following(0);
            return;
        }
    }
    // highest id first; the list can change under the loop (a handler adds or removes controls), so go by id
    std::vector<int> ids;
    for (std::size_t i = controls_.size(); i-- > 0;) ids.push_back(controls_[i]->id);
    for (const int id : ids) {
        Control* c = find(id);
        if (c == nullptr) continue;
        const bool over = mouse.valid && c->contains(mouse.x, mouse.y);
        if (c != active && !(c->flags & kFlagPassive) && ((over && (mouse.buttons & 6)) || (c->flags & kFlagTick))) {
            if (click_control(id, over) & 0x100) {
                click_following(id);
                return;
            }
        }
    }
}

// 0x0043daa0
int Page::set_frame(int id, int n) {
    Control* c = find(id);
    if (c == nullptr) return 0;
    const int previous = static_cast<int>(c->frame) - static_cast<int>(c->first_frame);
    const unsigned frame = c->first_frame + static_cast<unsigned>(n);
    if (c->frame != frame) {
        c->frame = frame;
        c->redraw = 1;
    }
    return previous;
}

}  // namespace funk::ui
