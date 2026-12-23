#pragma once
// The sound device: waveOut (winmm, present on Windows XP), fed by a thread that pulls 44100 Hz stereo 16 bit from a
// function. Without a device (none installed) `open` fails and nothing plays. In background mode no device is opened:
// the thread pulls at the pace of the clock and throws the samples away, so the mix runs on as if it were heard.
#include <windows.h>
#include <mmsystem.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <thread>

namespace funk {

class AudioDevice {
public:
    using Fill = std::function<void(std::int16_t* stereo, std::size_t frames)>;

    AudioDevice() = default;
    ~AudioDevice() { close(); }
    AudioDevice(const AudioDevice&) = delete;
    AudioDevice& operator=(const AudioDevice&) = delete;

    // Opens the default device and starts pulling from `fill`; false with the reason in error().
    bool open(Fill fill);
    void close();
    bool is_open() const { return thread_.joinable(); }
    const std::string& error() const { return error_; }

private:
    static constexpr int kBuffers = 4;
    static constexpr std::size_t kFrames = 1024;  // 23 ms a buffer

    void run();
    void run_silent();

    HWAVEOUT wave_ = nullptr;
    WAVEHDR headers_[kBuffers]{};
    std::int16_t samples_[kBuffers][kFrames * 2]{};
    HANDLE done_ = nullptr;
    std::thread thread_;
    std::atomic<bool> stop_{false};
    Fill fill_;
    std::string error_;
};

}  // namespace funk
