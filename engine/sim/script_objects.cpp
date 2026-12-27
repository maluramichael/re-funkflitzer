// The values of the objects a track script controls: track parts, props, sprites and sounds. Floats that the scripts
// read are cut to integers by the original's __ftol (a rounding fistp), the values they write are products of the
// integer and a float constant taken at 53 bits and rounded to a float when stored.
#include <cmath>

#include "sim/race_sim.h"
#include "sim/script_vm.h"
#include "sim/x87.h"

namespace funk::sim {

namespace {

constexpr double kPi = 3.14159265358979323846;

inline double D(float v) {
    return v;
}
inline float F(double v) {
    return static_cast<float>(v);
}

// value * 0.001f in a float
inline float thousandths(int value) {
    return F(static_cast<double>(value) * D(0.001f));
}

// float * 1000.0f as the scripts read it
inline int in_thousandths(float value) {
    return x87::ftol(D(value) * D(1000.0f));
}

// angle in degrees to radians, and back
inline float to_radians(int degrees) {
    return F(static_cast<double>(degrees) * (kPi / 180.0));
}
inline int to_degrees(float radians) {
    return x87::ftol(D(radians) * D(180.0f) / kPi);
}

// 0 to max (Clamp in src/sim/scriptmath.h)
inline int clamp(int value, int max) {
    return value < max ? (value > 0 ? value : 0) : max;
}

// Distance (src/sim/scriptmath.h)
inline int distance_to(const Vec3& from, const Vec3& to) {
    const float z = F(D(to.z) - from.z);
    const float y = F(D(to.y) - from.y);
    const float x = F(D(to.x) - from.x);
    return x87::ftol(F(std::sqrt(D(x) * x + D(y) * y + D(z) * z)));
}

}  // namespace

TrackPart* ScriptVm::part_at(int number) {
    std::vector<TrackPart>& parts = sim_->track_parts.parts;
    if (number < 1 || static_cast<std::size_t>(number) >= parts.size()) {
        set_fault("track part " + std::to_string(number) + " does not exist");
        return nullptr;
    }
    return &parts[static_cast<std::size_t>(number)];
}

ScriptProp* ScriptVm::prop_at(int number) {
    if (number < 1 || static_cast<std::size_t>(number) >= props.size()) {
        set_fault("prop " + std::to_string(number) + " does not exist");
        return nullptr;
    }
    return &props[static_cast<std::size_t>(number)];
}

ScriptSprite* ScriptVm::sprite_at(int number) {
    if (number < 1 || static_cast<std::size_t>(number) >= sprites.size()) {
        set_fault("sprite " + std::to_string(number) + " does not exist");
        return nullptr;
    }
    return &sprites[static_cast<std::size_t>(number)];
}

ScriptSound* ScriptVm::sound_at(int number) {
    if (number < 1 || static_cast<std::size_t>(number) >= sounds.size()) {
        set_fault("sound " + std::to_string(number) + " does not exist");
        return nullptr;
    }
    return &sounds[static_cast<std::size_t>(number)];
}

// 0x00415d10 TrackPart::GetValue
int ScriptVm::part_get_value(TrackPart& part, int id) {
    switch (id) {
        case 200:
            return (part.flags & 1) == 1;
        case 201:
            return part.task;
        case 202:
            return in_thousandths(part.position.x);
        case 203:
            return in_thousandths(part.position.y);
        case 204:
            return in_thousandths(part.position.z);
        case 205: {
            Vehicle* vehicle = target();
            return vehicle ? distance_to(part.position, vehicle->position) : 0;
        }
        case 206:
            return part.unk0x08;
        case 207:
            return part.unk0x0c;
        case 208:
            return part.unk0x10;
        case 209:
            return part.frame;
        case 210:
            return part.frame_count;
        default:
            break;
    }
    return 0;
}

// 0x00415e10 TrackPart::SetValue
void ScriptVm::part_set_value(TrackPart& part, int id, int value) {
    switch (id) {
        case 200:
            if (value) {
                part.flags |= 1;
            } else {
                part.flags &= ~1u;
            }
            break;
        case 201:
            part.task = clamp(value, static_cast<int>(tasks.size()) - 1);
            break;
        case 206:
            part.unk0x08 = value;
            break;
        case 207:
            part.unk0x0c = value;
            break;
        case 208:
            part.unk0x10 = value;
            break;
        case 209:
            part_set_frame(part, value);
            break;
        default:
            break;
    }
}

// 0x00415eb0 TrackPart::SetFrame: the part goes where its model has it in the frame
void ScriptVm::part_set_frame(TrackPart& part, int frame) {
    part.frame = clamp(frame, part.frame_count);
    part.position = part_center(sim_->track_model, part.part);

    // ModelData::GetKey (0x004155c0): the key of the frame, the frame clamped to 1 .. key count
    const Model& model = sim_->track_model;
    if (part.part >= 0 && static_cast<std::size_t>(part.part) < model.parts.size()) {
        const std::vector<ModelKey>& keys = model.parts[static_cast<std::size_t>(part.part)].keys;
        if (part.frame > 0 && !keys.empty()) {
            const auto count = static_cast<int>(keys.size());
            const int clamped = part.frame < count ? (part.frame <= 1 ? 1 : part.frame) : count;
            const Vec3& offset = keys[static_cast<std::size_t>(clamped - 1)].offset;
            part.position.x = F(D(part.position.x) + offset.x);
            part.position.y = F(D(part.position.y) + offset.y);
            part.position.z = F(D(part.position.z) + offset.z);
        }
    }
}

// 0x004182c0 Prop::GetValue
int ScriptVm::prop_get_value(ScriptProp& prop, int id) {
    switch (id) {
        case 900:
            return (prop.flags & 1) == 1;
        case 901: {
            Vehicle* vehicle = target();
            return vehicle ? distance_to(prop.position, vehicle->position) : 0;
        }
        case 902:
            return static_cast<int>(prop.frame);
        case 913:
            return prop.frame_count;
        case 903:
            return in_thousandths(prop.position.x);
        case 904:
            return in_thousandths(prop.position.y);
        case 905:
            return in_thousandths(prop.position.z);
        case 906:
            return to_degrees(prop.rotation.x);
        case 907:
            return to_degrees(prop.rotation.y);
        case 908:
            return to_degrees(prop.rotation.z);
        default:
            break;
    }
    return 0;
}

// 0x004183d0 Prop::SetValue
void ScriptVm::prop_set_value(ScriptProp& prop, int id, int value) {
    switch (id) {
        case 900:
            if (value) {
                prop.flags |= 1;
            } else {
                prop.flags &= ~1u;
            }
            break;
        case 902:  // Prop::SetFrame (0x004189d0)
            prop.frame =
                static_cast<std::uint32_t>(value >= prop.frame_count ? prop.frame_count : (value > 0 ? value : 0));
            break;
        case 903:
            prop.position.x = thousandths(value);
            break;
        case 904:
            prop.position.y = thousandths(value);
            break;
        case 905:
            prop.position.z = thousandths(value);
            break;
        case 906:
            prop.rotation.x = to_radians(value);
            break;
        case 907:
            prop.rotation.y = to_radians(value);
            break;
        case 908:
            prop.rotation.z = to_radians(value);
            break;
        case 912:
            prop.part = clamp(value, static_cast<int>(sim_->track_parts.parts.size()) - 1);
            break;
        default:
            break;
    }
}

// 0x00415920 Sprite::GetValue
int ScriptVm::sprite_get_value(ScriptSprite& sprite, int id) {
    switch (id) {
        case 600:
            return static_cast<int>(sprite.frame);
        case 602:
            return sprite.frame_count;
        case 601:
            return static_cast<int>(sprite.size);
        case 604:
            return in_thousandths(sprite.position.x);
        case 605:
            return in_thousandths(sprite.position.y);
        case 606:
            return in_thousandths(sprite.position.z);
        case 607:
            return (sprite.flags & 8) == 8;
        case 603:
            if ((sprite.flags & 1) == 1) {
                Vehicle* vehicle = target();
                return vehicle ? distance_to(sprite.position, vehicle->position) : 0;
            }
            return 1000;
        default:
            break;
    }
    return 0;
}

// 0x00415a10 Sprite::SetValue
void ScriptVm::sprite_set_value(ScriptSprite& sprite, int id, int value) {
    switch (id) {
        case 600:
            sprite_set_frame(sprite, value);
            break;
        case 601:
            sprite.size = static_cast<std::uint32_t>(value);
            break;
        case 604:
            sprite.position.x = thousandths(value);
            sprite.flags |= 1;
            break;
        case 605:
            sprite.position.y = thousandths(value);
            sprite.flags |= 1;
            break;
        case 606:
            sprite.position.z = thousandths(value);
            sprite.flags |= 1;
            break;
        case 607:
            if (value) {
                sprite.flags |= 8;
            } else {
                sprite.flags &= ~8u;
            }
            break;
        default:
            break;
    }
}

// 0x00415af0 Sprite::SetFrame
void ScriptVm::sprite_set_frame(ScriptSprite& sprite, int frame) {
    sprite.frame = static_cast<std::uint32_t>(clamp(frame, sprite.frame_count));
    if (sprite.frame >= 1) {
        sprite.flags |= 2;
    } else {
        sprite.flags &= ~2u;
    }
}

// 0x0041adf0 TrackSound::GetValue
int ScriptVm::sound_get_value(const ScriptSound& sound, int id) {
    switch (id) {
        case 700:
            return (sound.flags & 1) == 1;
        case 701:
            return (sound.flags & 2) == 2;
        case 702:
            return (sound.flags & 4) == 4;
        case 703:
            return sound.volume;
        default:
            break;
    }
    return 0;
}

// 0x0041ae60 TrackSound::SetValue
void ScriptVm::sound_set_value(ScriptSound& sound, int id, int value) {
    switch (id) {
        case 701:
            sound_set_playing(sound, value);
            break;
        case 703:  // TrackSound::SetVolume (0x0041aef0), percent
            sound.flags |= 8;
            sound.volume = value >= 100 ? 100 : (value > 0 ? value : 0);
            break;
        default:
            break;
    }
}

// 0x0041ae90 TrackSound::SetPlaying
void ScriptVm::sound_set_playing(ScriptSound& sound, int playing) {
    if ((sound.flags & 1) == 1) {
        if (playing) {
            if (!(sound.flags & 2)) {
                sound_stop(sound);
                sound.flags |= 2;
                sound_play(sound);
            }
            return;
        }
        sound_stop(sound);
        sound.flags &= ~2u;
    } else if (playing) {
        sound.flags |= 2;
    } else {
        sound.flags &= ~2u;
    }
}

// The volume of a track sound: its own, scaled by the view when it comes from a point (TrackSound::Play and Update,
// 0x0041b050 and 0x0041af40, ScaleVolume 0x0041b020); the point is on the ground
int ScriptVm::sound_volume(const ScriptSound& sound) {
    if (!(sound.flags & 4) || !sound.point || placing_sound_) return sound.volume;
    // Script::GetPoint evaluates an expression that could draw a random number or set a variable. The sound must not
    // change the race, so everything it could touch is put back.
    const std::uint32_t random_state = sim_->random.state;
    const int executed = executed_;
    const std::vector<int> variables = variables_;
    const std::string fault = fault_;
    placing_sound_ = true;  // a point that starts a sound does not look for the place of that one too
    const Vec3* where = point(static_cast<unsigned>(sound.point));
    placing_sound_ = false;
    const bool found = where != nullptr;
    const Vec3 place = found ? *where : Vec3{};
    sim_->random.state = random_state;
    executed_ = executed;
    variables_ = variables;
    fault_ = fault;
    if (!found) return sound.volume;
    return sim_->sound.scale(place.x, place.y, sim_->grid.get_height(place), sound.volume);
}

// 0x0041b050 TrackSound::Play
void ScriptVm::sound_play(ScriptSound& sound) {
    if ((sound.flags & 1) == 1) return;
    if (sim_->sound.enabled) sim_->sound.start(sound.sound, (sound.flags & 2) != 0, sound_volume(sound));
    sound.unk0x0c = 0;
    sound.flags |= 1;
}

// 0x0041b1a0 TrackSound::Stop and Remove (0x0041b140)
void ScriptVm::sound_stop(ScriptSound& sound) {
    if ((sound.flags & 1) == 1) sim_->sound.stop(sound.sound);
    sound.flags &= ~1u;
}

// 0x0041b210 TrackSoundList::Step: a started sound that is wanted goes on (Update), one that is not wanted is over
// when it is idle. Whether it is idle is for the player to know; the race does not wait for it, so a sound that is not
// wanted is over at once (it plays to its end all the same).
void ScriptVm::sounds_step() {
    for (std::size_t i = 1; i < sounds.size(); i++) {
        ScriptSound& sound = sounds[i];
        if ((sound.flags & 1) != 1) continue;
        if ((sound.flags & 2) != 2) {
            sound.flags &= ~1u;
        } else if (sim_->sound.enabled) {
            sim_->sound.update(sound.sound, true, sound_volume(sound));
        }
    }
}

// 0x0041b640 Track::SetValue: 800 to 803 turn the vehicle of that player towards a part of the track
void ScriptVm::track_set_value(int id, int value) {
    if (id < 800 || id > 803) return;
    const std::vector<TrackPart>& parts = sim_->track_parts.parts;
    if (value <= 0 || static_cast<std::size_t>(value) >= parts.size()) return;
    for (Vehicle& vehicle : sim_->vehicles) {
        if (vehicle.view_number == id - 800) {
            const Vec3& where = parts[static_cast<std::size_t>(value)].position;
            Vec3 offset;
            offset.x = F(D(where.x) - vehicle.position.x);
            offset.y = F(D(where.y) - vehicle.position.y);
            offset.z = F(D(where.z) - vehicle.position.z);
            vehicle.unk0x004231a0(offset);
            break;
        }
    }
}

}  // namespace funk::sim
