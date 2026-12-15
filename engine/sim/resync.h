#pragma once
// Resync run: for every step of a trace of the matching build the vehicles take the state of the raw block of that
// step, the engine runs one step and the result is compared with the next block. A difference in a step is then a
// difference of that step alone, not the sum of everything before it.
#include <cstddef>
#include <iosfwd>

#include "sim/race_sim.h"

namespace funk::sim {

struct ResyncResult {
    std::size_t records = 0;    // blocks read from the trace
    std::size_t steps = 0;      // steps compared
    std::size_t differing = 0;  // steps in which a field differs by more than the tolerance
};

// Reads the records with raw lines from `trace`, prints the differences and a summary per field to `out`.
// `tolerance` applies to floats; integers and the flags must match.
ResyncResult run_resync(RaceSim& sim, std::istream& trace, std::ostream& out, double tolerance);

}  // namespace funk::sim
