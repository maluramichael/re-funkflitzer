#pragma once
// What the game asks of its sound: the calls of src/shell/soundfx.cpp (StartSound, StartSoundAt, UpdateSound,
// StopSound, StopAllSounds), of the animation frames (PlayDeviceSound, StopDeviceSound in src/chaos/graph/tbanim.cpp)
// and of src/sim/soundsystem.cpp (PlayMusicTrack, StopMusicTrack). The simulation and the menus only append such
// commands to a list; a SoundPlayer plays them. Appending changes no state of the game.
#include <cstdint>
#include <functional>
#include <vector>

namespace funk::audio {

struct SoundCommand {
    enum class Kind : std::uint8_t {
        start,        // StartSound (0x40cc80): an announcer line is queued, any other sound plays at once
        update,       // UpdateSound (0x40cba0): starts the sound when it is idle, else only sets its volume
        stop,         // StopSound (0x40ca90)
        device_play,  // PlayDeviceSound (0x440a20) with the volume of the device: the sounds of animation frames
        device_stop,  // StopDeviceSound (0x440a60)
        stop_all,     // StopAllSounds (0x40c9d0): every sound and the queue of the announcer
        music,        // PlayMusicTrack (0x40c8c0): `sound` is the track, 0 stops the music (StopMusicTrack)
        music_after,  // the results page: the track `sound` starts when the sound `priority` is over (OnRaceResults)
        race_music,   // StartTrackMusic (0x0040c910): the music of the track given to SoundSystem::begin_race
    };

    Kind kind = Kind::start;
    int sound = 0;  // the number of the sound (sx_<number>.wav), or the music track
    // SoundParams (src/sim/sounds.h): without them a sound plays once at the volume of its kind
    bool has_params = false;
    bool loop = false;  // SoundParams::m_loop
    int volume = 100;   // SoundParams::m_volume, percent
    // device_play: the priority and the flags of the call (bit 1 = only when no channel is lower, 2 = loop, 4 = not
    // when the sound already plays)
    int priority = 0;
    int flags = 0;
};

using SoundCommands = std::vector<SoundCommand>;

// The list a simulation or a menu appends to. Switched off it records nothing and asks for nothing, so a headless run,
// a test or the comparison with a recording pays nothing and the state of the game is the same either way.
class SoundLog {
public:
    // GetLoudness (0x00412bc0): how loud a sound at a place in the world is heard in the view, 0 = not at all, 100 = in
    // the middle of it. Without a view everything is heard in full.
    using Loudness = std::function<int(float x, float y, float z)>;

    bool enabled = false;
    Loudness loudness;
    // IsSoundStarted (0x0040cdc0): the announcer has said everything, asked of who plays the commands. Without a
    // player it always has.
    std::function<bool()> announcer_done;
    SoundCommands commands;

    // StartSound without parameters
    void start(int sound) {
        if (sound) add(SoundCommand::Kind::start, sound);
    }
    // StartSound with SoundParams {loop, volume}
    void start(int sound, bool loop, int volume) {
        if (!sound) return;
        SoundCommand& c = add(SoundCommand::Kind::start, sound);
        c.has_params = true;
        c.loop = loop;
        c.volume = volume;
    }
    // StartSoundAt (0x0040cca0): nothing outside of the view, quieter towards its edge. `volume` -1 = no parameters.
    void start_at(int sound, float x, float y, float z, bool loop = false, int volume = -1) {
        if (!enabled || !sound) return;
        const int heard = loudness ? loudness(x, y, z) : 100;
        if (heard <= 0) return;
        if (heard < 100) {
            start(sound, loop, (volume < 0 ? 100 : volume) * heard / 100);
        } else if (volume < 0) {
            start(sound);
        } else {
            start(sound, loop, volume);
        }
    }
    // PlayDeviceSound / StopDeviceSound of an animation frame
    void device_play(int sound, int priority, int flags) {
        SoundCommand& c = add(SoundCommand::Kind::device_play, sound);
        c.priority = priority;
        c.flags = flags;
    }
    void device_stop(int sound) { add(SoundCommand::Kind::device_stop, sound); }
    // PlayMusicTrack(track), 0 = StopMusicTrack; the menus ask for it, the simulation never does
    void music(int track) { add(SoundCommand::Kind::music, track); }
    void race_music() { add(SoundCommand::Kind::race_music, 0); }
    void music_after(int track, int sound) { add(SoundCommand::Kind::music_after, track).priority = sound; }
    // UpdateSound with SoundParams {loop, volume}
    void update(int sound, bool loop, int volume) {
        SoundCommand& c = add(SoundCommand::Kind::update, sound);
        c.has_params = true;
        c.loop = loop;
        c.volume = volume;
    }
    // ScaleVolume (0x0041b020): a volume by the place in the view
    int scale(float x, float y, float z, int volume) const {
        if (!enabled) return volume;
        // a track script can hold any volume
        const std::int64_t percent = loudness ? loudness(x, y, z) : 100;
        return static_cast<int>(percent * volume / 100);
    }
    void stop(int sound) { add(SoundCommand::Kind::stop, sound); }
    void stop_all() { add(SoundCommand::Kind::stop_all, 0); }

    // The commands since the last call, in order.
    SoundCommands take() {
        SoundCommands out;
        out.swap(commands);
        return out;
    }

private:
    SoundCommand scratch_;  // what the calls write into while the log is off
    SoundCommand& add(SoundCommand::Kind kind, int sound) {
        if (!enabled) return scratch_;
        commands.emplace_back();
        commands.back().kind = kind;
        commands.back().sound = sound;
        return commands.back();
    }
};

}  // namespace funk::audio
