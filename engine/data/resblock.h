#pragma once
// Resource blocks (.rbx), the archives of the game (ResBlock, src/chaos/io/resblock.cpp).
// Layout: magic 0x0ba99a9e, entry count, then per entry 12 name bytes (upper case, zero padded, sorted) and the
// offset of the entry; at that offset a 32-bit size followed by the data.
#include <cstdint>
#include <string>
#include <vector>

#include "data/blob.h"

namespace funk {

class ResBlock {
public:
    // Reads the whole file. false if it is missing or not a valid resource block, reason in error().
    bool load(const std::string& path);
    bool parse(std::vector<std::uint8_t> bytes);

    // The data of an entry, empty if there is none. Names match without regard to case, like the original.
    Blob find(const std::string& name) const;
    std::size_t count() const { return entries_.size(); }
    // Entry `index` in table order (sorted by name), for walking the whole archive.
    const std::string& name(std::size_t index) const { return entries_.at(index).name; }
    Blob data(std::size_t index) const;
    const std::string& error() const { return error_; }

private:
    struct Entry {
        std::string name;
        std::size_t offset;  // of the data, behind the size field
        std::size_t size;
    };

    bool fail(const std::string& why);

    std::vector<std::uint8_t> bytes_;
    std::vector<Entry> entries_;
    std::string error_;
};

}  // namespace funk
