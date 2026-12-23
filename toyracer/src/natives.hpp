// The native code the port registers for guest functions it replaces.
#pragma once

#include <cstdint>

namespace toyracer {

// Registers every native replacement (rt::provide).
void provide_natives();
// The player's frame rate (Settings::frame_rate: kFrameRate* or pictures a second) and the
// display's refresh (Hz, 0 unknown), at every vertical blank on the guest thread: a race is
// drawn at that rate from the next blank (natives.cpp, docs/toyracer/runtime.md "Frame rate").
void set_frame_rate(unsigned rate, double display_hz);

}  // namespace toyracer
