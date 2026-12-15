#include "audio/effects.h"

namespace funk::audio {

namespace {

int clamp_volume(int volume) {
    return volume >= 100 ? 100 : (volume > 0 ? volume : 0);
}

bool is_announcer(int sound) {
    return sound >= kAnnouncerFirst && sound <= kAnnouncerLast;
}

}  // namespace

int effect_base_volume(const Volumes& volumes, bool racing, int sound) {
    if (racing) {
        if (is_announcer(sound)) return volumes.announcer;
        if (sound >= kEngineFirst && sound <= kEngineLast) return volumes.engine;
        return volumes.sound;
    }
    if (volumes.sound <= 0) return -1;
    if (is_announcer(sound)) return volumes.announcer * 100 / volumes.sound;
    return 100;
}

int effect_volume(const Volumes& volumes, bool racing, int sound, int params_volume) {
    int volume = effect_base_volume(volumes, racing, sound);
    if (volume < 0) return -1;
    if (params_volume >= 0) volume = clamp_volume(params_volume * volume / 100);
    if (sound >= kMusicFirst && sound <= kMusicLast) volume = volumes.music;
    return volume;
}

// PlayEffect (0x0040caa0) and the device's Play behind it: priority 0, flags 5 (7 for a loop)
void SoundPlayer::play_effect(int sound, bool has_params, bool loop, int volume) {
    if (sound == 0) return;
    const int percent = effect_volume(volumes_, racing_, sound, has_params ? volume : -1);
    if (percent < 0) return;
    const std::shared_ptr<const Pcm> pcm = source_ ? source_(sound) : nullptr;
    if (!pcm) return;
    const int flags = has_params && loop ? 7 : 5;
    mixer_.play(pcm, sound, flags, 0, percent * device_volume() / 100);
}

// QueueAnnouncement (0x0040cdf0), always without a pause
void SoundPlayer::queue_announcement(int sound) {
    for (int i = 0; i < waiting_; i++) {
        if (queue_[i] == sound) return;
    }
    if (sound && !idle(sound)) return;
    if (waiting_ >= 4) {  // the oldest one makes room
        for (int i = 0; i < waiting_ - 1; i++) queue_[i] = queue_[i + 1];
        waiting_--;
    }
    queue_[waiting_++] = sound;
    tick();
}

void SoundPlayer::tick() {
    if (waiting_ == 0) return;
    if (!idle(announcing_)) return;
    announcing_ = queue_[0];
    for (int i = 0; i < waiting_ - 1; i++) queue_[i] = queue_[i + 1];
    waiting_--;
    play_effect(announcing_, true, false, 100);  // g_singleSound
}

bool SoundPlayer::announcer_done() const {
    return idle(announcing_) && waiting_ == 0;
}

// StartSound (0x0040cc80) and StartSoundAt (0x0040cca0)
void SoundPlayer::start_sound(int sound, const SoundCommand& command) {
    bool has_params = command.has_params;
    int volume = command.volume;
    if (command.positional) {
        const int loudness = loudness_ ? loudness_(command.x, command.y, command.z) : 100;
        if (loudness <= 0) return;
        if (loudness < 100) {
            volume = (has_params ? command.volume : 100) * loudness / 100;
            has_params = true;
        }
    }
    if (is_announcer(sound)) {
        queue_announcement(sound);
        return;
    }
    play_effect(sound, has_params, command.loop, volume);
}

void SoundPlayer::apply(const SoundCommand& command) {
    switch (command.kind) {
        case SoundCommand::Kind::start:
            start_sound(command.sound, command);
            break;
        case SoundCommand::Kind::update:
            // UpdateSound (0x0040cba0): a sound that is not playing starts, one that plays only changes its volume
            if (idle(command.sound)) {
                start_sound(command.sound, command);
            } else {
                int volume = 100;
                if (racing_) {
                    volume = effect_base_volume(volumes_, true, command.sound);
                } else if (is_announcer(command.sound) && volumes_.sound > 0) {
                    volume = volumes_.announcer * 100 / volumes_.sound;
                }
                mixer_.set_volume(command.sound, clamp_volume(command.volume * volume / 100) * device_volume() / 100);
            }
            break;
        case SoundCommand::Kind::stop:
            mixer_.stop(command.sound);
            break;
        case SoundCommand::Kind::stop_all:
            mixer_.stop_all();
            waiting_ = 0;
            announcing_ = 0;
            break;
        case SoundCommand::Kind::device_play: {
            // PlayDeviceSound with the volume -1: the volume of the device
            const std::shared_ptr<const Pcm> pcm = source_ ? source_(command.sound) : nullptr;
            if (pcm) mixer_.play(pcm, command.sound, command.flags, command.priority, device_volume());
            break;
        }
        case SoundCommand::Kind::device_stop:
            mixer_.stop(command.sound);
            break;
        case SoundCommand::Kind::music:
            break;  // the music is the player's own business (audio/music.h)
    }
}

}  // namespace funk::audio
