#include "platform/audio_device.h"

#include "audio/mixer.h"
#include "core/background.h"

namespace funk {

bool AudioDevice::open(Fill fill) {
    if (wave_) return true;
    if (background_mode()) {  // unattended runs make no sound
        error_ = "background mode";
        return false;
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

void AudioDevice::close() {
    if (!wave_) return;
    stop_ = true;
    if (done_) SetEvent(done_);
    if (thread_.joinable()) thread_.join();
    waveOutReset(wave_);
    for (WAVEHDR& header : headers_) waveOutUnprepareHeader(wave_, &header, sizeof(WAVEHDR));
    waveOutClose(wave_);
    wave_ = nullptr;
    CloseHandle(done_);
    done_ = nullptr;
}

}  // namespace funk
