#pragma once
// The parts of the track model that the scripts control (TrackPart and TrackPartList, src/sim/trackpart.h). The table
// is read from the script file; the scripts themselves do not run, so the entries keep the values of the file.
#include <cstdint>
#include <string>
#include <vector>

#include "data/model.h"
#include "data/script.h"
#include "sim/vecmath.h"

namespace funk::sim {

struct TrackPart {
    std::uint32_t flags = 0;  // m_flags, 1 = active
    int part = 0;             // m_part, of the track model
    int unk0x08 = 0;
    int unk0x0c = 0;  // what a wheel on the part gets as traction
    int unk0x10 = 0;  // what a wheel on the part gets as speed up
    int task = 0;     // m_unk0x14, the task that starts when a vehicle enters the part
    Vec3 position;
    int frame = 0;        // m_frame
    int frame_count = 0;  // m_frameCount
};

class TrackPartList {
public:
    // Reads the table (0x2c bytes per entry, numbered from 1) from a script. An unreadable table stays empty.
    void load(const ScriptData& script);

    // 0x00415f40 TrackPartList::Get: 0 if the scripts do not control the part `part` of the track model
    const TrackPart* get(int part) const;
    // 0x00415f70 TrackPartList::FindAt: the part of the track model at `position`, 0 if there is none
    int find_at(const Model& model, const Vec3& position) const;

    std::vector<TrackPart> parts;  // m_parts, index 0 unused
};

// 0x00414ee0 ModelData::GetFrameCount: the larger of the key frames and the mesh frames of a part
unsigned frame_count_of(const Model& model, int part);

}  // namespace funk::sim
