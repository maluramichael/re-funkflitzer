#pragma once
// Everything the game needs for sound in one object: the mixer, the places the sounds come from (the archive of the
// track, main.rbx, RCRacers.tbv), the player of the sound commands and the music. A sound device or a video recording
// pulls the mixed sound with `mix`; the commands come in with `apply`. The calls are guarded by a mutex, the device
// pulls from its own thread.
#include <memory>
#include <mutex>
#include <string>

#include "audio/effects.h"
#include "audio/mixer.h"
#include "audio/music.h"
#include "audio/sound_bank.h"
#include "core/settings.h"
#include "data/resblock.h"
#include "data/volume.h"

namespace funk::audio {

class SoundSystem {
public:
    // `volumes.music` 0 = no music at all, whatever is asked for (a recording that is published has none).
    SoundSystem(const std::string& game_dir, const Volumes& volumes);
    ~SoundSystem();
    SoundSystem(const SoundSystem&) = delete;
    SoundSystem& operator=(const SoundSystem&) = delete;

    void apply(const SoundCommands& commands);
    // The sliders of the option page changed: the next sounds and the music play at these volumes.
    void set_volumes(const Volumes& volumes);
    // The F10 menu over a race: silence, and everything goes on from where it was.
    void set_paused(bool paused);
    // Mixer::set_output_gain
    void set_output_gain(float gain);
    // UpdateAnnouncements, then the next `frames` of the mix
    void mix(std::int16_t* out, std::size_t frames);

    // The race of the track starts: its own sounds first, the effects at the volume of a race. `music_id` is MusicID of
    // RCRacers.ini, its music begins with start_race_music or the command race_music.
    void begin_race(const std::string& track, int music_id);
    void start_race_music();
    // CloseRace and StopAllSounds: nothing plays on, the menu music comes back if `menu_music`.
    void end_race(bool menu_music);

    // The sound of a film (the intro) at the volume of the sounds, until it ends or `stop_film`.
    void play_film(const std::shared_ptr<const Pcm>& pcm);
    void stop_film();
    bool film_playing();
    // What reached the mix of the last film: proof that a film is heard, also in a run without a device. Logged when
    // the film stops.
    struct FilmSound {
        double given = 0;  // seconds handed to play_film
        double mixed = 0;  // seconds mixed while it played
        int peak = 0;      // loudest sample of those, 0 to 32768
    };
    FilmSound film_sound();

    void play_menu_music();
    void play_result_music();
    void stop_all();

    // IsSoundStarted: the announcer has said everything
    bool announcer_done();

private:
    void stop_all_sounds();
    void play_race_music();
    void log_film();

    std::mutex mutex_;
    Mixer mixer_;
    SoundBank bank_;
    SoundPlayer player_;
    Music music_;
    ResBlock main_;
    Volume volume_;
    std::unique_ptr<ResBlock> track_;
    struct After {
        int track = 0;
        int sound = 0;
    } after_;
    std::string game_dir_;
    FilmSound film_;
    bool film_open_ = false;  // a film was given and not logged yet
    bool paused_ = false;
    int race_music_id_ = 0;
};

}  // namespace funk::audio

namespace funk {

// The sliders of funkflitzer.ini [sound] as the volumes the sound rules take.
inline audio::Volumes volumes_of(const SoundSettings& s) {
    return {s.sound, s.engine, s.announcer, s.music, s.master};
}

}  // namespace funk
