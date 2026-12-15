#pragma once
// The state of the vehicles as text, the format of the traces of the matching build: one block per logic step,
//   step <frames> running <0|1> racetime <n> random <hex>
//   vehicle <i> pos=x,y,z mat=... (fields as in kDumpFields)
// and the whole vehicle block as dwords (what the original holds at that offset) for the resync run. The vehicle
// block of the original is 0x498 bytes; only the offsets the simulation knows are filled in.
#include <array>
#include <cstdint>
#include <iosfwd>
#include <string>
#include <vector>

#include "sim/race_sim.h"

namespace funk::sim {

constexpr std::size_t kVehicleWords = 0x126;
using VehicleWords = std::array<std::uint32_t, kVehicleWords>;

struct DumpField {
    const char* name;
    std::size_t offset;  // in bytes in the vehicle block
    int count;
    char kind;  // 'f' float, 'i' int, 'x' hex
};

const std::vector<DumpField>& dump_fields();

// Writes the fields the simulation knows over `words`, the others stay as they are.
void vehicle_to_words(const Vehicle& vehicle, VehicleWords& words);
// The other way: sets every field of the vehicle that has an offset in the block.
void vehicle_from_words(Vehicle& vehicle, const VehicleWords& words);

// "step ..." and the "vehicle" lines of the state the clock shows next, `raw` adds the raw lines.
void write_record(std::ostream& out, const RaceSim& sim, bool raw);

}  // namespace funk::sim
