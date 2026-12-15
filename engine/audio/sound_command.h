#pragma once
// What the game asks of its sound: the calls of src/shell/soundfx.cpp (StartSound, StartSoundAt, UpdateSound,
// StopSound, StopAllSounds), of the animation frames (PlayDeviceSound, StopDeviceSound in src/chaos/graph/tbanim.cpp)
// and of src/sim/soundsystem.cpp (PlayMusicTrack, StopMusicTrack). The simulation and the menus only append such
// commands to a list; a SoundPlayer plays them. Appending changes no state of the game.
#include <cstdint>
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
    // StartSoundAt: the place in the world; the player turns it into a volume with the view (GetLoudness, 0x00412bc0)
    bool positional = false;
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

using SoundCommands = std::vector<SoundCommand>;

// The list a simulation or a menu appends to. Switched off it records nothing, so a headless run, a test or the
// comparison with a recording pays nothing and the state of the game is the same either way.
class SoundLog {
public:
    bool enabled = false;
    SoundCommands commands;

    void start(int sound) { add(SoundCommand::Kind::start, sound); }
    // StartSound with SoundParams {loop, volume}
    void start(int sound, bool loop, int volume) {
        SoundCommand& c = add(SoundCommand::Kind::start, sound);
        c.has_params = true;
        c.loop = loop;
        c.volume = volume;
    }
    void start_at(int sound, float x, float y, float z) {
        SoundCommand& c = add(SoundCommand::Kind::start, sound);
        c.positional = true;
        c.x = x;
        c.y = y;
        c.z = z;
    }
    // UpdateSound with SoundParams {loop, volume}
    void update(int sound, bool loop, int volume) {
        SoundCommand& c = add(SoundCommand::Kind::update, sound);
        c.has_params = true;
        c.loop = loop;
        c.volume = volume;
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
