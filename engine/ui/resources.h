#pragma once
// What the menus load: the files of RCRacers.tbv (pages, animations, bitmap tables, palettes, fonts) and of the
// resource blocks in the game's Data folder. Everything is parsed once and kept.
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "data/bitmap.h"
#include "data/resblock.h"
#include "data/tbanim.h"
#include "data/tbfile.h"
#include "data/tbfont.h"
#include "data/tbpage.h"
#include "data/volume.h"
#include "ui/canvas.h"

namespace funk::ui {

class Resources;

// File names are compared in lower case, like the volume does.
std::string lower(std::string s);

// An animation with its bitmap tables (TBAnim after LoadAnim, 0x43db20).
class Anim {
public:
    AnimData data;
    std::vector<const BitmapTable*> tables;  // by table number, 1-based

    // TBAnim::Draw, 0x43e090: frame `frame` with its top left at (x, y); flags 1 and 2 mirror the frame.
    bool draw(Canvas& canvas, unsigned frame, int x, int y, int flags) const;
    // TBFrameList::GetRect, 0x43e280: the box of a frame.
    bool frame_rect(int frame, int& x, int& y, int& w, int& h) const;

private:
    void draw_frame(Canvas& canvas, const AnimFrame& f, int x, int y, int flags) const;
};

class Resources {
public:
    // Opens `<game_dir>/RCRacers.tbv` and `<game_dir>/Data/main.rbx`.
    bool open(const std::string& game_dir, std::string& error);
    const std::string& game_dir() const { return game_dir_; }

    // The bytes of a file by name, from the volume first, then main.rbx. Empty if there is none.
    Blob find(const std::string& name) const;
    // A resource block of the Data folder (results.rbx, c_signin.rbx), nullptr if it cannot be read.
    const ResBlock* block(const std::string& file);

    const PageData* page(const std::string& name);
    const Anim* anim(const std::string& name);
    const BitmapTable* table(const std::string& name);
    const Palette* palette(const std::string& name);
    const TbFont* font(const std::string& name);  // LoadFont, 0x433620
    const std::string& error() const { return error_; }

private:
    std::string game_dir_;
    Volume volume_;
    ResBlock main_;
    std::map<std::string, std::unique_ptr<ResBlock>> blocks_;
    std::map<std::string, std::unique_ptr<PageData>> pages_;
    std::map<std::string, std::unique_ptr<Anim>> anims_;
    std::map<std::string, std::unique_ptr<BitmapTable>> tables_;
    std::map<std::string, std::unique_ptr<Palette>> palettes_;
    std::map<std::string, std::unique_ptr<TbFont>> fonts_;
    std::string error_;
};

}  // namespace funk::ui
