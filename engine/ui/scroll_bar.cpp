#include "ui/scroll_bar.h"

#include <algorithm>
#include <cstring>
#include <memory>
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

// The state of MyScrollBar beyond the value: the part held down and the frame each part shows.
struct BarState {
    bool measured = false;
    int pressed = -1;                            // m_pressed: the first frame of the part held down
    int up = 0, track = 0, down = 0, thumb = 0;  // m_upFrame, m_trackFrame, m_downFrame, m_thumbFrame
    unsigned clock = 0;                          // timeGetTime: the menus step every 16 ms
    unsigned press_time = 0, repeat_time = 0;
    int drag_origin = 0;
};

constexpr unsigned kStepMs = 16;
constexpr unsigned kRepeatDelay = 125;  // m_repeatDelay of the constructor, 0x408730

// a part to hover and press: its first frame, the frames a press runs through and where it is on the page
struct Part {
    int frame = 0;
    int count = 1;
    Box rect;
};

// HandlePart, 0x4088e0: hover and press of one part; bit 0 the mouse is over it, 0x200 it fires (the press ran
// through its frames), 0x100 it is held. (The original also counts a press that started inside, g_unk0x010dbf88.)
int handle_part(Control& b, BarState& s, const Part& part, int& current) {
    Page& page = b.page;
    const int frame = part.frame, count = part.count;
    const int buttons = page.mouse.buttons;
    int result = part.rect.contains(page.mouse.x, page.mouse.y) ? 1 : 0;
    const int previous = current;
    if (!(result & 1)) {
        if (!buttons) current = frame;
        if (frame == s.pressed) {
            if (!buttons) {
                s.pressed = -1;
                page.active = nullptr;
            } else if (current < frame + count - 1) {
                ++current;
            }
        }
    } else if (frame == s.pressed) {
        const int last = frame + count - 1;
        if (current < last) ++current;
        if (current == last) {
            result |= 0x200;
            if (!buttons) {
                current = frame;
                b.redraw = 1;
                s.pressed = -1;
                page.active = nullptr;
            }
        }
    } else if (!buttons) {
        current = frame + (count > 1 ? 1 : 0);
    } else if (buttons & 2) {
        s.pressed = frame;
        page.active = &b;
        s.press_time = s.clock;
        s.repeat_time = 0;
    }
    if (previous != current) b.redraw = 1;
    return result | (frame == s.pressed ? 0x100 : 0);
}

// the repeat of a held arrow or track: at once, after 500 ms, then every 125 ms
bool repeat_due(BarState& s) {
    if (s.clock - s.press_time <= s.repeat_time) return false;
    s.repeat_time = s.repeat_time ? s.repeat_time + kRepeatDelay : std::max(kRepeatDelay, 500u);
    return true;
}

// what the page file says about the bar, and the range of its value
struct BarSetup {
    ScrollRange range;
    int step = 1;
    bool arrows = true;
};

// m_target and m_style of the page file: style 0x10 has no arrows
BarSetup read_setup(const Control& bar, const ScrollRange& range) {
    BarSetup setup;
    setup.range = range;
    if (setup.range.max <= 0) setup.range.max = 1;
    int style = 0;
    if (bar.data.extra.size >= 8) std::memcpy(&style, bar.data.extra.data + 4, 4);
    if (bar.data.extra.size >= 16) std::memcpy(&setup.step, bar.data.extra.data + 12, 4);
    setup.arrows = !(style & 0x10);
    return setup;
}

// dragging: the value under the thumb, to the nearest
int dragged_value(const Parts& p, float moved, int max, int value) {
    if (max > 0) {
        const float pixels = static_cast<float>(p.travel) / static_cast<float>(max);
        if (pixels > 0.0f) return static_cast<int>(std::min((pixels * 0.5 + moved) / pixels, double(max)));
    }
    return value;
}

// MyScrollBar beyond its control: the setup from the page file, the value it moves and the state of its parts. The
// input and the drawing of the control share one.
class ScrollBar {
public:
    ScrollBar(const BarSetup& setup, int& value, std::function<void()> changed)
        : setup_(setup), value_(value), changed_(std::move(changed)) {}

    int input(Control& b, int in);
    void draw(const Control& b, Canvas& canvas) const;

private:
    void handle_thumb(Control& b, const Parts& p, float thumb, int count);
    void handle_track(Control& b, const Parts& p, float thumb);

    BarSetup setup_;
    int& value_;
    std::function<void()> changed_;
    BarState state_;
};

