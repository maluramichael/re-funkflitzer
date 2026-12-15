// Every file of the installation, read with its reader.
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <filesystem>
#include <map>
#include <set>
#include <string>

#include "data/bitmap.h"
#include "data/depth.h"
#include "data/font.h"
#include "data/grid.h"
#include "data/model.h"
#include "data/resblock.h"
#include "data/script.h"
#include "data/wave.h"
#include "re/test.h"

using re::test::check;

namespace {

namespace fs = std::filesystem;

std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

std::string extension(const std::string& name) {
    const std::size_t dot = name.rfind('.');
    return dot == std::string::npos ? "" : lower(name.substr(dot));
}

struct Count {
    int read = 0;
    int failed = 0;
};

struct Report {
    std::map<std::string, Count> counts;
    std::vector<std::string> failures;

    void ok(const std::string& type) { ++counts[type].read; }
    void fail(const std::string& type, const std::string& what, const std::string& why) {
        ++counts[type].failed;
        failures.push_back(what + ": " + why);
    }
};

void read_entry(Report& report, const std::string& archive, const std::string& name, funk::Blob blob) {
    const std::string type = extension(name);
    const std::string what = archive + "/" + name;
    std::string error;
    if (type == ".bmx") {
        const int frames = funk::frame_count(blob);
        bool good = frames >= 0;
        if (!good) error = "no header";
        for (int i = 0; good && i < frames; ++i) {
            funk::IndexedImage image;
            good = funk::decode_frame(blob, i, image, error);
            if (!good) error = "frame " + std::to_string(i) + ": " + error;
        }
        if (good)
            report.ok(type);
        else
            report.fail(type, what, error);
    } else if (type == ".zbx") {
        const int frames = funk::frame_count(blob);
        bool good = frames >= 0;
        if (!good) error = "no header";
        for (int i = 0; good && i < frames; ++i) {
            funk::DepthFrame depth;
            good = funk::decode_depth_frame(blob, i, depth, error);
            if (!good) error = "frame " + std::to_string(i) + ": " + error;
        }
        if (good)
            report.ok(type);
        else
            report.fail(type, what, error);
    } else if (type == ".mod") {
        funk::Model model;
        if (funk::read_model(blob, model, error))
            report.ok(type);
        else
            report.fail(type, what, error);
    } else if (type == ".grd") {
        funk::TrackGrid grid;
        if (funk::read_grid(blob, grid, error))
            report.ok(type);
        else
            report.fail(type, what, error);
    } else if (type == ".fnx") {
        funk::BitmapFont font;
        if (funk::read_font(blob, font, error))
            report.ok(type);
        else
            report.fail(type, what, error);
    } else if (type == ".wav") {
        funk::Wave wave;
        if (funk::read_wave(blob, wave, error) && wave.frames() > 0)
            report.ok(type);
        else
            report.fail(type, what, error.empty() ? "no samples" : error);
    } else {
        ++report.counts["no reader yet"].read;
    }
}

}  // namespace

RE_TEST_DATA(every_file_of_the_installation) {
    Report report;
    for (const auto& item : fs::recursive_directory_iterator(game_dir)) {
        if (!item.is_regular_file()) continue;
        const std::string path = item.path().generic_string();
        const std::string rel = fs::relative(item.path(), game_dir).generic_string();
        const std::string type = extension(rel);
        if (type == ".rbx") {
            funk::ResBlock block;
            if (!block.load(path)) {
                report.fail(type, rel, block.error());
                continue;
            }
            report.ok(type);
            for (std::size_t i = 0; i < block.count(); ++i) read_entry(report, rel, block.name(i), block.data(i));
        }
    }
    for (const auto& [type, count] : report.counts)
        std::printf("%-8s read %5d failed %d\n", type.c_str(), count.read, count.failed);
    for (const auto& f : report.failures) std::printf("FAILED %s\n", f.c_str());
    check(report.failures.empty(), std::to_string(report.failures.size()) + " files could not be read");
}
