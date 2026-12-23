// The audio tracks of a CD image into music/ (audio/cd_import.h), on a made-up cue/bin in the temp folder.
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>

#include "audio/cd_import.h"
#include "audio/music.h"
#include "re/test.h"

using re::test::check;
using namespace funk::audio;
namespace fs = std::filesystem;

namespace {

void put(const fs::path& file, const std::string& content) {
    std::ofstream(file, std::ios::binary) << content;
}

std::string sectors(int count, char value, std::size_t size = kCdSectorBytes) {
    return std::string(static_cast<std::size_t>(count) * size, value);
}

// not fs::file_size: clang-tidy reports a finding inside the header of MSVC for it
long long length_of(const fs::path& file) {
    std::ifstream in(file, std::ios::binary | std::ios::ate);
    return in ? static_cast<long long>(in.tellg()) : -1;
}

}  // namespace

RE_TEST(cd_image_tracks_become_music_files) {
    const fs::path root = fs::temp_directory_path() / "funkflitzer_test_cd";
    fs::remove_all(root);
    fs::create_directories(root / "game");
    const std::string game = (root / "game").string();
    const std::string cue = (root / "disc.cue").string();

    // a data track of short sectors, then track 2 with a pregap of one sector, then track 3
    put(root / "disc.bin", sectors(3, 'd', 2048) + sectors(1, 'p') + sectors(25, 'A') + sectors(2, 'B'));
    put(root / "disc.cue",
        "FILE \"disc.bin\" BINARY\r\n  TRACK 01 MODE1/2048\r\n    INDEX 01 00:00:00\r\n"
        "  TRACK 02 AUDIO\r\n    INDEX 00 00:00:03\r\n    INDEX 01 00:00:04\r\n"
        "  TRACK 03 AUDIO\r\n    INDEX 01 00:00:29\r\n");

    const CdImport stopped = import_cue(cue, game, [](int, double) { return false; });
    check(!stopped.error.empty() && find_music_file(game, 2).empty() &&
              !std::ifstream(root / "game/music/track02.wav.part").good(),
          "a stopped copy leaves no half track");

    std::string shares;
    const CdImport first = import_cue(cue, game, [&shares](int track, double done) {
        shares += std::to_string(track) + ":" + std::to_string(static_cast<int>(done * 100)) + " ";
        return true;
    });
    // 25 sectors in two pieces and then 2: 0, 20 of 27, 25 of 27
    check(shares == "2:0 2:74 3:92 ", "the share of the disc done: " + shares);
    check(first.error.empty() && first.written == 2 && first.kept == 0, "both audio tracks: " + first.error);
    check(length_of(root / "game/music/track02.wav") == 44 + 25 * kCdSectorBytes &&
              length_of(root / "game/music/track03.wav") == 44 + 2 * kCdSectorBytes,
          "the length runs to the next track");
    check(find_music_file(game, 1).empty(), "the data track is no music");

    std::string error;
    auto source = open_music_file(find_music_file(game, 2), error);
    std::int16_t frame[2] = {};
    check(source && source->rate() == 44100 && source->read(frame, 1) == 1 && frame[0] == 0x4141 && frame[1] == 0x4141,
          "the engine plays it, from INDEX 01 on: " + error);

    put(root / "game/music/track02.wav", "mine");
    const CdImport again = import_cue(cue, game);
    check(
        again.error.empty() && again.written == 0 && again.kept == 2 && length_of(root / "game/music/track02.wav") == 4,
        "a track that is there stays as it is");

    // one file per track, as Redump writes them
    fs::remove_all(root / "game/music");
    put(root / "t2.bin", sectors(2, 'C'));
    put(root / "disc.cue", "FILE \"t2.bin\" BINARY\n  TRACK 02 AUDIO\n    INDEX 01 00:00:00\n");
    check(import_cue(cue, game).written == 1 && length_of(root / "game/music/track02.wav") == 44 + 2 * kCdSectorBytes,
          "a track file of its own");

    put(root / "disc.cue", "FILE \"gone.bin\" BINARY\n  TRACK 02 AUDIO\n    INDEX 01 00:00:00\n");
    check(!import_cue(cue, game).error.empty(), "a missing bin is named");
    put(root / "disc.cue", "FILE \"disc.bin\" BINARY\n  TRACK 01 MODE1/2048\n    INDEX 01 00:00:00\n");
    check(!import_cue(cue, game).error.empty(), "a disc without audio tracks");
    check(!import_cue((root / "none.cue").string(), game).error.empty(), "no cue sheet");
    fs::remove_all(root);
}
