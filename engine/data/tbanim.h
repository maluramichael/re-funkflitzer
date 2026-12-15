#pragma once
// Animations of the interface library (.tba, TBAnim in src/chaos/graph/tbanim.h): a list of frames, each a short
// program of drawing commands, and sequences that name where a run of frames starts. The pictures come from bitmap
// tables (.tbb) that sit beside the animation and are named in its TAG: chunk.
#include <cstdint>
#include <string>
#include <vector>

#include "data/blob.h"

namespace funk {

// One frame (AnimFrame, 0x0c bytes). `commands` is the program: a command is a word followed by its arguments,
// the list ends with command 0 or 1.
struct AnimFrame {
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
    std::size_t commands = 0;  // index of its first word in AnimData::words
};

struct AnimSequence {
    int start = 0;
    int id = 0;  // 0 ends the list
};

// What a command word means.
enum AnimCommand {
    kAnimEnd = 0,
    kAnimStop = 1,
    kAnimImage = 2,
    kAnimRect = 3,
    kAnimLine = 4,
    kAnimSound = 5,
    kAnimStopSound = 6,
    kAnimCommand7 = 7,
    kAnimSound2 = 8
};

// Words a command takes, g_commandSizes at 0x0046c1c4. 0 for an unknown command.
int anim_command_words(unsigned command);

struct AnimData {
    int version = 0;
    int width = 0;
    int height = 0;
    std::vector<std::uint16_t> remap;  // frame index -> frame, empty = none
    std::vector<AnimFrame> frames;
    std::vector<AnimSequence> sequences;  // the one with id 0 closes the list, like the original's
    std::vector<std::uint16_t> words;     // the command programs of all frames
    std::vector<std::string> tables;      // file name of each bitmap table, 1-based (index 0 is empty)

    // Number of frames a caller can ask for (TBAnim::m_count).
    int count() const { return static_cast<int>(remap.empty() ? frames.size() : remap.size()); }
    // GetSequenceStart (0x43e1b0) and GetSequenceLength (0x43e200); -1 is "the whole animation".
    int sequence_start(int id) const;
    int sequence_length(int id) const;
};

// LoadAnim, 0x43db20, up to the point where the bitmap tables are loaded.
bool read_anim(Blob file, AnimData& out, std::string& error);

}  // namespace funk
