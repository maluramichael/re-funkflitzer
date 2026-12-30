#include "audio/sound_system.h"

#include <algorithm>
#include <cstdlib>

#include "re/log.h"

namespace funk::audio {

namespace {
constexpr int kFilmSound = 0x7fff;  // a sound number of its own for the film, above the game's numbers
}

SoundSystem::SoundSystem(const std::string& game_dir, const Volumes& volumes)
    : player_(mixer_, [this](int sound) { return bank_.get(sound); }), music_(mixer_, game_dir), game_dir_(game_dir) {
    player_.set_volumes(volumes);
    music_.set_volume(volumes.music);
    mixer_.set_master_percent(volumes.master);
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

SoundSystem::~SoundSystem() {
    log_film();  // the program ended during the film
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
    mixer_.set_master_percent(volumes.master);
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
        } else if (c.kind == SoundCommand::Kind::race_music) {
            play_race_music();
        } else if (c.kind == SoundCommand::Kind::music_after) {
            after_ = {c.sound, c.priority};
        } else {
            player_.apply(c);
        }
    }
}

void SoundSystem::set_paused(bool paused) {
    const std::lock_guard<std::mutex> lock(mutex_);
    paused_ = paused;
}

void SoundSystem::set_output_gain(float gain) {
    const std::lock_guard<std::mutex> lock(mutex_);
    mixer_.set_output_gain(gain);
}

void SoundSystem::mix(std::int16_t* out, std::size_t frames) {
    const std::lock_guard<std::mutex> lock(mutex_);
    if (paused_) {
        std::fill(out, out + frames * 2, std::int16_t{0});
        return;
    }
    player_.tick();
    // OnRaceResults: the music of the results comes when the sound of the result is through
    if (after_.track && player_.idle(after_.sound)) {
        music_.play(after_.track);
        after_ = {};
    }
    const bool film = mixer_.playing(kFilmSound);
    mixer_.mix(out, frames);
    if (!film) return;
    film_.mixed += static_cast<double>(frames) / kMixRate;
    for (std::size_t i = 0; i < frames * 2; ++i) film_.peak = std::max(film_.peak, std::abs(static_cast<int>(out[i])));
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
    race_music_id_ = music_id;
}

void SoundSystem::start_race_music() {
    const std::lock_guard<std::mutex> lock(mutex_);
    play_race_music();
}

// with the mutex held
void SoundSystem::play_race_music() {
    if (!music_.play_race(race_music_id_)) re::log_line("sound: no music for track %d", race_music_id_ % 1000 + 1);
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

void SoundSystem::play_film(const std::shared_ptr<const Pcm>& pcm) {
    const std::lock_guard<std::mutex> lock(mutex_);
    log_film();
    film_ = {};
    if (pcm && pcm->rate > 0) film_.given = static_cast<double>(pcm->frames()) / pcm->rate;
    film_open_ = true;
    mixer_.play(pcm, kFilmSound, 0, 0x7fffffff, player_.volumes().sound);
}

void SoundSystem::stop_film() {
    const std::lock_guard<std::mutex> lock(mutex_);
    mixer_.stop(kFilmSound);
    log_film();
}

// with the mutex held (or nobody left to share it with)
void SoundSystem::log_film() {
    if (!film_open_) return;
    film_open_ = false;
    re::log_line("film sound: %.1f s given, %.1f s mixed, peak %d of 32768", film_.given, film_.mixed, film_.peak);
}

SoundSystem::FilmSound SoundSystem::film_sound() {
    const std::lock_guard<std::mutex> lock(mutex_);
    return film_;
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
