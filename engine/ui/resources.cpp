#include "ui/resources.h"

#include <algorithm>
#include <cctype>

namespace funk::ui {

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

namespace {

bool is_filled(unsigned value) {
    return (value >> 15) & 1;
}

}  // namespace

bool Anim::frame_rect(int frame, int& x, int& y, int& w, int& h) const {
    if (frame < 0 || frame >= data.count()) return false;
    const int index = data.remap.empty() ? frame : data.remap[static_cast<std::size_t>(frame)];
    if (index < 0 || static_cast<std::size_t>(index) >= data.frames.size()) return false;
    const AnimFrame& f = data.frames[static_cast<std::size_t>(index)];
    x = f.x;
    y = f.y;
    w = f.width;
    h = f.height;
    return true;
}

// 0x0043e090
bool Anim::draw(Canvas& canvas, unsigned frame, int x, int y, int flags, bool sounds) const {
    if (frame >= static_cast<unsigned>(data.count())) return false;
    const unsigned index = data.remap.empty() ? frame : data.remap[frame];
    if (index >= data.frames.size()) return false;
    const AnimFrame& f = data.frames[index];
    const int fx = (flags & 1) ? data.width - f.width - f.x : f.x;
    const int fy = (flags & 2) ? data.height - f.height - f.y : f.y;
    draw_frame(canvas, f, fx + x, fy + y, flags, sounds);
    return true;
}

// 0x0043e3c0 (the scaled variants of the original are not needed: the factors are always 1)
void Anim::draw_frame(Canvas& canvas, const AnimFrame& f, int x, int y, int flags, bool sounds) const {
    for (std::size_t at = f.commands;
         at < data.words.size() && data.words[at] != kAnimEnd && data.words[at] != kAnimStop;) {
        const unsigned command = data.words[at];
        const int n = anim_command_words(command);
        if (n == 0 || at + static_cast<std::size_t>(n) > data.words.size()) return;
        const std::uint16_t* a = &data.words[at];
        const auto s = [&](int i) { return static_cast<std::int16_t>(a[i]); };
        switch (command) {
            case kAnimImage: {
                const std::size_t table = a[1];
                if (table < tables.size() && tables[table] != nullptr && a[2] < tables[table]->images.size()) {
                    const IndexedImage& image = tables[table]->images[a[2]];
                    const int dx = (flags & 1) ? f.width - s(3) - image.width : s(3);
                    const int dy = (flags & 2) ? f.height - image.height - s(4) : s(4);
                    canvas.draw_image(image, dx + x, dy + y, a[5] ^ flags);
                }
                break;
            }
            case kAnimRect: {
                const int rx = (flags & 1) ? f.width - s(1) - s(3) : s(1);
                const int ry = (flags & 2) ? f.height - s(2) - s(3) : s(2);
                const int fill = is_filled(a[6]) ? (a[6] & 0x7fff) : -1;
                // filled with the colour of the command, then framed in args[5] if that differs; unfilled only the
                // frame
                if (fill >= 0) canvas.fill_rect(rx + x, ry + y, s(3), s(4), fill);
                if (fill < 0 || s(5) != fill) canvas.frame_rect(rx + x, ry + y, s(3), s(4), s(5));
                break;
            }
            case kAnimLine: {
                int x0 = s(1), y0 = s(2), x1 = s(3), y1 = s(4);
                if (flags & 1) {
                    x0 = f.width - x0;
                    x1 = f.width - x1;
                }
                if (flags & 2) {
                    y0 = f.height - y0;
                    y1 = f.height - y1;
                }
                canvas.draw_line(x0 + x, y0 + y, x1 + x, y1 + y, s(5));
                break;
            }
            case kAnimSound:  // PlaySound(id, 1, 0)
                if (sounds && sound) sound->device_play(a[1], 1, 0);
                break;
            case kAnimSound2:  // PlaySound(id, priority, flags)
                if (sounds && sound) sound->device_play(a[1], s(2), s(3));
                break;
            case kAnimStopSound:
                if (sounds && sound) sound->device_stop(a[1]);
                break;
            default:
                break;
        }
        at += static_cast<std::size_t>(n);
    }
}

bool Resources::open(const std::string& game_dir, std::string& error) {
    game_dir_ = game_dir;
    // the two files every edition has; the rest (films, music, control files) the menus do without
    const std::string hint = " (the game folder holds RCRacers.exe and Data; choose it with -game)";
    if (!volume_.load(game_dir + "/RCRacers.tbv")) {
        error = volume_.error() + hint;
        return false;
    }
    if (!main_.load(game_dir + "/Data/main.rbx")) {
        error = main_.error() + hint;
        return false;
    }
    return true;
}

Blob Resources::find(const std::string& name) const {
    if (Blob b = volume_.find(name)) return b;
    return main_.find(name);
}

const ResBlock* Resources::block(const std::string& file) {
    const std::string key = lower(file);
    auto it = blocks_.find(key);
    if (it == blocks_.end()) {
        auto block = std::make_unique<ResBlock>();
        if (!block->load(game_dir_ + "/Data/" + file)) {
            error_ = block->error();
            block.reset();
        }
        it = blocks_.emplace(key, std::move(block)).first;
    }
    return it->second.get();
}

const PageData* Resources::page(const std::string& name) {
    const std::string key = lower(name);
    auto it = pages_.find(key);
    if (it == pages_.end()) {
        auto page = std::make_unique<PageData>();
        const Blob file = find(name);
        if (!file || !read_page(file, *page, error_)) {
            if (!file) error_ = name + " is not in the volume";
            page.reset();
        }
        it = pages_.emplace(key, std::move(page)).first;
    }
    return it->second.get();
}

const BitmapTable* Resources::table(const std::string& name) {
    const std::string key = lower(name);
    auto it = tables_.find(key);
    if (it == tables_.end()) {
        auto table = std::make_unique<BitmapTable>();
        const Blob file = find(name);
        std::string why;
        if (!file || !read_bitmap_table(file, *table, why)) {
            error_ = name + ": " + (file ? why : "not in the volume");
            table.reset();
        }
        it = tables_.emplace(key, std::move(table)).first;
    }
    return it->second.get();
}

const Anim* Resources::anim(const std::string& name) {
    const std::string key = lower(name);
    auto it = anims_.find(key);
    if (it == anims_.end()) {
        auto anim = std::make_unique<Anim>();
        anim->sound = &sound;
        const Blob file = find(name);
        if (!file || !read_anim(file, anim->data, error_)) {
            if (!file) error_ = name + " is not in the volume";
            anim.reset();
        } else {
            anim->tables.assign(anim->data.tables.size(), nullptr);
            for (std::size_t i = 1; i < anim->data.tables.size(); ++i) {
                if (!anim->data.tables[i].empty()) anim->tables[i] = table(anim->data.tables[i]);
            }
        }
        it = anims_.emplace(key, std::move(anim)).first;
    }
    return it->second.get();
}

const TbFont* Resources::font(const std::string& name) {
    const std::string key = lower(name);
    auto it = fonts_.find(key);
    if (it == fonts_.end()) {
        auto font = std::make_unique<TbFont>();
        const Blob file = find(name);
        if (!file || !read_tbfont(file, *font, error_)) {
            if (!file) error_ = name + " is not in the volume";
            font.reset();
        }
        it = fonts_.emplace(key, std::move(font)).first;
    }
    return it->second.get();
}

const Palette* Resources::palette(const std::string& name) {
    const std::string key = lower(name);
    auto it = palettes_.find(key);
    if (it == palettes_.end()) {
        auto palette = std::make_unique<Palette>();
        const Blob file = find(name);
        if (!file || !read_riff_palette(file, *palette, error_)) {
            if (!file) error_ = name + " is not in the volume";
            palette.reset();
        }
        it = palettes_.emplace(key, std::move(palette)).first;
    }
    return it->second.get();
}

}  // namespace funk::ui
