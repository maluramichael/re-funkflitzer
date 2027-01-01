#include "data/resblock.h"
#include "re/ci_path.h"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <filesystem>
#include <fstream>

namespace funk {
namespace {

constexpr std::uint32_t kMagic = 0x0ba99a9e;
constexpr std::size_t kHeader = 8;
constexpr std::size_t kEntry = 16;
constexpr std::size_t kNameBytes = 12;

std::uint32_t read_u32(const std::vector<std::uint8_t>& b, std::size_t at) {
    std::uint32_t v = 0;
    std::memcpy(&v, &b[at], sizeof(v));
    return v;
}

std::string upper(std::string s) {
    for (char& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return s;
}

}  // namespace

bool ResBlock::fail(const std::string& why) {
    error_ = why;
    bytes_.clear();
    entries_.clear();
    return false;
}

bool ResBlock::load(const std::string& path) {
    // A stream opens a folder on Linux and throws at the first read, so ask first (an empty block name).
    const std::string file = re::ci_path(path);
    std::ifstream in(file, std::ios::binary | std::ios::ate);
    if (!in || std::filesystem::is_directory(file)) return fail("cannot open " + path);
    // In one read: byte by byte through a stream iterator took 5 ms per MB, 75 ms for main.rbx, which a race loads
    // several times.
    const std::streamoff size = in.tellg();
    if (size < 0) return fail("cannot read " + path);
    std::vector<std::uint8_t> bytes;
    // The Win32 size_t has 32 bits: the size of a file of 4 GiB would wrap in the cast below, and read() would be
    // asked for more than the buffer holds.
    if (static_cast<std::uintmax_t>(size) > bytes.max_size()) return fail(path + " is too large");
    bytes.resize(static_cast<std::size_t>(size));
    in.seekg(0);
    if (!in.read(reinterpret_cast<char*>(bytes.data()), size)) return fail("cannot read " + path);
    if (!parse(std::move(bytes))) return fail(path + ": " + error_);
    return true;
}

bool ResBlock::parse(std::vector<std::uint8_t> bytes) {
    bytes_ = std::move(bytes);
    entries_.clear();
    error_.clear();
    if (bytes_.size() < kHeader || read_u32(bytes_, 0) != kMagic) return fail("not a resource block");
    const std::size_t count = read_u32(bytes_, 4);
    if (count > (bytes_.size() - kHeader) / kEntry) return fail("entry table beyond the end");
    entries_.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        const std::size_t at = kHeader + i * kEntry;
        const char* raw = reinterpret_cast<const char*>(&bytes_[at]);
        Entry e;
        e.name.assign(raw, strnlen(raw, kNameBytes));
        const std::size_t offset = read_u32(bytes_, at + kNameBytes);
        if (offset > bytes_.size() - 4) return fail("entry " + e.name + " beyond the end");
        e.size = read_u32(bytes_, offset);
        e.offset = offset + 4;
        if (e.size > bytes_.size() - e.offset) return fail("entry " + e.name + " beyond the end");
        entries_.push_back(std::move(e));
    }
    return true;
}

Blob ResBlock::data(std::size_t index) const {
    const Entry& e = entries_.at(index);
    return {bytes_.data() + e.offset, e.size};
}

Blob ResBlock::find(const std::string& name) const {
    const std::string key = upper(name);
    const auto it = std::find_if(entries_.begin(), entries_.end(), [&](const Entry& e) { return e.name == key; });
    if (it == entries_.end()) return {};
    return {bytes_.data() + it->offset, it->size};
}

}  // namespace funk
