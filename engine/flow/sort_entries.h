#pragma once
#include <cstddef>
#include <utility>
#include <vector>

namespace funk {

// SortEntries (0x427c70), the bubble sort of the original, so equal entries keep the order it gives them.
// `compare(a, b)` is greater than zero when `b` comes first.
template <typename Entry, typename Compare>
void sort_entries(std::vector<Entry>& entries, Compare compare) {
    for (std::size_t end = entries.size(); end > 1; --end) {
        for (std::size_t j = 1; j < end; ++j) {
            if (compare(entries[j - 1], entries[j]) > 0) std::swap(entries[j - 1], entries[j]);
        }
    }
}

}  // namespace funk
