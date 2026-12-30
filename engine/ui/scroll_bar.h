#pragma once
// MyScrollBar (type 0x43 of the shell, src/shell/scrollbar.cpp): the arrow up, the track, the arrow down and the thumb,
// each a run of frames of the control. A click on an arrow moves the value by its step, a click on the track by a page
// (OnInput, 0x408ab0). A held arrow or track repeats at once, after 500 ms and then every 125 ms; a held thumb is
// dragged until the button is let go, also with the pointer beside the bar.
#include <functional>

#include "ui/page.h"

namespace funk::ui {

struct ScrollRange {
    int min = 0;
    int max = 1;
    int page = 1;  // SetScrollBarRange, 0x4087d0
};

// Connects the scroll bar `id` of `page` to `value`, clamped to the range at once (SetScrollBarValue, 0x408870).
// `changed` runs when a click moves it (SetScrollBarTarget: the list redraws). Does nothing without the control.
void attach_scroll_bar(Page& page, int id, const ScrollRange& range, int& value, std::function<void()> changed);

}  // namespace funk::ui
