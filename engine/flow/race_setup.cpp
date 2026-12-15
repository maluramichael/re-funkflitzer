#include "flow/race_setup.h"

#include <algorithm>

namespace funk {

RaceResult StubRaceRunner::run(const RaceSetup& setup) {
    RaceResult result;
    result.finished = true;
    const int cars = static_cast<int>(setup.entries.size());
    const int laps = std::max(setup.laps, 1);
    // A fixed shuffle of the grid: the human finishes second when there are at least two cars.
    for (int place = 0; place < cars; ++place) {
        RacerResult r;
        r.entry = (place + cars - 1) % std::max(cars, 1);
        r.laps_done = laps;
        std::uint32_t total = 0;
        for (int lap = 0; lap < laps; ++lap) {
            // about 20 s per lap, a little slower with every place and with the lap number
            const std::uint32_t ticks = static_cast<std::uint32_t>(60 * 20 + place * 17 + (lap % 3) * 11);
            r.laps.push_back(ticks);
            total += ticks;
        }
        r.time = total;
        result.order.push_back(std::move(r));
    }
    return result;
}

}  // namespace funk
