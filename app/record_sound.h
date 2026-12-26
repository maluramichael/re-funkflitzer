#pragma once
// The sound of a video: the effects of the game mixed without a device, a picture's worth of samples at a time. The
// music is off unless asked for: the videos get published, and music files are not ours to publish.
#include <cstdint>
#include <string>
#include <vector>

#include "audio/sound_system.h"
#include "re/video_recorder.h"

namespace funk {

inline audio::Volumes recording_volumes(bool music) {
    audio::Volumes volumes;  // the defaults of the game, not the settings of whoever records
    volumes.music = music ? 70 : 0;
    return volumes;
}

// The sound of the next picture: samples_due() stereo pairs of whatever plays now.
inline std::vector<std::int16_t> sound_of_picture(const re::VideoRecorder& recorder, audio::SoundSystem& sound) {
    std::vector<std::int16_t> pairs(recorder.samples_due() * 2);
    sound.set_output_gain(0.5f);  // a race has effects at full volume, their sum clips at 1
    sound.mix(pairs.data(), recorder.samples_due());
    return pairs;
}

}  // namespace funk
