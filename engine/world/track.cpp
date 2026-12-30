#include "world/track.h"

#include <algorithm>
#include <cmath>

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

void apply_gamma(Palette& palette, int gamma_percent) {
    const int percent = std::clamp(gamma_percent, 0, 100);
    if (percent == 0 || percent == 50) return;
    const double exponent = 1.0 / (percent * 0.02);
    for (int i = 10; i <= 245; ++i) {
        std::uint32_t changed = palette[i] & 0xff000000u;
        for (int shift = 0; shift <= 16; shift += 8) {
            const int value = (palette[i] >> shift) & 0xff;
            // GammaValue (0x0044f140) rounds to the nearest
            const int bent = static_cast<int>(std::lround(std::pow(value * (1.0 / 255.0), exponent) * 255.0));
            changed |= static_cast<std::uint32_t>(std::clamp(bent, 0, 255)) << shift;
        }
        palette[i] = changed;
    }
}

}  // namespace funk
