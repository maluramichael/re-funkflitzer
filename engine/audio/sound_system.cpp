#include "audio/sound_system.h"

#include "re/log.h"

namespace funk::audio {

SoundSystem::SoundSystem(const std::string& game_dir, const Volumes& volumes)
    : player_(mixer_, [this](int sound) { return bank_.get(sound); }), music_(mixer_, game_dir), game_dir_(game_dir) {
    player_.set_volumes(volumes);
    music_.set_volume(volumes.music);
    // the places of the original in their order: the track (set in begin_race), main.rbx, the volume
    if (main_.load(game_dir + "/Data/main.rbx")) {
        bank_.add_source([this](const std::string& name) { return main_.find(name); });
    } else {
        re::log_line("sound: %s", main_.error().c_str());
    }
    if (volume_.load(game_dir + "/RCRacers.tbv")) {
        bank_.add_source([this](const std::string& name) { return volume_.find(name); });
    } else {
        re::log_line("sound: %s", volume_.error().c_str());
    }
}

// StopAllSounds, with the mutex held
void SoundSystem::stop_all_sounds() {
    SoundCommand stop;
    stop.kind = SoundCommand::Kind::stop_all;
    player_.apply(stop);
}

void SoundSystem::set_volumes(const Volumes& volumes) {
    std::lock_guard<std::mutex> lock(mutex_);
    player_.set_volumes(volumes);
    music_.set_volume(volumes.music);
}

void SoundSystem::apply(const SoundCommands& commands) {
    const std::lock_guard<std::mutex> lock(mutex_);
    for (const SoundCommand& c : commands) {
        if (c.kind == SoundCommand::Kind::music) {
            after_ = {};
            if (c.sound > 0) {
                music_.play(c.sound);
            } else {
                music_.stop();
            }
        } else if (c.kind == SoundCommand::Kind::music_after) {
            after_ = {c.sound, c.priority};
        } else {
            player_.apply(c);
        }
    }
}

void SoundSystem::mix(std::int16_t* out, std::size_t frames) {
    const std::lock_guard<std::mutex> lock(mutex_);
    player_.tick();
    // OnRaceResults: the music of the results comes when the sound of the result is through
    if (after_.track && player_.idle(after_.sound)) {
        music_.play(after_.track);
        after_ = {};
    }
    mixer_.mix(out, frames);
}

void SoundSystem::begin_race(const std::string& track, int music_id) {
    const std::lock_guard<std::mutex> lock(mutex_);
    track_ = std::make_unique<ResBlock>();
    if (track_->load(game_dir_ + "/Data/" + track + ".rbx")) {
        ResBlock* block = track_.get();
        bank_.set_track_source([block](const std::string& name) { return block->find(name); });
    } else {
        track_.reset();
        bank_.set_track_source(nullptr);
    }
    player_.set_racing(true);
    if (!music_.play_race(music_id)) re::log_line("sound: no music for track %d", music_id % 1000 + 1);
}

void SoundSystem::end_race(bool menu_music) {
    const std::lock_guard<std::mutex> lock(mutex_);
    stop_all_sounds();
    player_.set_racing(false);
    after_ = {};
    bank_.set_track_source(nullptr);
    track_.reset();
    if (menu_music) {
        music_.play_menu();
    } else {
        music_.stop();
    }
}

void SoundSystem::play_menu_music() {
    const std::lock_guard<std::mutex> lock(mutex_);
    music_.play_menu();
}

void SoundSystem::play_result_music() {
    const std::lock_guard<std::mutex> lock(mutex_);
    music_.play_result();
}

namespace {
constexpr int kFilmSound = 0x7fff;  // a sound number of its own for the film, above the game's numbers
}

void SoundSystem::play_film(const std::shared_ptr<const Pcm>& pcm) {
    const std::lock_guard<std::mutex> lock(mutex_);
    mixer_.play(pcm, kFilmSound, 0, 0x7fffffff, player_.volumes().sound);
}

void SoundSystem::stop_film() {
    const std::lock_guard<std::mutex> lock(mutex_);
    mixer_.stop(kFilmSound);
}

bool SoundSystem::film_playing() {
    const std::lock_guard<std::mutex> lock(mutex_);
    return mixer_.playing(kFilmSound);
}

void SoundSystem::stop_all() {
    const std::lock_guard<std::mutex> lock(mutex_);
    stop_all_sounds();
}

bool SoundSystem::announcer_done() {
    const std::lock_guard<std::mutex> lock(mutex_);
    return player_.announcer_done();
}

}  // namespace funk::audio
