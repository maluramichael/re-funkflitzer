#include "sim/script_draw.h"

#include <algorithm>
#include <numeric>
#include <string>
#include <utility>

#include "sim/route.h"

namespace funk::sim {

namespace {

constexpr int kMaxShownProps = 10;  // g_shownProps

// Prop::Draw (0x00418120): a prop fixed to a track part is where the key frame of the part has it. The original also
// stores that place in the prop, here the simulation keeps its own value.
void place(const RaceSim& sim, const ScriptProp& prop, ModelTransform& transform) {
    transform.position = prop.position;
    set_rotation(transform.rotation, prop.rotation);
    if (prop.part > 0 && static_cast<std::size_t>(prop.part) < sim.track_parts.parts.size()) {
        const TrackPart& on = sim.track_parts.parts[static_cast<std::size_t>(prop.part)];
        transform.position = part_center(sim.track_model, on.part);
        set_identity(transform.rotation);
        const bool exists = on.part >= 0 && static_cast<std::size_t>(on.part) < sim.track_model.parts.size();
        const ModelKey* key =
            exists ? key_of(sim.track_model.parts[static_cast<std::size_t>(on.part)], on.frame) : nullptr;
        if (key) {
            transform.position.x += key->offset.x;
            transform.position.y += key->offset.y;
            transform.position.z += key->offset.z;
            transform.rotation = key->rotation;
            return;  // the keys are in the order of the renderer
        }
    }
    swap_axes(transform.rotation);
}

}  // namespace

// CombSort (0x00415b40), which does not keep the order of equal layers: gaps of 9 and 10 become 11
std::vector<std::size_t> sprite_order(const std::vector<ScriptSprite>& sprites) {
    std::vector<std::size_t> order(sprites.empty() ? 0 : sprites.size() - 1);
    std::iota(order.begin(), order.end(), std::size_t{1});
    std::size_t gap = order.size();
    bool swapped = false;
    do {
        gap = gap * 197 >> 8;
        if (gap == 0) gap = 1;
        if (gap == 9 || gap == 10) gap = 11;
        swapped = false;
        for (std::size_t i = 0; i + gap < order.size(); ++i) {
            if (sprites[order[i + gap]].layer > sprites[order[i]].layer) {
                std::swap(order[i], order[i + gap]);
                swapped = true;
            }
        }
    } while (swapped || gap > 1);
    return order;
}

void append_sprite_calls(const RaceSim& sim, Assets& assets, SpriteLayers layers, DrawList& list) {
    const std::string archive = sim.track_name + ".rbx";
    for (const std::size_t index : sprite_order(sim.script.sprites)) {
        const ScriptSprite& sprite = sim.script.sprites[index];
        if (!(sprite.flags & 2) || (sprite.layer < 0) != (layers == SpriteLayers::above)) continue;
        DrawCall c;
        c.kind = DrawCall::Kind::sprite;
        c.archive = archive;
        c.entry = track_file(sprite.number, "bmx");
        c.mask_entry = track_file(sprite.number + 1LL, "zbx");
        if (assets.frame_count(archive, c.mask_entry) > 0) c.mask_archive = archive;
        c.layer = sprite.layer;
        c.flags = sprite.flags;
        c.frame = static_cast<int>(sprite.frame);
        c.size = static_cast<float>(sprite.size);
        c.position = sprite.position;
        list.calls.push_back(std::move(c));
    }
}

void remove_ambient_sprites(DrawList& list) {
    const auto ambient = [](const DrawCall& c) { return c.kind == DrawCall::Kind::sprite && (c.flags & 4); };
    list.calls.erase(std::remove_if(list.calls.begin(), list.calls.end(), ambient), list.calls.end());
}

void append_prop_calls(const RaceSim& sim, Assets& assets, DrawList& list) {
    const std::string archive = sim.track_name + ".rbx";
    int shown = 0;
    for (std::size_t i = 1; i < sim.script.props.size() && shown < kMaxShownProps; ++i) {
        const ScriptProp& prop = sim.script.props[i];
        if (!(prop.flags & 1)) continue;  // CollectShownProps (0x004187d0)
        ++shown;
        if (prop.frame == 0) continue;
        DrawCall c;
        c.kind = DrawCall::Kind::part;
        c.archive = archive;
        c.entry = track_file(prop.number, "mod");
        const Model* model = assets.model(archive, c.entry);
        if (!model) continue;
        c.transform.frame = static_cast<int>(prop.frame);
        place(sim, prop, c.transform);
        c.texture_archive = archive;
        c.texture_entry = track_file(prop.number + 1LL, "bmx");
        // assumption: for a set of one picture the original takes the one behind it (frame - 1 % count), no track has
        // such a prop
        c.texture_frame = c.transform.frame - 1;
        c.transparent = true;
        for (std::size_t part = 1; part < model->parts.size(); ++part) {
            c.part = static_cast<int>(part);
            list.calls.push_back(c);
        }
    }
}

}  // namespace funk::sim
