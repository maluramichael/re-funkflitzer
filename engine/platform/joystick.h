#pragma once
// The joysticks and wheels of Windows through winmm, the way the original takes without DirectInput (MmGetState,
// 0x00453230).
#include "platform/input.h"

namespace funk {

// The joystick `index` among the connected ones (0 the first). Not present if there is none and in background mode.
// assumption: the axes of winmm (x y z r u v) are those DirectInput gives the original (x y z rz and two sliders) for
// common devices.
JoystickState read_joystick(int index);

}  // namespace funk
