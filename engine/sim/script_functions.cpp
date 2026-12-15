#include "sim/script_functions.h"

#include "sim/race_sim.h"
#include "sim/script_vm.h"
#include "sim/x87.h"

namespace funk::sim {

namespace {

inline double D(float v) {
    return v;
}
inline float F(double v) {
    return static_cast<float>(v);
}
inline float thousandths(int value) {
    return F(static_cast<double>(value) * D(0.001f));
}

// 0x0040c0a0: one step on a circle around a part of the track: prop, part, radius and height in thousandths
void circle_prop(ScriptVm& vm, const int* values) {
    if (values[0] < 1 || static_cast<std::size_t>(values[0]) >= vm.props.size()) {
        vm.set_fault("prop " + std::to_string(values[0]) + " does not exist");
        return;
    }
    ScriptProp& prop = vm.props[static_cast<std::size_t>(values[0])];
    const float radius = thousandths(values[2]);
    const std::vector<TrackPart>& parts = vm.sim().track_parts.parts;
    if (values[1] < 1 || static_cast<std::size_t>(values[1]) >= parts.size()) {
        vm.set_fault("track part " + std::to_string(values[1]) + " does not exist");
        return;
    }
    const TrackPart& part = parts[static_cast<std::size_t>(values[1])];
    const float height = thousandths(values[3]);

    Vec3 rotation;
    rotation.x = prop.rotation.x;
    rotation.y = prop.rotation.y;
    float angle = F(D(prop.rotation.z) + D(0.10471975803375244f));
    if (angle > 6.2831854820251465f) angle = F(D(angle) - D(6.2831854820251465f));
    rotation.z = angle;

    Vec3 position;
    position.z = height;
    position.x = F(D(x87::cos_f(angle)) * radius);
    position.y = F(D(x87::sin_f(angle)) * radius);
    position.x = F(D(position.x) + part.position.x);
    position.y = F(D(position.y) + part.position.y);
    position.z = F(D(position.z) + part.position.z);

    prop.position = position;  // Prop::SetPosition (0x00418820) and SetRotation (0x00418840)
    prop.rotation = rotation;
}

// 0x0040c170: a pickup of a type at x and y in thousandths (Pickups::Add puts it on the ground)
void add_pickup(ScriptVm& vm, int count, const int* values) {
    if (count == 3) {
        const Vec3 position{thousandths(values[1]), thousandths(values[2]), 0.0f};
        RaceSim& sim = vm.sim();
        sim.pickups.add(sim, position, values[0]);
    }
}

// 0x0040c1c0: puts a sprite between two parts of the track: sprite, from, to, share in thousandths
void move_sprite(ScriptVm& vm, int count, const int* values) {
    if (count != 4) return;
    const int sprite = values[0];
    const int from = values[1];
    const int to = values[2];
    const std::vector<TrackPart>& parts = vm.sim().track_parts.parts;
    const int part_count = static_cast<int>(parts.size()) - 1;
    if (sprite > 0 && sprite < static_cast<int>(vm.sprites.size()) && from > 0 && from <= part_count && to > 0 &&
        to <= part_count) {
        float share = thousandths(values[3]);
        share = share >= 1.0f ? 1.0f : (share <= 0.0f ? 0.0f : share);

        const Vec3& start = parts[static_cast<std::size_t>(from)].position;
        Vec3 position = parts[static_cast<std::size_t>(to)].position;
        position.x = F(D(position.x) - start.x);
        position.y = F(D(position.y) - start.y);
        position.z = F(D(position.z) - start.z);
        position.x *= share;
        position.y *= share;
        position.z *= share;
        position.x = F(D(position.x) + start.x);
        position.y = F(D(position.y) + start.y);
        position.z = F(D(position.z) + start.z);
        ScriptSprite& target = vm.sprites[static_cast<std::size_t>(sprite)];
        target.position = position;  // Sprite::SetPosition (0x00415ac0)
        target.flags |= 1;
    }
}

}  // namespace

int ScriptFunctions::call(ScriptVm& vm, int index, int count, const int* values) {
    switch (index) {
        case 1:
            circle_prop(vm, values);
            break;
        case 2:
            move_sprite(vm, count, values);
            break;
        case 4:
            add_pickup(vm, count, values);
            break;
        default:
            break;  // 0 is ScriptNothing (0x0040c090), 3 has no function
    }
    return 0;
}

}  // namespace funk::sim
