#include "ui/scroll_bar.h"

#include <algorithm>
#include <cstring>
#include <utility>

namespace funk::ui {

namespace {

struct Box {
    int x = 0, y = 0, w = 0, h = 0;
    bool contains(int px, int py) const { return px >= x && px <= x + w && py >= y && py <= y + h; }
};

Box frame_box(const Control& c, int frame) {
    Box b;
    if (c.page.anim()) c.page.anim()->frame_rect(frame, b.x, b.y, b.w, b.h);
    b.x += c.origin_x + c.x;
    b.y += c.origin_y + c.y;
    return b;
}

// Measure, 0x4091d0: where the parts are, as frames of the control
struct Parts {
    int up, track, down, thumb;
    int inset = 0, travel = 1;
    bool across = false;  // m_style & 2: a horizontal bar
};

Parts measure(const Control& c) {
    const int first = static_cast<int>(c.first_frame);
    const int count = std::max(1, static_cast<int>(c.frame_count));
    Parts p{first, first + count, first + count + 1, first + 1 + count * 2};
    const Box track = frame_box(c, p.track), thumb = frame_box(c, p.thumb);
    p.across = track.w > track.h;
    p.inset = p.across ? thumb.x - track.x : thumb.y - track.y;
    p.travel = std::max(1, p.across ? track.w - thumb.w : track.h - thumb.h);
    return p;
}

float thumb_at(const Parts& p, int value, int max) {
    return max ? std::clamp(static_cast<float>(value) * static_cast<float>(p.travel) / static_cast<float>(max), 0.0f,
                            static_cast<float>(p.travel))
               : 0.0f;
}

}  // namespace

void attach_scroll_bar(Page& page, int id, const ScrollRange& r, int& value, std::function<void()> changed) {
    Control* bar = page.find(id);
    if (bar == nullptr || page.anim() == nullptr) return;
    ScrollRange range = r;
    if (range.max <= 0) range.max = 1;
    value = std::clamp(value, range.min, range.max);
    // m_target and m_style of the page file: style 0x10 has no arrows
    int style = 0;
    if (bar->data.extra.size >= 8) std::memcpy(&style, bar->data.extra.data + 4, 4);
    int step = 1;
    if (bar->data.extra.size >= 16) std::memcpy(&step, bar->data.extra.data + 12, 4);
    const bool arrows = !(style & 0x10);
    bar->flags |= kFlagTick;

    bar->on_change = [&page, &value, range, step, arrows, changed = std::move(changed)](Control& b, int in) {
        if (!(in & 1) || !(page.mouse.buttons & 2)) return in;
        const Parts p = measure(b);
        const int mx = page.mouse.x, my = page.mouse.y;
        const int before = value;
        if (arrows && frame_box(b, p.up).contains(mx, my)) {
            value -= step;
        } else if (arrows && frame_box(b, p.down).contains(mx, my)) {
            value += step;
        } else if (frame_box(b, p.track).contains(mx, my)) {
            const Box track = frame_box(b, p.track), thumb = frame_box(b, p.thumb);
            const float t = thumb_at(p, value, range.max);
            const int start = static_cast<int>((p.across ? track.x : track.y) + t);
            const int end = static_cast<int>((p.across ? thumb.w : thumb.h) + (p.across ? track.x : track.y) + t);
            const int mouse = p.across ? mx : my;
            if (mouse < start)
                value -= range.page;
            else if (mouse > end)
                value += range.page;
        }
        value = std::clamp(value, range.min, range.max);
        if (value != before) {
            b.redraw = 1;
            if (changed) changed();
        }
        return in | 0x100;
    };

    // Draw, 0x408fc0: the track, the arrows, the thumb where the value puts it
    bar->on_draw = [&value, range, arrows](Control& b, Canvas& canvas) {
        const Anim* anim = b.page.anim();
        if ((b.flags & kFlagHidden) || anim == nullptr) return;
        const Parts p = measure(b);
        const int x = b.origin_x + b.x, y = b.origin_y + b.y;
        anim->draw(canvas, static_cast<unsigned>(p.track), x, y, 0);
        if (arrows) {
            anim->draw(canvas, static_cast<unsigned>(p.up), x, y, 0);
            anim->draw(canvas, static_cast<unsigned>(p.down), x, y, 0);
        }
        const int t = static_cast<int>(thumb_at(p, value, range.max)) - p.inset;
        anim->draw(canvas, static_cast<unsigned>(p.thumb), p.across ? x + t : x, p.across ? y : y + t, 0);
    };
}

}  // namespace funk::ui
