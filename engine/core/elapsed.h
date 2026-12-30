#pragma once
// Time from a millisecond counter of 32 bit (GetTickCount): it wraps to 0 after 49.7 days of uptime, and the unsigned
// difference is still right across the wrap as long as the two readings are less than 49.7 days apart.
#include <cstdint>

namespace funk {

inline std::uint32_t elapsed_ms(std::uint32_t now, std::uint32_t last) {
    return now - last;
}

}  // namespace funk
