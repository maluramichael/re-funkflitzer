#include "data/depth.h"

#include <algorithm>
#include <cstring>

#include "data/bitmap.h"

namespace funk {
namespace {

// Where the data of the frame after `data` in file order starts (or the end of the set): a plain mask frame has no
// stored size, it ends where the next frame's data begins.
std::size_t end_of_plain_data(Blob set, std::size_t data) {
    std::size_t end = set.size;
    const int count = frame_count(set);
    for (int i = 0; i < count; ++i) {
        FrameHeader other;
        std::string ignored;
        if (!read_frame_header(set, i, other, ignored)) break;
        if (other.data > data) end = std::min(end, other.data);
    }
    return end;
}

}  // namespace

bool decode_depth_frame(Blob set, int index, DepthFrame& out, std::string& error) {
    FrameHeader frame;
    if (!read_frame_header(set, index, frame, error)) return false;
    if (frame.width % 2 != 0 || (frame.origin_x % 2) != 0) {
        error = "depth frame width is not a whole number of 16-bit values";
        return false;
    }
    const std::size_t limit = static_cast<std::size_t>(frame.width) * frame.height;
    if (limit > kMaxImageBytes) {
        error = "depth frame is too large";
        return false;
    }
    std::vector<std::uint8_t> bytes;
    const Blob tail{set.data + frame.data, set.size - frame.data};
    if (frame.packing == 0) {
        const std::size_t size = std::min(limit, end_of_plain_data(set, frame.data) - frame.data);
        bytes.assign(tail.data, tail.data + size);
    } else if (!unpack_lzo(tail, limit, bytes, error)) {
        return false;
    }
    if (bytes.size() % 2 != 0) {
        error = "depth data is not a whole number of 16-bit values";
        return false;
    }
    out.origin_x = frame.origin_x / 2;
    out.origin_y = frame.origin_y;
    out.width = frame.width / 2;
    out.height = frame.height;
    out.depths.resize(bytes.size() / 2);
    if (!bytes.empty()) std::memcpy(out.depths.data(), bytes.data(), bytes.size());
    return true;
}

}  // namespace funk
