#include "platform/audio_device.h"

#include "audio/mixer.h"
#include "core/background.h"

namespace funk {

bool AudioDevice::open(Fill fill) {
    if (is_open()) return true;
    if (background_mode()) {  // unattended runs make no sound
        fill_ = std::move(fill);
        stop_ = false;
        thread_ = std::thread([this] { run_silent(); });
        return true;
    }
    WAVEFORMATEX format{};
    format.wFormatTag = WAVE_FORMAT_PCM;
    format.nChannels = 2;
    format.nSamplesPerSec = audio::kMixRate;
    format.wBitsPerSample = 16;
    format.nBlockAlign = 4;
    format.nAvgBytesPerSec = format.nSamplesPerSec * format.nBlockAlign;
    done_ = CreateEventA(nullptr, FALSE, FALSE, nullptr);
    if (waveOutOpen(&wave_, WAVE_MAPPER, &format, reinterpret_cast<DWORD_PTR>(done_), 0, CALLBACK_EVENT) !=
        MMSYSERR_NOERROR) {
        error_ = "no sound device";
        wave_ = nullptr;
        CloseHandle(done_);
        done_ = nullptr;
        return false;
    }
    fill_ = std::move(fill);
    stop_ = false;
    for (int i = 0; i < kBuffers; i++) {
        headers_[i] = WAVEHDR{};
        headers_[i].lpData = reinterpret_cast<LPSTR>(samples_[i]);
        headers_[i].dwBufferLength = static_cast<DWORD>(sizeof(samples_[i]));
        waveOutPrepareHeader(wave_, &headers_[i], sizeof(WAVEHDR));
        fill_(samples_[i], kFrames);
        waveOutWrite(wave_, &headers_[i], sizeof(WAVEHDR));
    }
    thread_ = std::thread([this] { run(); });
    return true;
}

// refills each buffer the device is through with, in order
void AudioDevice::run() {
    int next = 0;
    while (!stop_) {
        WaitForSingleObject(done_, 50);
        while (!stop_ && (headers_[next].dwFlags & WHDR_DONE)) {
            fill_(samples_[next], kFrames);
            waveOutWrite(wave_, &headers_[next], sizeof(WAVEHDR));
            next = (next + 1) % kBuffers;
        }
    }
}

// pulls whole buffers as fast as a device would, into one that nobody hears
void AudioDevice::run_silent() {
    const DWORD start = GetTickCount();
    std::uint64_t done = 0;
    while (!stop_) {
        const std::uint64_t due = std::uint64_t{GetTickCount() - start} * audio::kMixRate / 1000;
        if (due > done + audio::kMixRate) done = due - audio::kMixRate;  // after a stall at most one second
        for (; done + kFrames <= due && !stop_; done += kFrames) fill_(samples_[0], kFrames);
        Sleep(10);
    }
}

void AudioDevice::close() {
    if (!is_open()) return;
    stop_ = true;
    if (done_) SetEvent(done_);
    thread_.join();
    if (!wave_) return;  // background mode
    waveOutReset(wave_);
    for (WAVEHDR& header : headers_) waveOutUnprepareHeader(wave_, &header, sizeof(WAVEHDR));
    waveOutClose(wave_);
    wave_ = nullptr;
    CloseHandle(done_);
    done_ = nullptr;
}

}  // namespace funk
