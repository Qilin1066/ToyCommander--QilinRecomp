// Shinobi's allocator (syMalloc), natively, over the same guest RAM and with
// the same state as the guest code, so every block lands where it would on
// the console: a circular free list in address order, 32-byte units, a
// 32-byte header before each block (+0 the next free block, +4 the size in
// units, header included), searched first fit from a rover, and a block cut
// from the top of the free block that fits. The guest's own words:
//   0x8C117DBC  the operations table (the default: 0x8C0C5AC8)
//   0x8C117DC0  the list's base, a header of size 0
//   0x8C117DE0  the rover
//   0x8C117DE4  the heap's start (also at 0x8C117DEC), 0x8C117DE8 its size
#pragma once

#include <cstdint>

#include "build.hpp"

namespace shinobi::heap {

inline constexpr uint32_t kTablePointer = kBuild.shinobi_data;
inline constexpr uint32_t kDefaultTable = kBuild.heap_default_table;

// 0x8C0B3E10: r5 bytes from r4, both rounded to 32 bytes.
void init(uint32_t begin, uint32_t size);
// 0x8C0B3EF2: a block of at least `bytes`, or 0 (also for a request larger than the heap,
// which the guest's 32-bit arithmetic would wrap).
uint32_t alloc(uint32_t bytes);
// 0x8C0B3FC0: gives a block back (0 is ignored, as the guest ignores it). A block the
// allocator never gave out, or one already free, stops (rt::Stop, at the free's address),
// as does a free list that no longer leads back to where its walk began.
void release(uint32_t block);
// The free list's total in bytes, headers excluded (what 0x8C0B3E6E reports).
uint32_t free_bytes();

}  // namespace shinobi::heap
