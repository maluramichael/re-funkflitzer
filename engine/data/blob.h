#pragma once
// A view of bytes owned by someone else (a loaded resource block).
#include <cstddef>
#include <cstdint>

namespace funk {

struct Blob {
    const std::uint8_t* data = nullptr;
    std::size_t size = 0;

    explicit operator bool() const { return data != nullptr; }
};

}  // namespace funk
