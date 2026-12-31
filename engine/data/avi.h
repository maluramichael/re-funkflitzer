#pragma once
// The intro film (Intro.avi): a RIFF AVI with Cinepak video (`cvid`) and 16-bit PCM sound. Written from the format
// descriptions of both, not from the Video for Windows codec, so it runs on any platform. open() reads the headers
// and the sound and lists the video chunks; the pictures are decoded one after the other because a Cinepak frame
// builds on the one before it.
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "data/blob.h"
#include "gfx/image.h"

namespace funk {

class AviFilm {
public:
    AviFilm();
    ~AviFilm();
    AviFilm(AviFilm&&) noexcept;
    AviFilm& operator=(AviFilm&&) noexcept;

    // The film keeps pointing into `avi`: the bytes must outlive it. False with a reason in `error` for a file that
    // is not an AVI, that is cut short, or whose video is not Cinepak.
    bool open(Blob avi, std::string& error);
    // The same, the film owns the bytes.
    bool open(std::vector<std::uint8_t> avi, std::string& error);
    // Reads the file and opens it.
    bool load(const std::string& path, std::string& error);

    int width() const { return width_; }
    int height() const { return height_; }
    double fps() const { return fps_; }
    int frame_count() const { return static_cast<int>(frames_.size()); }
    // The next frame to be decoded, 0 to frame_count().
    int position() const { return position_; }

    // Decodes the next picture. False at the end of the film (error() empty) or when the frame is damaged (error()
    // says why, the film stays at that frame).
    bool next_frame(Image& out);
    const std::string& error() const { return error_; }
    // Back to the first frame (the decoder starts empty again).
    void rewind();

    // The whole sound, interleaved samples. Empty for a film without sound.
    const std::vector<std::int16_t>& audio() const { return audio_; }
    int audio_rate() const { return audio_rate_; }
    int audio_channels() const { return audio_channels_; }

private:
    class Cinepak;  // the decoder, in avi.cpp

    bool parse(std::string& error);
    bool read_video_format(std::size_t format, std::uint32_t format_size, std::string& error);
    bool read_audio_format(std::size_t format, std::uint32_t format_size, std::string& error);

    std::vector<std::uint8_t> owned_;
    Blob bytes_;
    int width_ = 0;
    int height_ = 0;
    double fps_ = 0;
    std::vector<std::pair<std::size_t, std::uint32_t>> frames_;  // offset and size of each video chunk
    int position_ = 0;
    std::string error_;
    std::vector<std::int16_t> audio_;
    int audio_rate_ = 0;
    int audio_channels_ = 0;
    std::unique_ptr<Cinepak> decoder_;
    std::uint32_t palette_[256] = {};  // for 8-bit films
    int bit_count_ = 24;
};

}  // namespace funk
