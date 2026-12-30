#include "sim/race_intro.h"

#include <algorithm>
#include <cstddef>
#include <cstdio>

#include "data/resblock.h"
#include "sim/race_hud.h"
#include "sim/random.h"

namespace funk::sim {

namespace {

constexpr int kWidth = 800, kHeight = 600;  // of the pictures of all eight tracks
constexpr int kShownFrames = 300;           // of the loading picture, unless something is pressed
constexpr int kZoomFrames = 60;
constexpr int kTrackSounds[8] = {0xbed, 0xbec, 0xbee, 0xbeb, 0xbf0, 0xbef, 0xbf2, 0xbf1};  // g_trackNameSounds
constexpr int kTitleSounds[4] = {0xc98, 0xc99, 0xc9a, 0xc9b};                              // g_titleSounds
constexpr int kLapSounds[7] = {0xc9c, 0xc9d, 0xc9e, 0xc9f, 0xca0, 0xca1, 0xca2};           // g_lapSounds
constexpr int kMinuteSounds[4] = {0xca3, 0, 0xca4, 0xca5};                                 // g_minuteSounds

bool read_picture(const ResBlock& block, const std::string& name, IndexedImage& out, std::string& error) {
    const Blob set = block.find(name);
    const int count = set ? frame_count(set) : 0;
    if (count <= 0) {
        error = "main.rbx: no " + name;
        return false;
    }
    if (decode_frame(set, count - 1, out, error)) return true;
    error = name + ": " + error;
    return false;
}

// `amount` 0 gives `from`, 1 gives `to`.
int mix(int from, int to, float amount) {
    return static_cast<int>(static_cast<float>(from) * (1.0f - amount) + static_cast<float>(to) * amount);
}

}  // namespace

Rect zoom_part(int frames, const IndexedImage& backdrop, Point scroll, int width, int height) {
    const float amount = static_cast<float>(frames) * (1.0f / kZoomFrames);
    // The original begins with the whole backdrop, which has the shape of its view. A wider or higher view (an
    // addition) begins with the largest part of its own shape, so that nothing is stretched.
    const int whole_width = std::min(backdrop.width, backdrop.height * width / height);
    const int whole_height = std::min(backdrop.height, backdrop.width * height / width);
    const int left = (backdrop.width - whole_width) / 2, top = (backdrop.height - whole_height) / 2;
    return {mix(left, scroll.x, amount), mix(top, scroll.y, amount),
            mix(left + whole_width - 1, scroll.x + width - 1, amount),
            mix(top + whole_height - 1, scroll.y + height - 1, amount)};
}

bool RaceIntro::load(const std::string& data_dir, int track_number, std::string& error) {
    if (track_number < 1 || track_number > 8) {
        error = "no loading picture for this track";
        return false;
    }
    ResBlock block;
    if (!block.load(data_dir + "/main.rbx")) {
        error = block.error();
        return false;
    }
    const std::string number = std::to_string(track_number);
    if (!read_picture(block, "load" + number + ".bmx", picture_, error)) return false;
    if (picture_.width != kWidth || picture_.height != kHeight) {
        error = "load" + number + ".bmx: not 800 x 600";
        return false;
    }
    name_sound_ = kTrackSounds[track_number - 1];
    return read_picture(block, "loading" + number + ".bmx", bar_, error);
}

void RaceIntro::set_cup(const CupTitle& title, const RaceSim& race) {
    const bool by_laps = race.race.type == 1;
    const int seconds = race.race.time / 60;
    char length[48];
    if (by_laps) {
        std::snprintf(length, sizeof length,
                      "Rennen \xfc"
                      "ber %d Runde(n)",
                      race.race.laps);
    } else {
        std::snprintf(length, sizeof length,
                      "Rennen \xfc"
                      "ber %d:%02d",
                      seconds / 60, seconds % 60);
    }
    title_[0] = title.track;
    title_[1] = title.stage;
    title_[2] = length;

    if (title.in_heats) return;
    // a copy: the original draws from the random numbers of the race, which here start behind this screen
    Random random = race.random;
    if (title.track_index == 0 || title.track_index == 3) spoken_[0] = kTitleSounds[random.step() & 3];
    if (by_laps && race.race.laps >= 1 && race.race.laps <= 7) spoken_[1] = kLapSounds[race.race.laps - 1];
    const int minutes = seconds / 60;
    if (race.race.type == 0 && minutes >= 1 && minutes <= 4) spoken_[1] = kMinuteSounds[minutes - 1];
}

void RaceIntro::start_sounds(audio::SoundLog& sound) const {
    sound.music(0);
    constexpr bool kLoop = true;  // g_defaultSound
    sound.start(name_sound_, kLoop, 100);
    for (const int line : spoken_) sound.start(line);
}

void RaceIntro::update(int frames, bool pressed, audio::SoundLog& sound) {
    frames_ += frames;
    switch (state_) {
        case State::Start:
            start_sounds(sound);
            frames_ = 0;
            state_ = State::Picture;
            break;
        case State::Picture:
            state_ = State::Bar;
            break;
        case State::Bar:
            if (sound.announcer_done && !sound.announcer_done()) break;
            if (frames_ < kShownFrames && !pressed) break;
            sound.stop(name_sound_);
            sound.race_music();
            frames_ = 0;
            state_ = State::Zoom;
            break;
        case State::Zoom:
            if (frames_ >= kZoomFrames) state_ = State::Done;
            break;
        case State::Done:
            break;
    }
}

IndexedImage RaceIntro::draw_loading(const Palette& palette, const HudFonts* fonts) const {
    IndexedImage frame = picture_;
    if (fonts != nullptr && !title_[0].empty()) draw_race_title(frame, palette, *fonts, title_);
    if (state_ != State::Bar) return frame;
    Surface surface(frame.width, frame.height);
    surface.pixels.swap(frame.pixels);
    surface.draw(bar_, bar_.origin_x, bar_.origin_y);
    frame.pixels.swap(surface.pixels);
    return frame;
}

// DrawBackdropPart (0x004134e0)
IndexedImage RaceIntro::draw_zoom(const IndexedImage& backdrop, Point scroll, int width, int height) const {
    const Rect part = zoom_part(std::min(frames_, kZoomFrames), backdrop, scroll, width, height);
    const int step_x = ((part.right - part.x + 1) << 16) / width;
    const int step_y = ((part.bottom - part.y + 1) << 16) / height;
    IndexedImage frame;
    frame.width = width;
    frame.height = height;
    frame.pixels.reserve(static_cast<std::size_t>(width) * static_cast<std::size_t>(height));
    for (int row = 0; row < height; ++row) {
        const int y = part.y + ((row * step_y) >> 16);
        const std::uint8_t* const line = backdrop.pixels.data() + static_cast<std::size_t>(y) * backdrop.width;
        for (int column = 0; column < width; ++column) frame.pixels.push_back(line[part.x + ((column * step_x) >> 16)]);
    }
    return frame;
}

}  // namespace funk::sim
