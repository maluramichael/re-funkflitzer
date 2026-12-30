#pragma once
// What the original shows between the menus and the first step of a race (Track::OnLoading, 0x0041c100): the picture of
// the track with a full loading bar and its piece of music, in a cup also what is driven, then the zoom from the whole
// track into the view of the first car. docs/original.md, "The loading screen".
#include <cstdint>
#include <string>

#include "audio/sound_command.h"
#include "data/bitmap.h"
#include "gfx/hud.h"
#include "gfx/surface.h"
#include "sim/race_sim.h"

namespace funk::sim {

// What the title box of a cup says and the announcer with it (DrawRaceTitle, 0x0041c5b0).
struct CupTitle {
    std::string track;      // the title of the track
    std::string stage;      // Players::GetName: "QUALIFIZIERUNG" or the heat
    bool in_heats = false;  // the announcer speaks before the qualifying only
    int track_index = 0;    // of the cup, from 0
};

// The part of the backdrop the zoom shows after `frames` of its 60, scaled to a view of width x height whose race
// begins at `scroll`. right and bottom belong to it.
Rect zoom_part(int frames, const IndexedImage& backdrop, Point scroll, int width, int height);

class RaceIntro {
public:
    enum class State : std::uint8_t { Start, Picture, Bar, Zoom, Done };

    // The pictures of track 1 to 8 (GetTrackNumber) in <data_dir>/main.rbx. false with the reason in `error`.
    bool load(const std::string& data_dir, int track_number, std::string& error);
    // The race is one of a cup.
    void set_cup(const CupTitle& title, const RaceSim& race);

    // Once per picture: `frames` of 16 ms have passed since the last one, `pressed` is a key or the mouse button. What
    // is to be heard goes to `sound`.
    void update(int frames, bool pressed, audio::SoundLog& sound);
    State state() const { return state_; }

    // The states Picture and Bar, 800 x 600. `fonts` nullptr: no title box.
    IndexedImage draw_loading(const Palette& palette, const HudFonts* fonts) const;
    // The state Zoom.
    IndexedImage draw_zoom(const IndexedImage& backdrop, Point scroll, int width, int height) const;

private:
    void start_sounds(audio::SoundLog& sound) const;

    State state_ = State::Start;
    int frames_ = 0;  // since the picture or the zoom began (g_loadingStart)
    int name_sound_ = 0;
    IndexedImage picture_;  // load<n>.bmx
    IndexedImage bar_;      // the last frame of loading<n>.bmx, the full bar
    std::string title_[3];  // the lines of the box, empty outside of a cup
    int spoken_[2] = {};    // the announcer lines of a cup, 0 none
};

}  // namespace funk::sim
