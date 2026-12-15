#include "audio/sound_bank.h"

#include <cstdio>

#include "data/wave.h"

namespace funk::audio {

void SoundBank::set_track_source(Finder finder) {
    track_ = std::move(finder);
    cache_.clear();  // the numbers from 3500 on mean something else on every track
}

std::string SoundBank::file_name(int sound) {
    char name[24];
    std::snprintf(name, sizeof(name), "sx_%04d.wav", sound);
    return name;
}

std::shared_ptr<const Pcm> SoundBank::get(int sound) {
    const auto found = cache_.find(sound);
    if (found != cache_.end()) return found->second;

    const std::string name = file_name(sound);
    std::shared_ptr<const Pcm> result;
    Blob bytes;
    if (track_) bytes = track_(name);
    for (std::size_t i = 0; !bytes && i < sources_.size(); i++) bytes = sources_[i](name);
    if (bytes) {
        Wave wave;
        Pcm pcm;
        std::string error;
        if (read_wave(bytes, wave, error) && pcm_from_wave(wave, pcm, error)) {
            result = std::make_shared<const Pcm>(std::move(pcm));
        }
    }
    cache_[sound] = result;
    return result;
}

}  // namespace funk::audio
