#pragma once
// The music. The original plays tracks of the game CD (Redbook, src/chaos/sound/redbook.cpp, PlayMusicTrack in
// src/sim/soundsystem.cpp): track 10 in the menus, 11 for the results, `MusicID % 1000 + 1` of game.ini in a race. The
// engine plays the files `music/track<NN>.ogg` or `.wav` of the game folder instead; a track without a file is silent.
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "audio/mixer.h"

namespace funk::audio {

// "music/track05.ogg" first, then ".wav", under `dir`. NTFS matches the case of the name, on a file system that does
// not, the spellings Track05 and TRACK05 and the folder Music are tried as well. Empty if no file exists.
std::string find_music_file(const std::string& dir, int track,
                            const std::function<bool(const std::string&)>& exists = nullptr);

// A source for the bytes of an Ogg Vorbis or WAV file (PCM 8 or 16 bit, mono or stereo). nullptr with the reason in
// `error` if it is none of them.
std::unique_ptr<MusicSource> open_music(std::vector<std::uint8_t> bytes, const std::string& name, std::string& error);
std::unique_ptr<MusicSource> open_music_file(const std::string& path, std::string& error);

// PlayMusicTrack, StopMusicTrack and the track choice of the menus, a race and the results
class Music {
public:
    Music(Mixer& mixer, std::string game_dir) : mixer_(mixer), game_dir_(std::move(game_dir)) {}

    // g_prefs.m_musicVolume, 0 = no music
    void set_volume(int percent);
    int volume() const { return volume_; }

    // PlayMusicTrack (0x0040c8c0): the same track again goes on; false if there is no file or the volume is 0
    bool play(int track);
    void stop();                             // StopMusicTrack
    bool play_menu() { return play(10); }    // PlayMenuMusic
    bool play_result() { return play(11); }  // PlayResultMusic
    // StartTrackMusic (0x0040c910): the music of the track from game.ini, the menu music if that has no file
    bool play_race(int music_id);

    int track() const { return track_; }  // g_musicTrack
    bool playing() const { return mixer_.has_music(); }
    const std::string& error() const { return error_; }

private:
    Mixer& mixer_;
    std::string game_dir_;
    int volume_ = 70;
    int track_ = 0;
    std::string error_;
};

}  // namespace funk::audio
