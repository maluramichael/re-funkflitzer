#include "world/track.h"

#include "data/depth.h"
#include "data/resblock.h"

namespace funk {

bool load_track(const std::string& data_dir, const std::string& name, Track& out, std::string& error) {
    ResBlock block;
    if (!block.load(data_dir + "/" + name + ".rbx")) {
        error = block.error();
        return false;
    }
    const Blob backdrop = block.find("track.bmx");
    const Blob palette = block.find("track.plx");
    if (!backdrop || !palette) {
        error = name + ": track.bmx or track.plx missing";
        return false;
    }
    out.name = name;
    if (!decode_frame(backdrop, 0, out.backdrop, error) || !decode_palette(palette, out.palette, error)) {
        error = name + ": " + error;
        return false;
    }
    if (!read_model(block.find("track.mod"), out.model, error)) {
        error = name + ": track.mod: " + error;
        return false;
    }
    const std::size_t pixels = static_cast<std::size_t>(out.backdrop.width) * out.backdrop.height;
    out.depth.assign(pixels, 0xffff);
    const Blob zbx = block.find("track.zbx");
    if (zbx) {
        DepthFrame frame;
        if (!decode_depth_frame(zbx, 0, frame, error)) {
            error = name + ": track.zbx: " + error;
            return false;
        }
        if (frame.width == out.backdrop.width && frame.height == out.backdrop.height && frame.depths.size() == pixels) {
            out.depth = std::move(frame.depths);
        }
    }
    return true;
}

}  // namespace funk
