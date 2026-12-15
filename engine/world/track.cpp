#include "world/track.h"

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
    return true;
}

}  // namespace funk
