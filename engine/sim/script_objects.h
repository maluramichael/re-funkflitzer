#pragma once
// The things a track script controls besides the track parts: props, sprites and sounds (Prop, Sprite and TrackSound
// in src/sim/props.h, sprite.h and sounds.h). The fields keep the names of src/ without the m_ prefix. Only what
// the scripts can read back, what the vehicles depend on and what the picture shows (sim/script_draw) is kept.
#include <cstdint>
#include <string>

#include "sim/vecmath.h"

namespace funk::sim {

// Track::LoadFile (0x0041b8d0): the name of a numbered file of the track archive, "file0302.bmx"
std::string track_file(long long number, const char* extension);

// Prop, SIZE 0x60: an animated model the scripts place in the world (values 900 to 913)
struct ScriptProp {
    std::uint32_t flags = 0;  // 0x00, 1 = shown
    int number = 0;           // 0x04, of the files in the track archive
    std::uint32_t frame = 0;  // 0x08, from 1, 0 = hidden
    int frame_count = 0;      // 0x0c, the frames of its bitmap set
    Vec3 position;            // 0x10
    Vec3 rotation;            // 0x1c
    int part = 0;             // 0x4c, of the track parts it is fixed to, 0 = none
};

// Sprite, SIZE 0x30: an animated picture in the world or on the screen (values 600 to 607)
struct ScriptSprite {
    int number = 0;           // 0x00
    int layer = 0;            // 0x04
    int frame_count = 0;      // 0x08
    std::uint32_t flags = 0;  // 0x14, 1 = in the world, 2 = shown, 4 = free unless wanted, 8 = stippled
    std::uint32_t frame = 0;  // 0x18, from 1, 0 = hidden
    std::uint32_t size = 0;   // 0x1c
    Vec3 position;            // 0x20
};

// TrackSound, SIZE 0x1c: a sound of the track (values 700 to 703). Without audio a sound that is not wanted again
// is finished when the frame ends, a wanted one (a loop) plays on.
struct ScriptSound {
    int sound = 0;            // 0x00
    int unk0x04 = 0;          // 0x04
    std::uint32_t flags = 0;  // 0x08, 1 = started, 2 = wanted, 4 = at a point, 8 = volume set
    int unk0x0c = 0;          // 0x0c
    int point = 0;            // 0x10, script reference to the point it comes from
    int volume = 0;           // 0x14, percent
};

}  // namespace funk::sim
