#pragma once
// The race picture: backdrop and its depth, then models, sprites, billboards and particles in the order the race draws
// them (Race::Draw, src/sim/race.cpp: sprites below, models, props, vehicles, weapons, particles, sprites above,
// overlay models). Until the simulation runs in the engine, what is drawn comes from a draw list: one line per draw
// call with everything the call needs, written by hand or taken from the original game.
//
// Draw list, one call per line, numbers in decimal:
//   view <width> <height> <scroll x> <scroll y> <stipple phase>
//   part <archive> <model> <part> <frame> <shadow> <color> <x y z> <rotation, 9> key <x y z> <rotation, 9> | nokey
//        tex <archive> <bitmap set> <frame> | notex  <stipple> <transparent> <keep depth>
//   sprite <number> <layer> <archive> <bitmap set> <mask archive> <mask set> <flags> <frame> <size> <x y z>
//   billboard <archive> <bitmap set> <size> <frame> <stipple> <x y z>
//   particle <age> <color> <x y z> <velocity x y z>
//   trail <archive> <bitmap set> <visible bits> <stippled bits> 8 x (<left> <top> <right> <bottom> <depth>)
//   tint <256 bytes as hex>: the colour map of tinted pictures (billboards, trails), one line anywhere; without
//   it they keep their colours (the original only maps colours of unpacked frames, its puffs are run-length)
// Lines (the lightning of the octopus) only come from the simulation, a text list has none.
// Archives are names of .rbx files in the Data folder, "-" for none.
#include <array>
#include <istream>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "data/bitmap.h"
#include "data/depth.h"
#include "data/model.h"
#include "data/resblock.h"
#include "gfx/camera.h"
#include "gfx/model_draw.h"
#include "gfx/surface.h"

namespace funk {

struct DrawCall {
    enum class Kind { part, sprite, billboard, particle, trail, line };
    Kind kind = Kind::part;
    std::string archive;  // model of a part, bitmap set of a sprite or billboard
    std::string entry;
    // part
    int part = 0;
    ModelTransform transform;
    bool has_key = false;
    ModelKey key;
    std::string texture_archive;  // empty: no texture
    std::string texture_entry;
    int texture_frame = 0;
    bool stipple = false;
    bool transparent = false;
    bool keep_depth = false;
    bool centered = false;  // VModel flag 4: drawn with the view in the middle of the backdrop (the start sign)
    // sprite
    int layer = 0;
    std::string mask_archive;  // empty: no depth mask
    std::string mask_entry;
    unsigned flags = 0;  // 1 in the world, 2 shown, 8 stippled
    int frame = 0;       // sprite: from 1; billboard: from 0
    float size = 0;      // radius in the world
    Vec3 position;
    Vec3 end;  // line: from position to here
    // particle
    int age = 0;
    int color = 0;
    Vec3 velocity;
    // trail: per puff 1 to 7 (bit in `flags` when visible) the box on screen, right and bottom inclusive, and depth
    unsigned stippled = 0;
    std::array<std::array<int, 5>, 8> puffs{};
};

struct DrawList {
    int width = 0;  // of the view the list was taken from
    int height = 0;
    int scroll_x = 0;
    int scroll_y = 0;
    int stipple_phase = 0;
    std::vector<std::uint8_t> tint;  // 256 entries, empty: colours stay as they are
    std::vector<DrawCall> calls;
};

bool parse_draw_list(std::istream& in, DrawList& out, std::string& error);

// Archives of the Data folder and what has been decoded from them.
class Assets {
public:
    explicit Assets(std::string data_dir) : data_dir_(std::move(data_dir)) {}
    const Model* model(const std::string& archive, const std::string& entry);
    const IndexedImage* frame(const std::string& archive, const std::string& entry, int index);
    const DepthFrame* mask(const std::string& archive, const std::string& entry, int index);
    int frame_count(const std::string& archive, const std::string& entry);
    // the size of the picture the frames of a set were cut from
    void set_size(const std::string& archive, const std::string& entry, int& width, int& height);
    const std::string& error() const { return error_; }

private:
    Blob find(const std::string& archive, const std::string& entry);
    std::string data_dir_;
    std::map<std::string, std::unique_ptr<ResBlock>> archives_;
    std::map<std::string, std::unique_ptr<Model>> models_;
    std::map<std::string, std::unique_ptr<IndexedImage>> frames_;
    std::map<std::string, std::unique_ptr<DepthFrame>> masks_;
    std::string error_;
};

struct RaceScene {
    const IndexedImage& backdrop;
    const std::vector<std::uint16_t>& depth;  // one value per backdrop pixel, from track.zbx
    const Camera& camera;
    int shadow_color = 0;
};

// The view of width x height with its top left at backdrop pixel (scroll_x, scroll_y), the calls of `list` drawn
// into it. 8-bit palette indices and the depth table, like the screen of the original.
Surface render_race_view(const RaceScene& scene, Assets& assets, const DrawList& list, int width, int height,
                         int scroll_x, int scroll_y, int stipple_phase);

// Draws the calls over what is already in `surface`, a view with its top left at (scroll_x, scroll_y).
void draw_race_calls(const RaceScene& scene, Assets& assets, const DrawList& list, Surface& surface, int scroll_x,
                     int scroll_y);

}  // namespace funk
