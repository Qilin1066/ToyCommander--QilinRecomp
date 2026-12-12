// The native code the port registers for guest functions it replaces.
#pragma once

#include <cstdint>

namespace toycommander {

// Registers every native replacement (rt::provide).
void provide_natives();
// A movie is on screen (play_movie, 0x8C04C700, is running).
bool movie_playing();
// The player's frame rate (Settings::frame_rate: kFrameRate* or pictures a second) and the
// display's refresh (Hz, 0 unknown), at every vertical blank on the guest thread: a mission is
// drawn at that rate from the next blank (natives.cpp, docs/runtime.md "Frame rate").
void set_frame_rate(unsigned rate, double display_hz);

}  // namespace toycommander
