#pragma once
// The audio tracks of the game CD as the files the engine plays (audio/music.h): `music/trackNN.wav` of the game
// folder, NN = the track number on the disc. The source is a .cue/.bin image of the CD (here) or a CD drive
// (platform/cd_drive.h, Windows). A track that already has a file is left alone.
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace funk::audio {

constexpr std::uint32_t kCdSectorBytes = 2352;  // one audio sector: 588 frames of 16 bit stereo at 44100 Hz

struct CdImport {
    int written = 0;    // files made
    int kept = 0;       // tracks that had a file already
    std::string error;  // empty: everything asked for is there
    // Audio sectors of the whole disc and those done so far, for the share CdProgress gets.
    std::uint32_t total = 0, done = 0;
};

// Called before each piece of a track with the share of the disc done, 0 to 1; false stops the copy.
using CdProgress = std::function<bool(int track, double done)>;
// `count` sectors from sector `first` of the track, count * kCdSectorBytes bytes.
using CdSectorReader = std::function<bool(std::uint32_t first, std::uint32_t count, std::uint8_t* out)>;

// Writes one track. A half written file is removed. False (reason in result.error) ends the whole import.
bool write_cd_track(const std::string& game_dir, int track, std::uint32_t sectors, const CdSectorReader& read,
                    const CdProgress& progress, CdImport& result);

struct CueTrack {
    int number = 0;
    std::string file;          // as written in the FILE line
    std::uint64_t offset = 0;  // bytes, INDEX 01
    std::uint32_t sectors = 0;
};

// The audio tracks of a cue sheet. `file_size` gives the length of a FILE in bytes, 0 if there is none. Empty with the
// reason in `error` if there is no audio track or the sheet does not add up.
std::vector<CueTrack> cue_audio_tracks(const std::string& cue,
                                       const std::function<std::uint64_t(const std::string&)>& file_size,
                                       std::string& error);

CdImport import_cue(const std::string& cue_path, const std::string& game_dir, const CdProgress& progress = nullptr);

}  // namespace funk::audio