// The thumb: a press remembers where it took the thumb, holding it drags. Outside the picture the pointer has no
// position and a dragged thumb stays where it is; the original has no such place.
void ScrollBar::handle_thumb(Control& b, const Parts& p, float thumb, int count) {
    BarState& s = state_;
    Box rect = frame_box(b, p.thumb);
    int& along = p.across ? rect.x : rect.y;
    along = static_cast<int>(static_cast<float>(along) + (thumb - static_cast<float>(p.inset)));
    handle_part(b, s, {p.thumb, count, rect}, s.thumb);
    if (p.thumb != s.pressed) return;
    const MouseState& mouse = b.page.mouse;
    const int at = p.across ? mouse.x : mouse.y;
    if (s.repeat_time && mouse.valid) {
        value_ = dragged_value(p, static_cast<float>(at - s.drag_origin), setup_.range.max, value_);
    } else if (!s.repeat_time) {
        s.repeat_time = 1;
        s.drag_origin = static_cast<int>(static_cast<float>(at) - thumb);
    }
}

// the track: a page towards the pointer, repeated while it is held
void ScrollBar::handle_track(Control& b, const Parts& p, float thumb) {
    BarState& s = state_;
    const Box track = frame_box(b, p.track);
    if (!(handle_part(b, s, {p.track, 1, track}, s.track) & 0x200) || !repeat_due(s)) return;
    const Box knob = frame_box(b, p.thumb);
    const int start = static_cast<int>(static_cast<float>(p.across ? track.x : track.y) + thumb);
    const int end =
        static_cast<int>(static_cast<float>((p.across ? knob.w : knob.h) + (p.across ? track.x : track.y)) + thumb);
    const int mouse = p.across ? b.page.mouse.x : b.page.mouse.y;
    if (mouse < start)
        value_ -= setup_.range.page;
    else if (mouse > end)
        value_ += setup_.range.page;
}

// OnInput, 0x408ab0: the arrows, the thumb and the track in this order, each until one is held
int ScrollBar::input(Control& b, int in) {
    BarState& s = state_;
    s.clock += kStepMs;
    const Parts p = measure(b);
    if (!s.measured) {
        s.measured = true;
        s.up = p.up;
        s.track = p.track;
        s.down = p.down;
        s.thumb = p.thumb;
    }
    const int count = std::max(1, static_cast<int>(b.frame_count));
    const int before = value_;
    const float thumb = thumb_at(p, value_, setup_.range.max);
    if ((handle_part(b, s, {p.up, count, frame_box(b, p.up)}, s.up) & 0x200) && setup_.arrows && repeat_due(s))
        value_ -= setup_.step;
    if (p.up != s.pressed && (handle_part(b, s, {p.down, count, frame_box(b, p.down)}, s.down) & 0x200) &&
        setup_.arrows && repeat_due(s))
        value_ += setup_.step;
    if (p.up != s.pressed && p.down != s.pressed) handle_thumb(b, p, thumb, count);
    if (p.up != s.pressed && p.down != s.pressed && p.thumb != s.pressed) handle_track(b, p, thumb);
    value_ = std::clamp(value_, setup_.range.min, setup_.range.max);
    if (value_ != before) {
        b.redraw = 1;
        if (changed_) changed_();
    }
    return s.pressed > 0 ? (in | 0x100) : in;
}

// Draw, 0x408fc0: the track, the arrows, the thumb where the value puts it, each in the frame it shows
void ScrollBar::draw(const Control& b, Canvas& canvas) const {
    const Anim* anim = b.page.anim();
    if ((b.flags & kFlagHidden) || anim == nullptr) return;
    const BarState& s = state_;
    const Parts p = measure(b);
    const auto shown = [&s](int part, int now) { return static_cast<unsigned>(s.measured ? now : part); };
    const int x = b.origin_x + b.x, y = b.origin_y + b.y;
    anim->draw(canvas, shown(p.track, s.track), x, y, 0);
    if (setup_.arrows) {
        anim->draw(canvas, shown(p.up, s.up), x, y, 0);
        anim->draw(canvas, shown(p.down, s.down), x, y, 0);
    }
    const int t = static_cast<int>(thumb_at(p, value_, setup_.range.max)) - p.inset;
    anim->draw(canvas, shown(p.thumb, s.thumb), p.across ? x + t : x, p.across ? y : y + t, 0);
}

}  // namespace

void attach_scroll_bar(Page& page, int id, const ScrollRange& range, int& value, std::function<void()> changed) {
    Control* control = page.find(id);
    if (control == nullptr || page.anim() == nullptr) return;
    const BarSetup setup = read_setup(*control, range);
    value = std::clamp(value, setup.range.min, setup.range.max);
    control->flags |= kFlagTick;
    auto bar = std::make_shared<ScrollBar>(setup, value, std::move(changed));
    control->on_change = [bar](Control& b, int in) { return bar->input(b, in); };
    control->on_draw = [bar](Control& b, Canvas& canvas) { bar->draw(b, canvas); };
}

}  // namespace funk::ui
