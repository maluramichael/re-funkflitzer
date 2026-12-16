#pragma once
// -menu -autopilot -record <file.mp4>: the way of a player from the main menu over name, track, car and paint shop into
// a race and to its results, without a window, into a video of 1920x1080. The autopilot clicks the controls a player
// clicks (pointer moves and presses as window input) and lets the computer driver steer the human car.
#include <cstdint>
#include <string>

namespace funk {

struct FlowRecordOptions {
    std::string game_dir;
    std::string save_dir;  // where a new player is written, empty: nowhere
    std::string out;       // the .mp4
    std::uint32_t seed = 0x00dc046e;
    int laps = 0;        // 0: the race length of the game's preferences
    bool music = false;  // the music files in the video; off, because the videos get published
    bool cup = false;    // a whole cup of the amateur tracks instead of one race (-cup)
};

// 0 when the way ended in the main menu again after the results, else 1 with the reason in the log.
int run_flow_record(const FlowRecordOptions& options);

}  // namespace funk
