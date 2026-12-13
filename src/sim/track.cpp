// the loaded track and the copy of its file on the hard disk
#include "chaos/io/file.h"
#include "chaos/io/resblock.h"
#include "sim/track.h"

// copies the resource file of a track to Data\swap.rbx while the race loads, name invented
struct TrackCopy {
    char m_unk0x00[0x218];
    File m_source; // 0x218
    File m_target; // 0x234
    int m_size;    // 0x250
    int m_copied;  // 0x254
};

// GLOBAL: RCRACERS 0x010d48a0
Track g_track;

// GLOBAL: RCRACERS 0x010d5050
ResBlock g_trackResources;

// GLOBAL: RCRACERS 0x010d4df8
TrackCopy g_trackCopy;

// SYNTHETIC: RCRACERS 0x0041b4a0
// $E4

// SYNTHETIC: RCRACERS 0x0041b4b0
// $E1

// SYNTHETIC: RCRACERS 0x0041b4c0
// $E3

// SYNTHETIC: RCRACERS 0x0041b4d0
// $E2

// SYNTHETIC: RCRACERS 0x0041b4e0
// $E9

// SYNTHETIC: RCRACERS 0x0041b4f0
// $E6

// SYNTHETIC: RCRACERS 0x0041b500
// $E8

// SYNTHETIC: RCRACERS 0x0041b510
// $E7

// SYNTHETIC: RCRACERS 0x0041b520
// $E14

// SYNTHETIC: RCRACERS 0x0041b530
// $E11

// SYNTHETIC: RCRACERS 0x0041b540
// $E13

// SYNTHETIC: RCRACERS 0x0041b550
// $E12

// SYNTHETIC: RCRACERS 0x0041b560
// TrackCopy::~TrackCopy

// SYNTHETIC: RCRACERS 0x0041b5c0
// TrackCopy::TrackCopy

// FUNCTION: RCRACERS 0x0041b610
Track::Track()
{
    m_model = 0;
    m_grid = 0;
    m_state = 0;
}

// FUNCTION: RCRACERS 0x0041b630
Track::~Track()
{
    Close();
}
