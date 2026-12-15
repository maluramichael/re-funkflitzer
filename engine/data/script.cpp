#include "data/script.h"

#include <cstring>

namespace funk {
namespace {

constexpr std::uint32_t kMagic = 0xacacacac;
constexpr std::uint32_t kVersion = 0x27;
constexpr std::size_t kFileHead = 0x18;
constexpr std::size_t kHeaderSize = 21 * 4;

template <class T>
T read(const std::vector<std::uint8_t>& b, std::size_t at) {
    T v{};
    std::memcpy(&v, b.data() + at, sizeof(v));
    return v;
}

// A zero-terminated string at `at`, false if it does not end inside the file.
bool read_string(const std::vector<std::uint8_t>& b, std::size_t at, std::string& out) {
    if (at >= b.size()) return false;
    const char* text = reinterpret_cast<const char*>(b.data() + at);
    const std::size_t length = strnlen(text, b.size() - at);
    if (length == b.size() - at) return false;
    out.assign(text, length);
    return true;
}

}  // namespace

std::size_t ScriptData::table_begin(std::size_t index) const {
    return kFileHead + static_cast<std::size_t>(header.at(index));
}

std::size_t ScriptData::table_end(std::size_t index) const {
    return index + 1 < header.size() ? table_begin(index + 1) : bytes.size();
}

bool read_script(Blob cs, ScriptData& out, std::string& error) {
    out = {};
    if (cs.size < kFileHead + kHeaderSize) {
        error = "script too short";
        return false;
    }
    out.bytes.assign(cs.data, cs.data + cs.size);
    const auto& b = out.bytes;
    out.magic = read<std::uint32_t>(b, 0);
    out.version = read<std::uint32_t>(b, 4);
    if (out.magic != kMagic || out.version != kVersion) {
        error = "not a script";
        return false;
    }
    out.start_task = read<std::int32_t>(b, 8);
    out.unknown14 = read<std::int32_t>(b, 0x14);
    for (std::size_t i = 0; i < out.header.size(); ++i) {
        out.header[i] = read<std::int32_t>(b, kFileHead + i * 4);
        // the tables follow the header, in order, inside the file
        const auto at = static_cast<std::int64_t>(out.header[i]) + static_cast<std::int64_t>(kFileHead);
        if (out.header[i] < static_cast<std::int32_t>(kHeaderSize) || at > static_cast<std::int64_t>(b.size()) ||
            (i > 0 && out.header[i] < out.header[i - 1])) {
            error = "table " + std::to_string(i) + " is out of order or beyond the end";
            return false;
        }
    }
    const std::size_t counts[5] = {kPartCount, kPropCount, kTaskCount, kSpriteCount, kSoundCount};
    std::int32_t* targets[5] = {&out.part_count, &out.prop_count, &out.task_count, &out.sprite_count, &out.sound_count};
    for (int i = 0; i < 5; ++i) {
        const std::size_t at = out.table_begin(counts[i]);
        if (at > b.size() - 4) {
            error = "count beyond the end";
            return false;
        }
        *targets[i] = read<std::int32_t>(b, at);
        if (*targets[i] < 0) {
            error = "negative count";
            return false;
        }
    }
    const std::size_t strings = out.table_begin(kStrings);
    const auto title = static_cast<std::int64_t>(read<std::int32_t>(b, 0x0c));
    const auto description = static_cast<std::int64_t>(read<std::int32_t>(b, 0x10));
    if (title < 0 || description < 0 || !read_string(b, strings + static_cast<std::size_t>(title), out.title) ||
        !read_string(b, strings + static_cast<std::size_t>(description), out.description)) {
        error = "title or description outside the strings";
        return false;
    }
    return true;
}

}  // namespace funk
