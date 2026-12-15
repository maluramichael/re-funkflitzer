#pragma once
// Background mode for test runs: window off all screens, never active, no fullscreen, no sound, no message boxes.
// On with FUNKFLITZER_BACKGROUND (any value except empty and "0") or -background.
#include "re/background.h"

namespace funk {

inline bool background_mode() {
    return re::background_mode("FUNKFLITZER_BACKGROUND");
}

}  // namespace funk
