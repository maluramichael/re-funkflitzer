#pragma once
// Resync run: for every step of a trace of the matching build the vehicles take the state of the raw block of that
// step, the engine runs one step and the result is compared with the next block. A difference in a step is then a
// difference of that step alone, not the sum of everything before it.
#include <cstddef>
#include <iosfwd>
#include <string>

#include "sim/race_sim.h"

namespace funk::sim {

struct ResyncResult {
    std::size_t records = 0;    // blocks read from the trace
    std::size_t steps = 0;      // steps compared
    std::size_t differing = 0;  // steps in which a field differs by more than the tolerance
    unsigned over_at = 0;       // free run: the step after which RaceSim::is_over() first held
};

// Reads the records with raw lines from `trace`, prints the differences and a summary per field to `out`.
// `tolerance` applies to floats; integers and the flags must match. With `free_run` the state is taken only from the
// first complete record at or after step `from` and the engine runs on by itself from there (a free run).
// `inject` is the list "record:vehicle:type,..." the trace was made with (trace.py capture --inject): the pickup slot
// of the vehicle is set to that type before the record with that number (counted from 1 in the trace) is run.
ResyncResult run_resync(RaceSim& sim, std::istream& trace, std::ostream& out, double tolerance, bool free_run = false,
                        unsigned from = 0, const std::string& inject = "");

// Function check: every line of `calls` (trace.py fncap) holds the vehicle block before and after one call of a
// function of the original; the engine runs its port of that function on the first block and compares.
ResyncResult run_fncheck(RaceSim& sim, std::istream& calls, const std::string& function, std::ostream& out,
                         double tolerance);

}  // namespace funk::sim
