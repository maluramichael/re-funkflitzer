#pragma once
// What one human driver holds, from the keyboard and the game pad. Both race windows (Windows, SDL) use it.
#include <functional>

#include "data/controls.h"
#include "platform/pad.h"
#include "sim/vehicle.h"

namespace funk::sim {

// `key_down` answers for a virtual key code. `keys` are the bound keys, nullptr: the arrows or W A S D and Space. A
// held key counts fully, else the pad as far as it is pressed.
DriverKeys driver_keys(const std::function<bool(int)>& key_down, const KeyBindings* keys, const PadButtons& pad);

}  // namespace funk::sim
