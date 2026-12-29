#include "sim/pickups.h"

#include <cctype>
#include <cmath>

#include "data/bitmap.h"
#include "data/model.h"
#include "data/resblock.h"
#include "sim/race_sim.h"
#include "sim/route.h"
#include "sim/track_parts.h"
#include "sim/weapons.h"

namespace funk::sim {

namespace {

inline double D(float v) {
    return v;
}
inline float F(double v) {
    return static_cast<float>(v);
}

std::string upper(std::string text) {
    for (char& c : text) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return text;
}

// the pickup types of g_pickupTypes (0x00469838): how long a box stays empty, 300 frames for all of them
constexpr int kDuration = 300;

}  // namespace

void TrackAssets::load(const ResBlock& block) {
    models.clear();
    frames.clear();
    rocket_min_x = rocket_min_y = 0.0f;
    fuse_parts.clear();
    ring_parts.clear();
    picture_poses.clear();
    for (std::size_t i = 0; i < block.count(); i++) {
        const std::string& name = block.name(i);
        const std::string key = upper(name);
        if (key.size() > 4 && key.compare(key.size() - 4, 4, ".MOD") == 0) {
            models.insert(key);
            static const char* const kBoxes[] = {"TURBO", "ROCKET", "BOMB", "OIL", "BUBBLE", "MONEY", "OCTOPUS"};
            bool box = false;
            for (const char* box_name : kBoxes) box = box || key == std::string(box_name) + ".MOD";
            const bool picture = key == "FINISH.MOD" || key == "LAP.MOD" || key == "ARROW.MOD";
            if (picture) {
                Model model;
                std::string error;
                if (read_model(block.data(i), model, error))
                    picture_poses[key.substr(0, key.size() - 4)] = static_cast<int>(frame_count_of(model, 1));
            }
            if (key == "ROCKETX.MOD" || key == "BOMBX.MOD" || box) {
                Model model;
                std::string error;
                if (read_model(block.data(i), model, error)) {
                    if (box) ring_parts[key.substr(0, key.size() - 4)] = find_part(model, "ring");
                    if (box) continue;
                    fuse_parts[key.substr(0, key.size() - 4)] = find_part(model, "fuse");
                    if (key == "ROCKETX.MOD" && !model.parts.empty()) {
                        rocket_min_x = model.parts[0].min.x;
                        rocket_min_y = model.parts[0].min.y;
                    }
                }
            }
        } else if (key.size() > 4 && key.compare(key.size() - 4, 4, ".BMX") == 0) {
            frames[key] = funk::frame_count(block.data(i));
        }
    }
}

bool TrackAssets::has_model(const std::string& name) const {
    return models.count(upper(name) + ".MOD") != 0;
}

int TrackAssets::frame_count(const std::string& name) const {
    const auto it = frames.find(upper(name) + ".BMX");
    return it == frames.end() ? -1 : it->second;
}

int TrackAssets::fuse_part(const std::string& name) const {
    const auto it = fuse_parts.find(upper(name));
    return it == fuse_parts.end() ? 0 : it->second;
}

int TrackAssets::ring_part(const std::string& name) const {
    const auto it = ring_parts.find(upper(name));
    return it == ring_parts.end() ? 0 : it->second;
}

int TrackAssets::picture_pose_count(const std::string& name) const {
    const auto it = picture_poses.find(upper(name));
    return it == picture_poses.end() ? 0 : it->second;
}

void SimModel::clear() {
    model.clear();
    shadow.clear();
    texture.clear();
    shadow_texture.clear();
    texture_frames = 0;
}

void SimModel::load(const TrackAssets& assets, const char* name, const char* texture_name, const char* other_name) {
    clear();
    if (!name) return;
    if (assets.has_model(name)) {
        model = name;
        if (assets.has_model(std::string(name) + "_")) shadow = std::string(name) + "_";
        const std::string base = texture_name ? texture_name : name;
        const int count = assets.frame_count(base);
        if (count >= 0) {
            texture = base;
            texture_frames = count;
        }
        if (other_name && assets.frame_count(other_name) >= 0) shadow_texture = other_name;
    }
    pose_frame = 0;
}

void Pickups::clear() {
    for (Pickup& p : items) p.type = 0;
}

// 0x00416710
bool Pickups::add(RaceSim& sim, const Vec3& position, int type) {
    if (type > 0 && type < 8 && sim.power_ups) {
        static const char* const names[8] = {nullptr, "TURBO", "ROCKET", "BOMB", "OIL", "BUBBLE", "MONEY", "OCTOPUS"};
        for (Pickup& pickup : items) {
            if (pickup.type) continue;
            pickup.type = type;
            pickup.position = position;
            pickup.position.z = F(sim.grid.get_height_exact(position) + 1.0f);
            pickup.time = 0;
            pickup.model = sim.add_model();
            if (pickup.model >= 0) {
                SimModel& m = sim.models[static_cast<std::size_t>(pickup.model)];
                m.load(sim.track_assets, names[type], nullptr, nullptr);
                m.position = pickup.position;
                m.own_part = sim.track_assets.ring_part(names[type]);
                // g_pickupTypes[type].m_color (0x00469838) as a COLORREF, looked up in the palette by the picture
                static const int colors[8] = {0, 0xffff, 0xffff00, 0xffffff, 0xffff00, 0xff00, 0xff00, 0xffffff};
                m.part_color = rgb_color(colors[type] & 0xff, (colors[type] >> 8) & 0xff, (colors[type] >> 16) & 0xff);
            }
            return true;
        }
    }
    return false;
}

// 0x004167c0
void Pickups::update(RaceSim& sim) {
    if (sim.frames >= next_frame) {
        frame++;
        next_frame = sim.frames + 10;
    }

    for (Pickup& pickup : items) {
        if (!pickup.type) continue;
        if (pickup.time > 0) {
            pickup.time--;
            if (pickup.time == 0) {
                const int sound = (sim.random.step() & 1) ? 0xbc7 : 0xbc8;  // the box is back
                sim.sound.start_at(sound, pickup.position.x, pickup.position.y, pickup.position.z);
            }
        }
        if (pickup.model >= 0) {
            SimModel& m = sim.models[static_cast<std::size_t>(pickup.model)];
            m.rotation.z = F(D(m.rotation.z) + 0.034906585f);
            m.part_rotation.x = F(D(m.part_rotation.x) + 0.1308997f);
            m.part_rotation.y = F(D(m.part_rotation.y) + 0.1308997f);
            m.part_rotation.z = F(D(m.part_rotation.z) + 0.1308997f);
            m.frame = static_cast<std::uint32_t>(frame);
            if (pickup.time) {
                m.flags |= 2;
            } else {
                m.flags &= ~2u;
            }
        }
    }

    sim.weapons.update(sim);
}

// 0x00416910
void PickupSlot::use(RaceSim& sim, const Vehicle& owner, bool fire) {
    if (fire && type) {
        if (cooldown > 0) cooldown--;

        if (!cooldown && !(type == 5 && (owner.unk0x134 & 0x20) == 0x20) && !(type == 1 && (owner.unk0xc4 & 1) == 1)) {
            sim.weapons.use(sim, owner.index, type);

            if (--count <= 0) {
                type = 0;
            } else {
                cooldown = 15;
            }
        }
    }
}

// 0x004169a0: the distance is compared as the register holds it (squares of the differences summed x, y, z)
void PickupSlot::collect(RaceSim& sim, const Vehicle& owner) {
    if (!sim.collect_pickups) return;
    for (Pickup& pickup : sim.pickups.items) {
        if (pickup.type && !pickup.time) {
            const double z = D(pickup.position.z) - owner.position.z;
            const double y = D(pickup.position.y) - owner.position.y;
            const double x = D(pickup.position.x) - owner.position.x;
            if (std::sqrt(x * x + y * y + z * z) < 4.0f) {
                if (type && pickup.type == type) {
                    if (++count > 3) {
                        count = 3;
                        return;
                    }
                } else {
                    fill(pickup.type);
                }

                pickup.time = kDuration;
                if (pickup.time && pickup.model >= 0) sim.models[static_cast<std::size_t>(pickup.model)].flags |= 2;

                if (owner.is_human() && pickup.type != 6) sim.sound.start((sim.random.step() & 1) ? 0xbc5 : 0xbc6);
                return;
            }
        }
    }
}

}  // namespace funk::sim
