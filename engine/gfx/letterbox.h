#pragma once
// A picture of fixed size (an 800x600 menu page) in a window of any size: one factor for both axes after section 5 of
// the playbook, centred, and around it the page itself blurred and darkened (section 6) or black.
#include "gfx/image.h"

namespace funk {

// The factor for a virt_w x virt_h picture on a screen_w x screen_h window: min of both axes, whole numbers where the
// whole number keeps at least 75 % of the size; never rounded up, because the menus have buttons at their edges.
float fit_scale(int screen_w, int screen_h, int virt_w, int virt_h);

// Where the picture lands: top left corner and size in window pixels.
struct Placement {
    float scale = 1.0f;
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
};
Placement place(int screen_w, int screen_h, int virt_w, int virt_h);

// The picture pixel under the middle of window pixel (wx, wy); false outside the picture. letterbox draws with the same
// rule, so a click always hits the pixel that is shown there.
bool to_picture(const Placement& at, int wx, int wy, int virt_w, int virt_h, int& px, int& py);

// The window picture: `page` nearest neighbour into `at`, the rest of the w x h image the page averaged to 32x24,
// stretched bilinearly and at half brightness (`blur`), or black.
Image letterbox(const Image& page, int w, int h, const Placement& at, bool blur);

}  // namespace funk
