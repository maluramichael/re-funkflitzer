#pragma once
// What a track script shows (SpriteList and PropList, src/sim/sprite.cpp and props.cpp) as calls of a draw list for the
// race picture. Only reads the simulation. The caller keeps the order of Race::Draw (0x00413b20): sprites below,
// models, props, vehicles, weapons, sprites above, overlay models.
#include <vector>

#include "gfx/race_scene.h"
#include "sim/race_sim.h"

namespace funk::sim {

// SpriteList::Sort (0x00415bd0): the indices of the sprites from 1 on in drawing order, the highest layer first.
std::vector<std::size_t> sprite_order(const std::vector<ScriptSprite>& sprites);

// SpriteList::DrawBelow (0x00415cb0) takes the layers from 0 on, DrawAbove (0x00415ce0) the negative ones.
enum class SpriteLayers { below, above };
void append_sprite_calls(const RaceSim& sim, Assets& assets, SpriteLayers layers, DrawList& list);

// With "Animationen" off the sprites with flag 4 are not drawn (Sprite::Draw, 0x004156c0).
void remove_ambient_sprites(DrawList& list);

// PropList::Draw (0x00418c80)
void append_prop_calls(const RaceSim& sim, Assets& assets, DrawList& list);

}  // namespace funk::sim
