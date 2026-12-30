#include "platform/joystick.h"

#include <windows.h>
#include <mmsystem.h>

#include <chrono>
#include <cstddef>
#include <optional>
#include <vector>

#include "core/background.h"

namespace funk {

namespace {

struct Device {
    UINT id = 0;
    std::array<bool, 6> has_axis{};
    bool has_hat = false;
};

std::optional<JOYINFOEX> position(UINT id) {
    JOYINFOEX info{};
    info.dwSize = sizeof(info);
    info.dwFlags = JOY_RETURNALL;
    if (joyGetPosEx(id, &info) != JOYERR_NOERROR) return std::nullopt;
    return info;
}

std::vector<Device> connected() {
    std::vector<Device> devices;
    for (UINT id = 0; id < joyGetNumDevs(); id++) {
        JOYCAPSW caps{};
        if (!position(id) || joyGetDevCapsW(id, &caps, sizeof(caps)) != JOYERR_NOERROR) continue;
        const auto has = [&caps](UINT flag) { return (caps.wCaps & flag) != 0; };
        devices.push_back({id,
                           {caps.wNumAxes >= 1, caps.wNumAxes >= 2, has(JOYCAPS_HASZ), has(JOYCAPS_HASR),
                            has(JOYCAPS_HASU), has(JOYCAPS_HASV)},
                           has(JOYCAPS_HASPOV)});
    }
    return devices;
}

JoystickState state_of(const Device& device, const JOYINFOEX& info) {
    JoystickState state;
    state.present = true;
    const std::array<DWORD, 6> raw{info.dwXpos, info.dwYpos, info.dwZpos, info.dwRpos, info.dwUpos, info.dwVpos};
    for (std::size_t i = 0; i < raw.size(); i++) {
        // an axis the device does not have reads 0, that would be a full deflection
        if (device.has_axis[i]) state.axis[i] = joystick_axis(static_cast<int>(raw[i]) - 0x8000);
    }
    if (device.has_hat) state.hat = joystick_hat(info.dwPOV);
    state.buttons = info.dwButtons & 0xff;
    return state;
}

}  // namespace

JoystickState read_joystick(int index) {
    if (index < 0 || background_mode()) return {};
    using Clock = std::chrono::steady_clock;
    static std::vector<Device> devices;
    static std::optional<Clock::time_point> searched;
    const auto read = [index]() -> JoystickState {
        if (static_cast<std::size_t>(index) >= devices.size()) return {};
        const Device& device = devices[static_cast<std::size_t>(index)];
        const std::optional<JOYINFOEX> info = position(device.id);
        return info ? state_of(device, *info) : JoystickState{};
    };
    const JoystickState state = read();
    // Without a joystick the search takes about 13 ms, too long for every pass of a race.
    const Clock::time_point now = Clock::now();
    if (state.present || (searched && now - *searched < std::chrono::seconds(2))) return state;
    searched = now;
    devices = connected();
    return read();
}

}  // namespace funk
