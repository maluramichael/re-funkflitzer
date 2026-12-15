#pragma once
// Track scripts (.cs): head and tables, nothing is executed (ScriptFile and ScriptHeader in src/sim/script.h, IsScript,
// Script::SetData and ReadScriptInfo in src/sim/script.cpp). A file is a 0x18 byte ScriptFile, then the ScriptHeader of
// 21 offsets counted from the start of that header, in rising order, each starting a table. The element sizes of the
// tables are not described by the head; this reader only cuts the file into the tables and reads the counts, which the
// head keeps as offsets of 32-bit values.
#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "data/blob.h"

namespace funk {

struct ScriptData {
    std::uint32_t magic = 0;      // 0xacacacac
    std::uint32_t version = 0;    // 0x27
    std::int32_t start_task = 0;  // +0x08, index of the task Script::Load starts (ScriptFile::m_unk0x08)
    std::string title;
    std::string description;
    std::int32_t unknown14 = 0;  // +0x14, ScriptInfo::m_unk0xf4, 0 to 3 in the installation

    // The ScriptHeader, 21 offsets from the start of the header (file offset 0x18). Index by the enum below.
    std::array<std::int32_t, 21> header{};
    std::vector<std::uint8_t> bytes;  // the whole file

    // The counts the header points at (the number of parts, props, tasks, sprites and sounds of the track).
    std::int32_t part_count = 0;
    std::int32_t prop_count = 0;
    std::int32_t task_count = 0;
    std::int32_t sprite_count = 0;
    std::int32_t sound_count = 0;

    // File offsets of the table `index` of the header: from its start to the start of the next one (the last one runs
    // to the end of the file).
    std::size_t table_begin(std::size_t index) const;
    std::size_t table_end(std::size_t index) const;
};

// Positions in ScriptData::header (ScriptHeader members).
enum ScriptTable : std::size_t {
    kVariables = 0,
    kParts = 1,
    kProps = 2,
    kTasks = 3,
    kUnknown0x10 = 4,
    kSprites = 5,
    kSounds = 6,
    kCollections = 7,
    kUnknown0x20 = 8,
    kPartCount = 9,
    kPropCount = 10,
    kTaskCount = 11,
    kUnknown0x30 = 12,
    kSpriteCount = 13,
    kSoundCount = 14,
    kUnknown0x3c = 15,
    kStart = 16,
    kCode = 17,
    kExpressions = 18,
    kStrings = 19,
    kMembers = 20,
};

bool read_script(Blob cs, ScriptData& out, std::string& error);

}  // namespace funk
