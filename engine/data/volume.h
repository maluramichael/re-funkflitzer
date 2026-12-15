#pragma once
// Volumes (RCRacers.tbv): one packed file of many, found by a hash of the name (TBVolume, AddVolume and
// TBVolume::Hash in src/chaos/io/volume.cpp). Layout: "TBVolume" and a zero byte, version (2000), entry count, four
// bytes `order`, 0x18 bytes `key`, then per entry the hash and the offset of its record. A record is the name in 0x18
// bytes (zero padded), a 32-bit size and the data.
#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "data/blob.h"

namespace funk {

class Volume {
public:
    bool load(const std::string& path);
    bool parse(std::vector<std::uint8_t> bytes);

    std::size_t count() const { return entries_.size(); }
    const std::string& name(std::size_t index) const { return entries_.at(index).name; }
    Blob data(std::size_t index) const;
    // The entry for `name`, found the way the game does: by the hash of the last part of the path, then by name
    // without regard to case. Empty if there is none.
    Blob find(const std::string& name) const;
    // TBVolume::Hash
    std::int32_t hash(const std::string& name) const;
    // The hash the file lists for entry `index`.
    std::int32_t stored_hash(std::size_t index) const { return entries_.at(index).hash; }
    std::uint16_t version() const { return version_; }
    const std::string& error() const { return error_; }

private:
    struct Entry {
        std::int32_t hash = 0;
        std::string name;
        std::size_t offset = 0;  // of the data
        std::size_t size = 0;
    };

    bool fail(const std::string& why);

    std::vector<std::uint8_t> bytes_;
    std::vector<Entry> entries_;
    std::uint16_t version_ = 0;
    std::array<std::uint8_t, 4> order_{};
    std::array<std::uint8_t, 0x18> key_{};
    std::string error_;
};

}  // namespace funk
