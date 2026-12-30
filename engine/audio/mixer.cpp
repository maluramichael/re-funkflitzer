#include "audio/mixer.h"

#include <algorithm>
#include <cmath>

namespace funk::audio {

namespace {

// GLOBAL: g_attenuation 0x00469234, indexed by 100 - percent (the entry 56 between 51 and 53 is in the original)
constexpr signed char kAttenuation[101] = {
    0,  0,  0,  0,  0,  0,  1,  1,  1,  1,  1,  2,  2,  2,  2,  3,  3,  3,  3,  4,  4,  5,  5,  5,  6,  6,
    7,  7,  7,  8,  8,  9,  9,  10, 10, 11, 11, 12, 13, 13, 14, 14, 15, 15, 16, 17, 17, 18, 19, 19, 20, 21,
    21, 22, 23, 24, 24, 25, 26, 27, 27, 28, 29, 30, 31, 31, 32, 33, 34, 35, 36, 36, 37, 38, 39, 40, 41, 42,
    43, 44, 45, 46, 47, 48, 49, 50, 51, 56, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65};

constexpr std::size_t kMusicChunk = 4096;

int clamp_percent(int percent) {
    return percent < 0 ? 0 : (percent > 100 ? 100 : percent);
}

}  // namespace

bool pcm_from_wave(const Wave& wave, Pcm& out, std::string& error) {
    if (wave.channels < 1 || wave.channels > 2) {
        error = "only mono and stereo sounds are played";
        return false;
    }
    if (wave.bits != 8 && wave.bits != 16) {
        error = "only 8 and 16 bit sounds are played";
        return false;
    }
    if (wave.rate < 1000 || wave.rate > 192000) {
        error = "sample rate " + std::to_string(wave.rate) + " is not played";
        return false;
    }
    out.channels = wave.channels;
    out.rate = static_cast<int>(wave.rate);
    const std::size_t bytes = wave.bits / 8;
    const std::size_t count = wave.data.size() / bytes;
    out.samples.resize(count - count % static_cast<std::size_t>(wave.channels));
    for (std::size_t i = 0; i < out.samples.size(); i++) {
        if (bytes == 1) {
            out.samples[i] = static_cast<std::int16_t>((static_cast<int>(wave.data[i]) - 128) * 256);
        } else {
            out.samples[i] = static_cast<std::int16_t>(wave.data[i * 2] | (wave.data[i * 2 + 1] << 8));
        }
    }
    return true;
}

int attenuation_db(int percent) {
    return kAttenuation[100 - clamp_percent(percent)];
}

bool audible(int percent) {
    return attenuation_db(percent) <= 60;
}

float volume_gain(int percent) {
    return static_cast<float>(std::pow(10.0, -attenuation_db(percent) / 20.0));
}

int Mixer::play(const std::shared_ptr<const Pcm>& pcm, int sound, int flags, int priority, int percent, int frequency) {
    if (!pcm || pcm->frames() == 0 || !audible(percent)) return -1;
    if ((flags & 4) && playing(sound)) return -1;
    int channel = -1;
    int weakest = -1;
    int lowest = priority;
    for (int i = 0; i < kChannelCount; i++) {
        if (!voices_[i].active) {
            channel = i;
            break;
        }
        if (voices_[i].priority <= lowest) {
            weakest = i;
            lowest = voices_[i].priority;
        }
    }
    if (channel < 0) {
        if (weakest < 0) return -1;
        if (lowest >= priority && (flags & 1)) return -1;
        channel = weakest;
    }
    Voice& v = voices_[channel];
    v.pcm = pcm;
    v.sound = sound;
    v.loop = (flags & 2) != 0;
    v.priority = priority;
    v.gain = volume_gain(percent);
    v.position = 0.0;
    const double rate = frequency > 0 ? std::min(std::max(frequency, 100), 100000) : pcm->rate;
    v.step = rate / kMixRate;
    v.active = true;
    return channel;
}

bool Mixer::playing(int sound) const {
    for (const Voice& v : voices_) {
        if (v.active && v.sound == sound) return true;
    }
    return false;
}

bool Mixer::playing_between(int first, int last) const {
    for (const Voice& v : voices_) {
        if (v.active && v.sound >= first && v.sound <= last) return true;
    }
    return false;
}

bool Mixer::stop(int sound) {
    bool found = false;
    for (Voice& v : voices_) {
        if (v.active && v.sound == sound) {
            v.active = false;
            v.pcm.reset();
            found = true;
        }
    }
    return found;
}

void Mixer::stop_all() {
    for (Voice& v : voices_) {
        v.active = false;
        v.pcm.reset();
    }
}

bool Mixer::set_volume(int sound, int percent) {
    bool found = false;
    for (Voice& v : voices_) {
        if (v.active && v.sound == sound) {
            v.gain = volume_gain(percent);
            found = true;
        }
    }
    return found;
}

int Mixer::voices() const {
    int count = 0;
    for (const Voice& v : voices_) count += v.active ? 1 : 0;
    return count;
}

void Mixer::set_music(std::unique_ptr<MusicSource> source) {
    music_ = std::move(source);
    music_buffer_.clear();
    music_have_ = 0;
    music_position_ = 0.0;
    music_ended_ = false;
}

// The music source at its own rate to 44100 Hz by linear interpolation. A track that ends starts again with the next
// frame, without a gap (UpdateMusic plays the track again as soon as the disc reports the end).
void Mixer::mix_music(float* acc, std::size_t frames) {
    if (!music_ || music_percent_ <= 0 || music_ended_) return;
    const double step = static_cast<double>(music_->rate()) / kMixRate;
    const float gain = static_cast<float>(music_percent_) / 100.0f;
    for (std::size_t at = 0; at < frames; at++) {
        std::size_t first = static_cast<std::size_t>(music_position_);
        if (first + 1 >= music_have_) {
            // keep what is not used up and read on; the end of the track goes over into its start
            const std::size_t keep = std::min(first, music_have_);
            music_buffer_.erase(music_buffer_.begin(), music_buffer_.begin() + static_cast<std::ptrdiff_t>(keep * 2));
            music_have_ -= keep;
            music_position_ -= static_cast<double>(keep);
            music_buffer_.resize((music_have_ + kMusicChunk) * 2);
            std::size_t got = music_->read(music_buffer_.data() + music_have_ * 2, kMusicChunk);
            if (got < kMusicChunk) {
                music_->rewind();
                got += music_->read(music_buffer_.data() + (music_have_ + got) * 2, kMusicChunk - got);
            }
            music_have_ += got;
            music_buffer_.resize(music_have_ * 2);
            first = static_cast<std::size_t>(music_position_);
            if (first + 1 >= music_have_) {  // an empty track or a single frame
                music_ended_ = true;
                return;
            }
        }
        const float f = static_cast<float>(music_position_ - static_cast<double>(first));
        const std::int16_t* a = &music_buffer_[first * 2];
        const std::int16_t* b = a + 2;
        acc[at * 2] += (static_cast<float>(a[0]) + (static_cast<float>(b[0]) - a[0]) * f) * gain;
        acc[at * 2 + 1] += (static_cast<float>(a[1]) + (static_cast<float>(b[1]) - a[1]) * f) * gain;
        music_position_ += step;
    }
}

void Mixer::mix(std::int16_t* out, std::size_t frames) {
    accumulator_.assign(frames * 2, 0.0f);
    float* acc = accumulator_.data();
    for (Voice& v : voices_) {
        if (!v.active) continue;
        const Pcm& pcm = *v.pcm;
        const std::size_t length = pcm.frames();
        const bool stereo = pcm.channels == 2;
        for (std::size_t i = 0; i < frames; i++) {
            std::size_t first = static_cast<std::size_t>(v.position);
            if (first >= length) {
                if (!v.loop) {
                    v.active = false;
                    v.pcm.reset();
                    break;
                }
                v.position = std::fmod(v.position, static_cast<double>(length));
                first = static_cast<std::size_t>(v.position);
            }
            std::size_t next = first + 1;
            if (next >= length) next = v.loop ? 0 : first;
            const float f = static_cast<float>(v.position - static_cast<double>(first));
            if (stereo) {
                const std::int16_t* a = &pcm.samples[first * 2];
                const std::int16_t* b = &pcm.samples[next * 2];
                acc[i * 2] += (a[0] + (b[0] - a[0]) * f) * v.gain;
                acc[i * 2 + 1] += (a[1] + (b[1] - a[1]) * f) * v.gain;
            } else {
                const float a = pcm.samples[first];
                const float b = pcm.samples[next];
                const float s = (a + (b - a) * f) * v.gain;
                acc[i * 2] += s;
                acc[i * 2 + 1] += s;
            }
            v.position += v.step;
        }
        // a sound that has played to its end is idle at once, not with the next block (IsSoundIdle)
        if (v.active && !v.loop && static_cast<std::size_t>(v.position) >= length) {
            v.active = false;
            v.pcm.reset();
        }
    }
    mix_music(acc, frames);
    const float gain = output_gain_ * master_gain_;
    for (std::size_t i = 0; i < frames * 2; i++) {
        const float v = std::floor(acc[i] * gain + 0.5f);
        out[i] = static_cast<std::int16_t>(v > 32767.0f ? 32767 : (v < -32768.0f ? -32768 : static_cast<int>(v)));
    }
    clock_ += frames;
}

}  // namespace funk::audio
