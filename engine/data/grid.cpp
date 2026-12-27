#include "data/grid.h"

#include <cmath>
#include <cstring>

namespace funk {
namespace {

constexpr std::uint32_t kMagic = 0xbacabaca;
constexpr std::size_t kHeader = 0x28;  // the types follow
constexpr int kMaxShift = 14;

template <class T>
T read(Blob b, std::size_t at) {
    T v{};
    std::memcpy(&v, b.data + at, sizeof(v));
    return v;
}

}  // namespace

bool read_grid(Blob grd, TrackGrid& out, std::string& error) {
    if (grd.size < kHeader) {
        error = "grid too short";
        return false;
    }
    out = {};
    out.magic = read<std::uint32_t>(grd, 0);
    if (out.magic != kMagic) {
        error = "not a grid";
        return false;
    }
    out.version = read<std::uint32_t>(grd, 4);
    out.origin_x = read<float>(grd, 8);
    out.origin_y = read<float>(grd, 0x0c);
    out.base_height = read<float>(grd, 0x10);
    out.scale = read<float>(grd, 0x14);
    out.shift = read<std::int32_t>(grd, 0x18);
    out.width = read<std::int32_t>(grd, 0x1c);
    out.height = read<std::int32_t>(grd, 0x20);
    const auto heights = read<std::uint32_t>(grd, 0x24);  // offset of the heights from the types
    if (out.shift < 0 || out.shift > kMaxShift || out.width < 0 || out.width > (1 << out.shift) || out.height < 0 ||
        out.height > (1 << kMaxShift)) {
        error = "grid size out of range";
        return false;
    }
    if (!std::isfinite(out.origin_x) || !std::isfinite(out.origin_y) || !std::isfinite(out.base_height) ||
        !std::isfinite(out.scale) || out.scale <= 0) {
        error = "grid position or scale is not a number that can be used";
        return false;
    }
    const std::size_t cells = static_cast<std::size_t>(out.height) << out.shift;
    const std::size_t room = grd.size - kHeader;
    if (cells > room || heights < cells || heights > room || cells > (room - heights) / 2) {
        error = "grid data beyond the end";
        return false;
    }
    out.types.assign(grd.data + kHeader, grd.data + kHeader + cells);
    out.heights.resize(cells);
    if (cells > 0) std::memcpy(out.heights.data(), grd.data + kHeader + heights, cells * 2);
    return true;
}

}  // namespace funk
