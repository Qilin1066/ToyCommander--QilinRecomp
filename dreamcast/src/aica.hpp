// The sound chip (AICA) as far as the port needs one: its 2 MB of sound RAM
// (physical 0x00800000, the G2 bus's view of it) and its registers
// (0x00700000-0x0070FFFF) as a register file. The chip's ARM CPU and its
// driver (AUDIO64.DRV) are never run: the audio manager's commands to the
// driver are answered natively (aica.cpp), and the chip's channels are
// played by the port (sound.cpp). Releasing the ARM's reset starts the
// stand-in, not the ARM.
#pragma once

#include <cstdint>
#include <span>

namespace qilin::gdrom {
class Disc;
}

namespace dreamcast {

// The disc: CD audio's samples (sound.cpp).
void map_aica(const qilin::gdrom::Disc& disc);
// Sound RAM, 2 MB.
uint8_t* sound_ram();
// DMA uses two spans when the SH-4's main RAM wraps at a mirror boundary.
// Keep the whole transfer under the sound lock. A read of live driver
// status returns false so that the bus can preserve per-word side effects.
void write_sound_ram_dma(uint32_t address, std::span<const uint8_t> first, std::span<const uint8_t> second);
bool read_sound_ram_dma(uint32_t address, std::span<uint8_t> first, std::span<uint8_t> second);

}  // namespace dreamcast
