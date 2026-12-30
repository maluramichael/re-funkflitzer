#include "ui/internal_menu.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <utility>

#include "data/controls.h"
#include "re/log.h"
#include "re/vk.h"

namespace funk::ui {
namespace {

constexpr int kVirtualHeight = 480;  // the menu is drawn in these lines and enlarged by a whole factor

const char* const kFunctionKeys[] = {"F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10", "F11", "F12"};
const char* const kWindowModes[] = {"windowed", "borderless"};
const char* const kBorders[] = {"blur", "black"};
const char* const kZooms[] = {"0.5", "0.75", "1", "1.25", "1.5", "2", "3", "4"};
const char* const kRenderers[] = {"auto", "d3d9", "gdi"};
const char* const kCars[] = {"own car", "buggy", "stadium truck", "monster truck", "baja"};
const char* const kKits[] = {"as carried", "as in a new game", "everything"};

struct Bound {
    const char* id;
    const char* label;
    int player;
    std::vector<int> KeyBindings::* keys;
};
const Bound kBound[] = {{"p1_accelerate", "P1 accelerate", 0, &KeyBindings::accelerate},
                        {"p1_brake", "P1 brake", 0, &KeyBindings::brake},
                        {"p1_left", "P1 turn left", 0, &KeyBindings::turn_left},
                        {"p1_right", "P1 turn right", 0, &KeyBindings::turn_right},
                        {"p1_fire", "P1 fire", 0, &KeyBindings::fire},
                        {"p2_accelerate", "P2 accelerate", 1, &KeyBindings::accelerate},
                        {"p2_brake", "P2 brake", 1, &KeyBindings::brake},
                        {"p2_left", "P2 turn left", 1, &KeyBindings::turn_left},
                        {"p2_right", "P2 turn right", 1, &KeyBindings::turn_right},
                        {"p2_fire", "P2 fire", 1, &KeyBindings::fire}};

const std::pair<const char*, const char*> kLabels[] = {{"game", "Game"},
                                                       {"picture", "Picture"},
                                                       {"sound", "Sound"},
                                                       {"controls", "Controls"},
                                                       {"teleporter", "Teleporter"},
                                                       {"menu_key", "Menu key"},
                                                       {"skip_intro", "Skip the intro films"},
                                                       {"original", "Original mode"},
                                                       {"window", "Window mode"},
                                                       {"zoom", "Zoom of the race"},
                                                       {"borders", "Around the menus"},
                                                       {"renderer", "Renderer"},
                                                       {"vsync", "VSync"},
                                                       {"performance_display", "Performance display"},
                                                       {"performance_corner", "Its corner"},
                                                       {"off", "off"},
                                                       {"small", "small"},
                                                       {"detailed", "detailed"},
                                                       {"top_left", "top left"},
                                                       {"top_right", "top right"},
                                                       {"bottom_left", "bottom left"},
                                                       {"bottom_right", "bottom right"},
                                                       {"sound_volume", "Sound effects"},
                                                       {"engine_volume", "Engines"},
                                                       {"announcer_volume", "Announcer"},
                                                       {"music_volume", "Music"},
                                                       {"track", "Track"},
                                                       {"car", "Car"},
                                                       {"kit", "Upgrades"},
                                                       {"go", "Start the race"}};

// The index of `value` in `names`, `fallback` if it is none of them.
template <std::size_t N>
int index_of(const char* const (&names)[N], const std::string& value, int fallback) {
    for (std::size_t i = 0; i < N; ++i)
        if (value == names[i]) return static_cast<int>(i);
    return fallback;
}

int zoom_index(float zoom) {
    for (int i = 0; i < static_cast<int>(std::size(kZooms)); ++i)
        if (std::strtof(kZooms[i], nullptr) == zoom) return i;
    return 2;  // "1"; an own value of the ini stays until the player changes the row
}

int* volume(SoundSettings& s, const std::string& id) {
    if (id == "sound_volume") return &s.sound;
    if (id == "engine_volume") return &s.engine;
    if (id == "announcer_volume") return &s.announcer;
    if (id == "music_volume") return &s.music;
    return nullptr;
}

}  // namespace

InternalMenu::InternalMenu(const std::string& game_dir, Session& session, InternalHost host, bool allowed)
    : session_(session), host_(std::move(host)), tracks_(game_tracks(game_dir)), menu_(entries(), hooks()) {
    std::string error;
    if (!fonts_.load(game_dir + "/Data", error)) {
        re::log_line("internal menu: %s", error.c_str());
        allowed = false;  // a menu nobody can read
    }
    menu_.set_allowed(allowed);
}

std::vector<re::menu::Entry> InternalMenu::entries() {
    using re::menu::Entry;
    using re::menu::Kind;
    const auto choice = [](const char* id, const char* tab, const char* const* names, std::size_t count, int def) {
        Entry e{id, tab, Kind::Choice};
        e.names = names;
        e.max = static_cast<int>(count) - 1;
        e.def = def;
        return e;
    };
    std::vector<Entry> out;
    out.push_back(choice("menu_key", "game", kFunctionKeys, std::size(kFunctionKeys), 9));
    out.push_back({"skip_intro", "game", Kind::Toggle});
    out.push_back({"original", "game", Kind::Toggle});
    out.push_back(choice("window", "picture", kWindowModes, std::size(kWindowModes), 0));
    out.push_back(choice("zoom", "picture", kZooms, std::size(kZooms), 2));
    out.push_back(choice("borders", "picture", kBorders, std::size(kBorders), 0));
#ifdef _WIN32  // the SDL program has one renderer
    out.push_back(choice("renderer", "picture", kRenderers, std::size(kRenderers), 0));
#endif
    out.push_back({"vsync", "picture", Kind::Toggle});
    for (const re::menu::Entry& e : re::perf::menu_entries("picture", "display")) out.push_back(e);
    for (const char* id : {"sound_volume", "engine_volume", "announcer_volume", "music_volume"}) {
        Entry e{id, "sound", Kind::Number};
        e.max = 100;
        e.step = 5;
        out.push_back(e);
    }
    for (const Bound& b : kBound) out.push_back({b.id, "controls", Kind::Key});
    for (const TrackInfo& t : tracks_) titles_.push_back(t.title.c_str());
    if (!titles_.empty()) {
        out.push_back(choice("track", "teleporter", titles_.data(), titles_.size(), 0));
        out.push_back(choice("car", "teleporter", kCars, std::size(kCars), 0));
        out.push_back(choice("kit", "teleporter", kKits, std::size(kKits), 0));
        out.push_back({"go", "teleporter", Kind::Action});
        for (std::size_t i = out.size() - 4; i < out.size(); ++i) out[i].developer = true;
    }
    return out;
}

re::menu::Hooks InternalMenu::hooks() {
    re::menu::Hooks h;
    h.label = [](std::string_view id) {
        for (const auto& l : kLabels)
            if (id == l.first) return std::string(l.second);
        for (const Bound& b : kBound)
            if (id == b.id) return std::string(b.label);
        return std::string(id);
    };
    h.key_name = [](int vk) {
        const std::string name = funk::key_name(vk);
        return name.empty() ? std::string("-") : name;
    };
    h.act = [this](const char* id) {
        if (std::string(id) != "go") return;
        const TrackInfo& track = tracks_[static_cast<std::size_t>(menu_.value("track"))];
        jump_ = {track.name, track.title, menu_.value("car"), static_cast<Kit>(menu_.value("kit"))};
        re::log_line("internal menu: jump to %s", track.name.c_str());
        menu_.close();
    };
    h.changed = [this](const char* id, int value) { changed(id, value); };
    h.hint = [](std::string_view id) {
        return std::string(
            id == "skip_intro" || id == "original" || id == "renderer" || id == "vsync" ? "From the next start." : "");
    };
    return h;
}

void InternalMenu::changed(const std::string& id, int value) {
    if (id == "track" || id == "car" || id == "kit") return;  // read at the jump
    Settings s = host_.settings();
    if (int* percent = volume(s.sound, id)) {
        *percent = value;
        // the option page of the original shows the same volumes
        session_.prefs.sound_volume = s.sound.sound;
        session_.prefs.engine_volume = s.sound.engine;
        session_.prefs.announcer_volume = s.sound.announcer;
        session_.prefs.music_volume = s.sound.music;
    } else if (id == "menu_key") {
        s.menu_key = kFunctionKeys[value];
    } else if (id == "skip_intro") {
        s.skip_intro = value != 0;
    } else if (id == "original") {
        s.original = value != 0;
    } else if (id == "window") {
        s.display.mode = value ? WindowMode::Borderless : WindowMode::Windowed;
    } else if (id == "zoom") {
        s.display.zoom = std::strtof(kZooms[value], nullptr);
    } else if (id == "borders") {
        s.display.blur_borders = value == 0;
    } else if (id == re::perf::kLevelKey) {
        s.display.performance = static_cast<re::perf::Level>(value);
    } else if (id == re::perf::kCornerKey) {
        s.display.performance_corner = static_cast<re::perf::Corner>(value);
    } else if (id == "renderer") {
        s.display.renderer = kRenderers[value];
    } else if (id == "vsync") {
        s.display.vsync = value != 0;
    } else {
        // as the controls page of the original (BindingCapture::Finish, 0x429ff0): the key leaves every other control
        for (KeyBindings& keys : session_.keys)
            for (auto member : {&KeyBindings::accelerate, &KeyBindings::brake, &KeyBindings::turn_left,
                                &KeyBindings::turn_right, &KeyBindings::fire})
                if (keys.*member == std::vector<int>{value}) (keys.*member).clear();
        for (const Bound& b : kBound) {
            if (id == b.id) session_.keys[static_cast<std::size_t>(b.player)].*b.keys = {value};
        }
        for (const Bound& b : kBound) {
            const std::vector<int>& keys = session_.keys[static_cast<std::size_t>(b.player)].*b.keys;
            menu_.set(b.id, keys.empty() ? 0 : keys.front());
        }
        for (int seat = 0; seat < 2; ++seat)
            save_player_keys(session_.game_dir, session_.save_dir, seat + 1,
                             session_.keys[static_cast<std::size_t>(seat)]);
    }
    host_.apply(s);
}

int InternalMenu::menu_vk() const {
    return re::kVkF1 + index_of(kFunctionKeys, host_.settings().menu_key, 9);
}

void InternalMenu::open() {
    const Settings s = host_.settings();
    menu_.set_developer(s.cheats && !s.original);
    menu_.set("menu_key", index_of(kFunctionKeys, s.menu_key, 9));
    menu_.set("skip_intro", s.skip_intro);
    menu_.set("original", s.original);
    menu_.set("window", s.display.mode == WindowMode::Borderless);
    menu_.set("zoom", zoom_index(s.display.zoom));
    menu_.set("borders", !s.display.blur_borders);
    menu_.set("renderer", index_of(kRenderers, s.display.renderer, 0));
    menu_.set("vsync", s.display.vsync);
    menu_.set(re::perf::kLevelKey, static_cast<int>(s.display.performance));
    menu_.set(re::perf::kCornerKey, static_cast<int>(s.display.performance_corner));
    menu_.set("sound_volume", s.sound.sound);
    menu_.set("engine_volume", s.sound.engine);
    menu_.set("announcer_volume", s.sound.announcer);
    menu_.set("music_volume", s.sound.music);
    for (const Bound& b : kBound) {
        const std::vector<int>& keys = session_.keys[static_cast<std::size_t>(b.player)].*b.keys;
        menu_.set(b.id, keys.empty() ? 0 : keys.front());  // ponytail: of a chord only its first key shows
    }
    menu_.open();
}

bool InternalMenu::swallows(int vk) const {
    return vk == held_ && session_.key_down && session_.key_down(vk);
}

void InternalMenu::key(int vk) {
    if (menu_.capturing()) {
        if (vk == re::kVkEscape)
            menu_.nav(re::menu::Nav::Back);
        else if (!funk::key_name(vk).empty() && !reserved_key(vk))
            menu_.capture(vk);
        held_ = vk;
        return;
    }
    using re::menu::Nav;
    if (vk == menu_vk() || vk == re::kVkEscape) {
        menu_.close();
    } else if (vk == re::kVkUp) {
        menu_.nav(Nav::Up);
    } else if (vk == re::kVkDown) {
        menu_.nav(Nav::Down);
    } else if (vk == re::kVkLeft) {
        menu_.nav(Nav::Left);
    } else if (vk == re::kVkRight) {
        menu_.nav(Nav::Right);
    } else if (vk == re::kVkPrior) {
        menu_.nav(Nav::PrevTab);
    } else if (vk == re::kVkNext || vk == re::kVkTab) {
        menu_.nav(Nav::NextTab);
    } else if (vk == re::kVkReturn) {
        menu_.nav(Nav::Activate);
    }
    if (!menu_.is_open()) held_ = vk;
}

void InternalMenu::click(int x, int y) {
    const int scale = std::max(1, height_ / kVirtualHeight);
    const re::menu::Layout layout = menu_.layout(canvas(nullptr), style(width_ / scale, height_ / scale));
    const re::menu::Hit hit = re::menu::hit(layout, x / scale, y / scale);
    if (hit.area == re::menu::Hit::Area::Tab) menu_.select(hit.index, 0);
    if (hit.area != re::menu::Hit::Area::Row || !menu_.select(menu_.tab(), hit.index)) return;
    // a number goes down on the left half of its row, up on the right; every other row acts
    const bool number = menu_.rows()[static_cast<std::size_t>(hit.index)]->kind == re::menu::Kind::Number;
    const bool left = x / scale < layout.window.x + layout.window.w / 2;
    menu_.nav(number && left ? re::menu::Nav::Left : re::menu::Nav::Activate);
}

bool InternalMenu::input(WindowInput& input) {
    const std::string before = selected();
    bool mine = menu_.is_open();
    // Ctrl+F11 also changes the level while the menu is open
    if (mine) menu_.set(re::perf::kLevelKey, static_cast<int>(host_.settings().display.performance));
    std::vector<WindowInput::Key> rest;
    for (const WindowInput::Key& k : input.keys) {
        if (k.vk != 0 && k.vk == held_) continue;  // held down it repeats
        if (menu_.is_open()) {
            if (k.vk != 0) key(k.vk);
        } else if (k.vk != 0 && k.vk == menu_vk()) {
            open();
            if (menu_.is_open()) {
                held_ = k.vk;
                mine = true;
            }
        } else {
            rest.push_back(k);
        }
    }
    if (menu_.is_open() && input.pressed) click(input.mouse_x, input.mouse_y);
    if (mine) {
        rest.clear();
        input.pressed = input.double_click = input.held = false;
        input.right_pressed = input.right_held = false;
        input.released.clear();
    }
    input.keys = std::move(rest);
    // only now: the last repeat and the release can come in the same frame
    if (held_ && !(session_.key_down && session_.key_down(held_))) held_ = 0;
    if (selected() != before) re::log_line("internal menu: %s", selected().c_str());
    return mine;
}

Jump InternalMenu::take_jump() {
    return std::exchange(jump_, Jump{});
}

std::string InternalMenu::selected() const {
    if (!menu_.is_open()) return "closed";
    const std::vector<const re::menu::Entry*> rows = menu_.rows();
    if (menu_.row() >= static_cast<int>(rows.size())) return "empty";
    const re::menu::Entry& e = *rows[static_cast<std::size_t>(menu_.row())];
    return std::string(e.tab) + "/" + e.id + " = " + menu_.shown(e);
}

re::menu::Canvas InternalMenu::canvas(Image* out) const {
    const BitmapFont& font = fonts_.small;
    re::menu::Canvas c;
    c.char_h = font.height;
    c.text_width = [&font](const std::string& text) { return funk::text_width(font, text); };
    c.fill = [out](int x, int y, int w, int h, std::uint32_t argb) {
        if (!out) return;
        for (int row = std::max(y, 0); row < std::min(y + h, out->height); ++row)
            for (int col = std::max(x, 0); col < std::min(x + w, out->width); ++col)
                out->pixels[static_cast<std::size_t>(row) * out->width + col] = argb;
    };
    c.text = [out, &font](int x, int y, const std::string& text, std::uint32_t argb) {
        if (out) draw_text(*out, font, x, y, text, argb);
    };
    return c;
}

re::menu::Style InternalMenu::style(int width, int height) const {
    const int line = fonts_.small.height + 3;
    return {{0, 0, width, height}, 420, line, 12, 0};
}

void InternalMenu::draw(Image& out) {
    width_ = out.width;
    height_ = out.height;
    if (!menu_.is_open()) return;
    const int scale = std::max(1, out.height / kVirtualHeight);
    Image over(out.width / scale, out.height / scale, 0);
    menu_.draw(canvas(&over), style(over.width, over.height));
    // blended over the picture and enlarged; alpha 0 leaves the picture
    for (int y = 0; y < over.height * scale; ++y) {
        for (int x = 0; x < over.width * scale; ++x) {
            const std::uint32_t top = over.pixels[static_cast<std::size_t>(y / scale) * over.width + x / scale];
            const std::uint32_t alpha = top >> 24;
            if (alpha == 0) continue;
            std::uint32_t& under = out.pixels[static_cast<std::size_t>(y) * out.width + x];
            std::uint32_t mixed = 0xFF000000u;
            for (int shift = 0; shift < 24; shift += 8) {
                const std::uint32_t a = (top >> shift) & 0xFFu, b = (under >> shift) & 0xFFu;
                mixed |= ((a * alpha + b * (255 - alpha)) / 255) << shift;
            }
            under = mixed;
        }
    }
}

}  // namespace funk::ui
