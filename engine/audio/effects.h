#pragma once
// What the original does with a sound call (src/shell/soundfx.cpp): the volume of each kind of sound, the queue of the
// announcer, UpdateSound that either starts or only sets the volume, StartSoundAt that scales the volume by the place
// in the view. The SoundPlayer takes the commands the simulation and the menus have written and plays them on a Mixer.
#include <cstdint>
#include <functional>
#include <memory>

#include "audio/mixer.h"
#include "audio/sound_command.h"

namespace funk::audio {

// g_prefs.m_soundVolume, m_engineVolume, m_announcerVolume and m_musicVolume, 0 to 100
struct Volumes {
    int sound = 100;
    int engine = 100;
    int announcer = 100;
    int music = 70;
};

constexpr int kAnnouncerFirst = 3200;  // the voice lines
constexpr int kAnnouncerLast = 3328;
constexpr int kEngineFirst = 3033;  // the engine sounds
constexpr int kEngineLast = 3038;
constexpr int kMusicFirst = 3051;
constexpr int kMusicLast = 3058;

// The volume PlayEffect (0x0040caa0) gives a sound before the parameters of the call: in a race the volume of its kind,
// outside of one 100, for the announcer its share of the effects volume. -1 = the sound is not played (outside a
// race with the effects at 0).
int effect_base_volume(const Volumes& volumes, bool racing, int sound);

// The volume in percent PlayEffect passes to the device for a sound with the parameters `volume` (-1 = none).
int effect_volume(const Volumes& volumes, bool racing, int sound, int params_volume);

class SoundPlayer {
public:
    using Loudness = std::function<int(float x, float y, float z)>;  // GetLoudness: 0 = outside the view, 100 = full
    using Source = std::function<std::shared_ptr<const Pcm>(int sound)>;

    SoundPlayer(Mixer& mixer, Source source) : mixer_(mixer), source_(std::move(source)) {}

    void set_volumes(const Volumes& volumes) { volumes_ = volumes; }
    const Volumes& volumes() const { return volumes_; }
    // Race::IsRunning: in a race the effects play at full device volume, outside of one at the volume of the settings
    void set_racing(bool racing) { racing_ = racing; }
    bool racing() const { return racing_; }
    void set_loudness(Loudness loudness) { loudness_ = std::move(loudness); }

    void apply(const SoundCommand& command);
    // UpdateAnnouncements (0x0040ce80): the next voice line starts when the one before is over
    void tick();

    // IsSoundStarted (0x0040cdc0): the announcer has said everything
    bool announcer_done() const;
    // IsSoundIdle (0x0040ca70)
    bool idle(int sound) const { return sound == 0 || !mixer_.playing(sound); }
    int announcements_waiting() const { return waiting_; }

private:
    void start_sound(int sound, const SoundCommand& command);
    void play_effect(int sound, bool has_params, bool loop, int volume);
    void queue_announcement(int sound);
    int device_volume() const { return racing_ ? 100 : volumes_.sound; }

    Mixer& mixer_;
    Source source_;
    Volumes volumes_;
    bool racing_ = false;
    Loudness loudness_;

    int queue_[4]{};      // g_announcements
    int waiting_ = 0;     // g_announcementCount
    int announcing_ = 0;  // g_announcement
};

}  // namespace funk::audio
