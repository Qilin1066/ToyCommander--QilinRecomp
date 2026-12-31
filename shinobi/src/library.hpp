// Native replacements for the parts of Shinobi, Kamui 2 and the C runtime
// both games link in the same form (library.cpp): memory fills and copies,
// the allocator's entry points, the console's settings, the timer and
// cache calls, the interrupt set-up. Each game registers them at its own
// addresses (kBuild.natives, <game>/src/build.hpp).
//
// Runtime code: no std::format.
#pragma once

#include <cstdint>

#include "guest.hpp"

namespace shinobi {

// Registers them (rt::provide).
void provide_library();
// The graphics chip's level-6 interrupt (INTEVT 0x320): Kamui 2's handler,
// from Shinobi's exception table at VBR + 0x224 (dreamcast/src/game.hpp).
void graphics_interrupt(qilin::rt::Context& c);
// A timer unit underflow interrupt: none is ever enabled; one stops.
void timer_interrupt(qilin::rt::Context& c, uint32_t intevt);
// Maps the interrupt controller's priority registers, which the shared
// timer service reads (as at reset: the timers' interrupts masked).
void map_interrupt_controller();
// Maps the boot ROM's 2 MB at address 0, where null pointers lead: reads give 0, writes are
// dropped, as the console's ROM drops them. The first few of each are logged.
void map_boot_rom();
// The Dreamcast's own settings the game reads: its language (Shinobi's
// numbers, 0 Japanese to 5 Italian; the settings file gives 1 English,
// 2 German, 3 French or 4 Spanish; another stops) and stereo or mono sound.
void set_console(unsigned language, bool stereo);
// Called when the game changes the console's sound mode (Shinobi writes it
// to the console's flash memory): the settings file keeps it.
void on_sound_mode(void (*save)(bool stereo));

}  // namespace shinobi
