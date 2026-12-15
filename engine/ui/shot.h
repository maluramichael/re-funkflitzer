#pragma once
// Renders a menu screen offscreen, without a window: `funkflitzer -menushot <screen> -out <file.bmp>`.
#include <string>

#include "ui/canvas.h"
#include "ui/resources.h"

namespace funk::ui {

// Renders `what` (see menu_shot) into `canvas`, with the palette of the page; `listing` gets one line per control.
std::string render_menu(Resources& resources, const std::string& what, Canvas& canvas, Palette& palette,
                        std::string* listing = nullptr);

// Draws the page file `screen` (e.g. "MainMenu.tbi") after its first step and saves it as a 24-bit BMP next to the
// 8-bit indices (`out` + ".idx") and a listing of the controls (`out` + ".txt"). `screen` may end in
// ":<id>=<frame>,...,steps=<n>" to show those controls at that frame of their run (the animated ones depend on time in
// the original) and to run n more steps first. Returns an error text, empty on success.
std::string menu_shot(const std::string& game_dir, const std::string& screen, const std::string& out);

}  // namespace funk::ui
