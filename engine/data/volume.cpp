#include "data/volume.h"
#include "re/ci_path.h"

#include <cctype>
#include <cstring>
#include <fstream>
#include <iterator>

namespace funk {
namespace {

constexpr std::size_t kHeader = 9 + 2 + 2 + 4 + 0x18;  // magic, version, count, order, key
constexpr std::size_t kNameBytes = 0x18;
constexpr std::size_t kRecordHead = kNameBytes + 4;  // name and size
constexpr std::uint16_t kVersion = 2000;             // older volumes keep a 13 byte name, which this reader skips

template <class T>
T read(const std::vector<std::uint8_t>& b, std::size_t at) {
    T v{};
    std::memcpy(&v, b.data() + at, sizeof(v));
    return v;
}

bool equal_no_case(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i])))
            return false;
    }
    return true;
}

}  // namespace

bool Volume::fail(const std::string& why) {
    error_ = why;
    bytes_.clear();
    entries_.clear();
    order_ = {};  // hash() uses it, also after a failed load
    return false;
}

bool Volume::load(const std::string& path) {
    std::ifstream in(re::ci_path(path), std::ios::binary);
    if (!in) return fail("cannot open " + path);
    std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (in.bad()) return fail("cannot read " + path);
    if (!parse(std::move(bytes))) return fail(path + ": " + error_);
    return true;
}

bool Volume::parse(std::vector<std::uint8_t> bytes) {
    bytes_ = std::move(bytes);
    entries_.clear();
    error_.clear();
    if (bytes_.size() < kHeader || std::memcmp(bytes_.data(), "TBVolume", 9) != 0) return fail("not a volume");
    version_ = read<std::uint16_t>(bytes_, 9);
    if (version_ != kVersion) return fail("unsupported volume version " + std::to_string(version_));
    const std::size_t count = read<std::uint16_t>(bytes_, 11);
    std::memcpy(order_.data(), &bytes_[13], order_.size());
    std::memcpy(key_.data(), &bytes_[17], key_.size());
    for (std::uint8_t o : order_) {
        if (o >= kNameBytes) return fail("hash order outside the name");
    }
    if (count > (bytes_.size() - kHeader) / 8) return fail("entry table beyond the end");
    entries_.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        const std::size_t at = kHeader + i * 8;
        Entry e;
        e.hash = read<std::int32_t>(bytes_, at);
        const std::size_t record = read<std::uint32_t>(bytes_, at + 4);
        if (record > bytes_.size() || bytes_.size() - record < kRecordHead) return fail("entry record beyond the end");
        const char* raw = reinterpret_cast<const char*>(&bytes_[record]);
        e.name.assign(raw, strnlen(raw, kNameBytes));
        e.size = read<std::uint32_t>(bytes_, record + kNameBytes);
        e.offset = record + kRecordHead;
        if (e.size > bytes_.size() - e.offset) return fail("entry " + e.name + " beyond the end");
        entries_.push_back(std::move(e));
    }
    return true;
}

Blob Volume::data(std::size_t index) const {
    const Entry& e = entries_.at(index);
    return {bytes_.data() + e.offset, e.size};
}

std::int32_t Volume::hash(const std::string& name) const {
    std::uint8_t text[kNameBytes] = {};
    std::uint16_t sum = 0;
    std::uint16_t parity = 0;
    std::size_t out = 0;
    std::size_t key = 0;
    for (std::size_t i = 0; i < name.size() && out < kNameBytes; ++i) {
        auto c = static_cast<std::uint8_t>(name[i]);
        if (c == 0) break;
        if (c >= 'a' && c <= 'z') c ^= 0x20;
        text[out] = c;
        sum = static_cast<std::uint16_t>(sum + key_[key++] * c);
        parity ^= c;
        if (c == '\\' || c == ':' || c == '|') {  // only the part behind the last separator counts
            std::memset(text, 0, sizeof(text));
            parity = 0;
            sum = 0;
            out = 0;
            key = 0;
        } else {
            ++out;
        }
    }
    std::uint32_t h = 0;
    for (std::uint8_t o : order_) h = (h << 8) + text[o];
    const auto product = static_cast<std::int16_t>(parity * sum);
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(static_cast<std::int32_t>(product)) + h);
}

Blob Volume::find(const std::string& name) const {
    const std::int32_t wanted = hash(name);
    std::size_t cut = name.find_last_of("\\:|");
    const std::string last = cut == std::string::npos ? name : name.substr(cut + 1);
    for (std::size_t i = 0; i < entries_.size(); ++i) {
        if (entries_[i].hash == wanted && equal_no_case(entries_[i].name, last.substr(0, kNameBytes))) return data(i);
    }
    return {};
}

}  // namespace funk
