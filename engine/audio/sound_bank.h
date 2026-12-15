#pragma once
// The sounds of the game by number. The device of the original loads "sx_%04d.wav" (TBSoundDeviceDirect::GetFileName,
// src/chaos/sound/direct.cpp) and finds it in the archive of the track, in main.rbx, or as a file (ReadWave through
// FindFile: a loose file or RCRacers.tbv). Here the places are functions that return the bytes of a name, asked in
// that order.
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "audio/mixer.h"
#include "data/blob.h"

namespace funk::audio {

class SoundBank {
public:
    // The bytes of a file by name, empty if there is none. They only have to stay valid until the next call.
    using Finder = std::function<Blob(const std::string& name)>;

    // The places in the order they are asked. The track's own place comes first and is replaced for every race.
    void add_source(Finder finder) { sources_.push_back(std::move(finder)); }
    void set_track_source(Finder finder);

    // "sx_3001.wav"
    static std::string file_name(int sound);
    // The decoded sound, nullptr if no place has it or it cannot be played (what is not found stays silent).
    std::shared_ptr<const Pcm> get(int sound);

    std::size_t cached() const { return cache_.size(); }

private:
    std::vector<Finder> sources_;
    Finder track_;
    std::map<int, std::shared_ptr<const Pcm>> cache_;
};

}  // namespace funk::audio
