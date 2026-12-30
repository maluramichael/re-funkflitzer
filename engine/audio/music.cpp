#include "audio/music.h"
#include "re/ci_path.h"
#include "re/log.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>

#include "data/blob.h"
#include "data/wave.h"

#include "stb_vorbis_api.h"

namespace funk::audio {

namespace {

bool file_exists(const std::string& path) {
    std::FILE* f = std::fopen(re::ci_path(path).c_str(), "rb");
    if (!f) return false;
    std::fclose(f);
    return true;
}

bool read_file(const std::string& path, std::vector<std::uint8_t>& out) {
    std::FILE* f = std::fopen(re::ci_path(path).c_str(), "rb");
    if (!f) return false;
    std::fseek(f, 0, SEEK_END);
    const long size = std::ftell(f);
    std::fseek(f, 0, SEEK_SET);
    if (size < 0) {
        std::fclose(f);
        return false;
    }
    out.resize(static_cast<std::size_t>(size));
    const std::size_t got = out.empty() ? 0 : std::fread(out.data(), 1, out.size(), f);
    std::fclose(f);
    return got == out.size();
}

std::string lowercase(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

class OggSource : public MusicSource {
public:
    ~OggSource() override {
        if (vorbis_) stb_vorbis_close(vorbis_);
    }
    bool open(std::vector<std::uint8_t> bytes, std::string& error) {
        bytes_ = std::move(bytes);
        int code = 0;
        vorbis_ = stb_vorbis_open_memory(bytes_.data(), static_cast<int>(bytes_.size()), &code, nullptr);
        if (!vorbis_) {
            error = "not an Ogg Vorbis file (stb_vorbis error " + std::to_string(code) + ")";
            return false;
        }
        const stb_vorbis_info info = stb_vorbis_get_info(vorbis_);
        rate_ = static_cast<int>(info.sample_rate);
        if (rate_ <= 0) error = "Ogg Vorbis file without a sample rate";
        return rate_ > 0;
    }
    int rate() const override { return rate_; }
    std::size_t read(std::int16_t* stereo, std::size_t frames) override {
        std::size_t done = 0;
        while (done < frames) {
            const int got = stb_vorbis_get_samples_short_interleaved(vorbis_, 2, stereo + done * 2,
                                                                     static_cast<int>((frames - done) * 2));
            if (got <= 0) break;
            done += static_cast<std::size_t>(got);
        }
        return done;
    }
    void rewind() override { stb_vorbis_seek_start(vorbis_); }

private:
    std::vector<std::uint8_t> bytes_;
    stb_vorbis* vorbis_ = nullptr;
    int rate_ = 44100;
};

class WavSource : public MusicSource {
public:
    bool open(const std::vector<std::uint8_t>& bytes, std::string& error) {
        Wave wave;
        Blob blob;
        blob.data = bytes.data();
        blob.size = bytes.size();
        Pcm pcm;
        if (!read_wave(blob, wave, error) || !pcm_from_wave(wave, pcm, error)) return false;
        rate_ = pcm.rate;
        frames_ = pcm.frames();
        stereo_.resize(frames_ * 2);
        for (std::size_t i = 0; i < frames_; i++) {
            const std::int16_t left = pcm.samples[i * static_cast<std::size_t>(pcm.channels)];
            stereo_[i * 2] = left;
            stereo_[i * 2 + 1] = pcm.channels == 2 ? pcm.samples[i * 2 + 1] : left;
        }
        if (frames_ == 0) error = "music without samples";
        return frames_ > 0;
    }
    int rate() const override { return rate_; }
    std::size_t read(std::int16_t* stereo, std::size_t frames) override {
        const std::size_t count = std::min(frames, frames_ - at_);
        // .data(), not &stereo_[...]: at the end this points one past the last sample
        std::memcpy(stereo, stereo_.data() + at_ * 2, count * 2 * sizeof(std::int16_t));
        at_ += count;
        return count;
    }
    void rewind() override { at_ = 0; }

private:
    std::vector<std::int16_t> stereo_;
    std::size_t frames_ = 0;
    std::size_t at_ = 0;
    int rate_ = 44100;
};

}  // namespace

std::string find_music_file(const std::string& dir, int track, const std::function<bool(const std::string&)>& exists) {
    const std::function<bool(const std::string&)> check = exists ? exists : file_exists;
    char number[16];
    std::snprintf(number, sizeof(number), "%02d", track);
    static const char* const folders[] = {"music", "Music", "MUSIC"};
    static const char* const names[] = {"track", "Track", "TRACK"};
    static const char* const kinds[] = {"ogg", "wav"};
    for (const char* kind : kinds) {
        for (const char* folder : folders) {
            for (const char* name : names) {
                for (int upper = 0; upper < 2; upper++) {
                    std::string extension = kind;
                    if (upper) {
                        for (char& c : extension) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
                    }
                    const std::string path = dir + "/" + folder + "/" + name + number + "." + extension;
                    if (check(path)) return path;
                }
            }
        }
    }
    return std::string();
}

std::unique_ptr<MusicSource> open_music(std::vector<std::uint8_t> bytes, const std::string& name, std::string& error) {
    const std::string lower = lowercase(name);
    const bool ogg = lower.size() >= 4 && lower.compare(lower.size() - 4, 4, ".ogg") == 0;
    if (ogg) {
        std::unique_ptr<OggSource> source(new OggSource);
        if (!source->open(std::move(bytes), error)) return nullptr;
        return source;
    }
    std::unique_ptr<WavSource> source(new WavSource);
    if (!source->open(bytes, error)) return nullptr;
    return source;
}

std::unique_ptr<MusicSource> open_music_file(const std::string& path, std::string& error) {
    std::vector<std::uint8_t> bytes;
    if (!read_file(path, bytes)) {
        error = "cannot read " + path;
        return nullptr;
    }
    return open_music(std::move(bytes), path, error);
}

void Music::set_volume(int percent) {
    volume_ = percent < 0 ? 0 : (percent > 100 ? 100 : percent);
    mixer_.set_music_percent(volume_);
    if (volume_ == 0) mixer_.set_music(nullptr);  // ApplyMusicVolume stops the disc at volume 0
}

void Music::stop() {
    mixer_.set_music(nullptr);
    track_ = 0;
}

bool Music::play(int track) {
    if (track_ == track && mixer_.has_music()) return true;
    stop();
    track_ = track;
    if (volume_ == 0) return false;
    const std::string path = find_music_file(game_dir_, track);
    if (path.empty()) {
        re::log_line("music: track %02d not found, left out", track);  // not every edition has the tracks as files
        return false;
    }
    std::unique_ptr<MusicSource> source = open_music_file(path, error_);
    if (!source) return false;
    mixer_.set_music_percent(volume_);
    mixer_.set_music(std::move(source));
    return true;
}

bool Music::play_race(int music_id) {
    if (play(music_id % 1000 + 1)) return true;
    return play_menu();
}

}  // namespace funk::audio
