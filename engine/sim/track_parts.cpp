#include "sim/track_parts.h"

#include <cstring>

namespace funk::sim {

namespace {

constexpr std::size_t kEntry = 0x2c;

template <class T>
T read(const std::vector<std::uint8_t>& b, std::size_t at) {
    T v{};
    std::memcpy(&v, b.data() + at, sizeof(v));
    return v;
}

}  // namespace

void TrackPartList::load(const ScriptData& script) {
    parts.clear();
    const std::vector<std::uint8_t>& b = script.bytes;
    const std::int32_t count = script.part_count;
    if (count <= 0 || count > 0x1000) return;
    const std::size_t first = script.table_begin(kParts);
    if (first + kEntry * (static_cast<std::size_t>(count) + 1) > b.size()) return;
    parts.resize(static_cast<std::size_t>(count) + 1);
    for (std::size_t i = 1; i <= static_cast<std::size_t>(count); ++i) {
        const std::size_t at = first + i * kEntry;
        TrackPart& p = parts[i];
        p.flags = read<std::uint32_t>(b, at);
        p.part = read<std::int32_t>(b, at + 0x04);
        p.unk0x08 = read<std::int32_t>(b, at + 0x08);
        p.unk0x0c = read<std::int32_t>(b, at + 0x0c);
        p.unk0x10 = read<std::int32_t>(b, at + 0x10);
        p.task = read<std::int32_t>(b, at + 0x14);
        p.position = Vec3{read<float>(b, at + 0x18), read<float>(b, at + 0x1c), read<float>(b, at + 0x20)};
        p.frame = read<std::int32_t>(b, at + 0x24);
        p.frame_count = read<std::int32_t>(b, at + 0x28);
    }
}

const TrackPart* TrackPartList::get(int part) const {
    for (std::size_t i = parts.size(); i-- > 1;)  // MapParts: the last entry of a part wins
        if (parts[i].part == part) return &parts[i];
    return nullptr;
}

unsigned frame_count_of(const Model& model, int part) {
    if (part < 0 || static_cast<std::size_t>(part) >= model.parts.size()) return 0;
    const ModelPart& p = model.parts[static_cast<std::size_t>(part)];
    unsigned count = static_cast<unsigned>(p.keys.size());
    if (p.frames.size() > count) count = static_cast<unsigned>(p.frames.size());
    return count;
}

int TrackPartList::find_at(const Model& model, const Vec3& position) const {
    for (std::size_t i = 1; i < parts.size(); ++i) {
        const TrackPart& part = parts[i];
        if (!part.task || frame_count_of(model, part.part) == 0) continue;
        // ModelData::IsInside (0x00414f90): the box of the part in the frame, seen from above
        const ModelPart& p = model.parts[static_cast<std::size_t>(part.part)];
        Vec3 min = p.min;
        Vec3 max = p.max;
        const unsigned frame = static_cast<unsigned>(part.frame);
        if (frame > 0 && !p.keys.empty()) {
            // ModelData::GetKey: the key of the frame, the frame clamped to 1 .. key count
            unsigned clamped = frame < p.keys.size() ? (frame <= 1 ? 1u : frame) : static_cast<unsigned>(p.keys.size());
            const ModelKey& key = p.keys[clamped - 1];
            min.x += key.offset.x;
            min.y += key.offset.y;
            max.x += key.offset.x;
            max.y += key.offset.y;
        }
        if (position.x >= min.x && position.x <= max.x && position.y >= min.y && position.y <= max.y) return part.part;
    }
    return 0;
}

}  // namespace funk::sim
