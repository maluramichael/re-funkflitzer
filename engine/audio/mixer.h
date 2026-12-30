#pragma once
// The software mixer: voices of decoded sounds and one music stream into 44100 Hz stereo 16 bit. It needs no sound
// device; `mix` is a plain function of its state, so a test or a video recording can render sound without hardware.
// The channels and the volume steps follow the DirectSound device of the original (TBSoundDeviceDirect,
// src/chaos/sound/direct.cpp).
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "data/wave.h"

namespace funk::audio {

constexpr int kMixRate = 44100;
constexpr int kChannelCount = 16;  // CHANNEL_COUNT: sounds playing at the same time

// A decoded sound: 16 bit samples, mono or stereo, at the rate of the file.
struct Pcm {
    int channels = 1;
    int rate = 22050;
    std::vector<std::int16_t> samples;  // channels interleaved

    std::size_t frames() const { return channels > 0 ? samples.size() / static_cast<std::size_t>(channels) : 0; }
};

// 8 bit unsigned samples become 16 bit signed; only mono and stereo are played. false with the reason in `error`.
bool pcm_from_wave(const Wave& wave, Pcm& out, std::string& error);

// g_attenuation (0x00469234): the decibels a volume of `percent` is below the full level, 0 to 65. The original asks
// DirectSound for that much attenuation and does not start a sound that is more than 60 dB down.
int attenuation_db(int percent);
bool audible(int percent);
// The amplitude factor of a volume in percent through that table.
float volume_gain(int percent);

// The music: samples the mixer pulls. A source that ends returns fewer frames than asked and is then rewound by the
// mixer (UpdateMusic starts a track again when it is over).
class MusicSource {
public:
    virtual ~MusicSource() = default;
    virtual int rate() const = 0;  // of the frames it returns
    // Up to `frames` stereo frames; fewer only at the end of the track.
    virtual std::size_t read(std::int16_t* stereo, std::size_t frames) = 0;
    virtual void rewind() = 0;
};

class Mixer {
public:
    // TBSoundDeviceDirect::Play (0x0040e1a0): starts `pcm` on a free channel. All busy: the channel with the lowest
    // priority that is not above `priority` is taken over, with flag 1 only one that is strictly lower. `flags`: 1 =
    // do not take over at equal priority, 2 = loop, 4 = not when the sound plays already. `percent` is the volume after
    // the device; `frequency` 0 plays at the rate of the sound (the game never sets one). Returns the channel or -1.
    int play(const std::shared_ptr<const Pcm>& pcm, int sound, int flags, int priority, int percent, int frequency = 0);
    bool playing(int sound) const;
    // Whether any sound of the numbers first..last plays (IsDeviceSoundPlaying of the device's own number).
    bool playing_between(int first, int last) const;
    // Stops every channel of the sound; true if there was one.
    bool stop(int sound);
    void stop_all();
    // SetVolume of the device on the sound's channels; true if one plays.
    bool set_volume(int sound, int percent);

    void set_music(std::unique_ptr<MusicSource> source);  // empty = none
    void set_music_percent(int percent) { music_percent_ = percent; }
    bool has_music() const { return music_ != nullptr; }

    // Scales the whole mix before it is cut to 16 bit: many effects at full volume are louder than that.
    void set_output_gain(float gain) { output_gain_ = gain; }
    // master_volume of funkflitzer.ini, on top of the output gain.
    void set_master_percent(int percent) { master_gain_ = static_cast<float>(percent) / 100.0f; }

    // Writes `frames` stereo frames of everything that plays into `out` and moves the clock on.
    void mix(std::int16_t* out, std::size_t frames);

    // Frames mixed so far: the clock of the sound, 44100 a second.
    std::uint64_t clock() const { return clock_; }
    int voices() const;

private:
    struct Voice {
        std::shared_ptr<const Pcm> pcm;
        int sound = 0;
        bool loop = false;
        int priority = 0;
        float gain = 1.0f;
        double position = 0.0;  // in frames of the sound
        double step = 1.0;      // frames of the sound for a frame of the mix
        bool active = false;
    };

    void mix_music(float* acc, std::size_t frames);

    Voice voices_[kChannelCount];
    std::vector<float> accumulator_;
    std::uint64_t clock_ = 0;

    std::unique_ptr<MusicSource> music_;
    int music_percent_ = 100;
    float output_gain_ = 1.0f;
    float master_gain_ = 1.0f;
    std::vector<std::int16_t> music_buffer_;  // source frames not yet used up, stereo
    std::size_t music_have_ = 0;              // frames in the buffer
    double music_position_ = 0.0;             // in frames of the buffer
    bool music_ended_ = false;
};

}  // namespace funk::audio
