#pragma once
// Interface pages (.tbi, TBInterface::Load in src/shell/interface.cpp): the name of the animation with the pictures
// and the list of controls with position, size and the sequence of the animation that draws them.
#include <cstdint>
#include <string>
#include <vector>

#include "data/blob.h"

namespace funk {

// The fields every control of a page starts with (TBIButton::TBIButton, 0x43d2b0).
struct ButtonData {
    int type = 0;  // 0 user, 1 push, 2 animating, 3 toggle, 4 edit, 5 auto repeat, 6 rollover, 0x40..0x43 of the shell
    int id = 0;
    std::uint32_t flags = 0;
    int pointer = 0;  // m_unk0x2c, the mouse pointer over it
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
    int unknown38 = 0;
    int sequence = 0;  // m_unk0x50, the sequence of the animation that draws it
    int origin_x = 0;
    int origin_y = 0;
    int state = 0;
    Blob extra;  // what the classes of the shell read behind the common fields
};

struct PageData {
    int version = 0;
    std::string anim;  // file name of the .tba
    std::vector<ButtonData> buttons;
};

// The controls of a .tbi in file order. Versions from 2000 on only.
bool read_page(Blob file, PageData& out, std::string& error);

}  // namespace funk
