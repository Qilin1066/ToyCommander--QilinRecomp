#include "heap.hpp"

#include "guest.hpp"

namespace shinobi::heap {

namespace rt = qilin::rt;

namespace {

constexpr uint32_t kBase = kBuild.shinobi_data + 0x4u, kRover = kBuild.shinobi_data + 0x24u;
constexpr uint32_t kStart = kBuild.shinobi_data + 0x28u, kSize = kBuild.shinobi_data + 0x2Cu, kStartCopy = kBuild.shinobi_data + 0x30u;

// The free list is walked by its own links: one damaged (a write past a block's end, a block
// freed twice) could send a walk round for ever. No walk needs more steps than the heap has
// units, plus the base.
uint32_t walk_limit() { return rt::ld32(kSize) / 32u + 2u; }
[[noreturn]] void broken_list(uint32_t entry, uint32_t at) { throw rt::Stop{rt::Stop::Unsupported, entry, at}; }

uint32_t next(uint32_t h) { return rt::ld32(h); }
uint32_t units(uint32_t h) { return rt::ld32(h + 4); }
void set_next(uint32_t h, uint32_t v) { rt::st32(h, v); }
void set_units(uint32_t h, uint32_t v) { rt::st32(h + 4, v); }

}  // namespace

void init(uint32_t begin, uint32_t size) {
    begin = (begin + 31) & ~31u, size &= ~31u;
    rt::st32(kStartCopy, begin), rt::st32(kStart, begin), rt::st32(kSize, size);
    rt::st32(kRover, kBase), set_next(kBase, kBase), set_units(kBase, 0);
    rt::st32(kTablePointer, kDefaultTable);
    set_units(begin, size >> 5);
    release(begin + 32);
}

uint32_t alloc(uint32_t bytes) {
    // In 64 bits: the guest's 32-bit sum wraps for a request within 31 bytes of 4 GB and would
    // hand out a one-unit block for it. Here no block is that large, and the answer is 0.
    const uint64_t wanted = ((uint64_t{bytes} + 31) >> 5) + 1;
    if (wanted > rt::ld32(kSize) / 32u) return 0;
    const uint32_t want = static_cast<uint32_t>(wanted);
    const uint32_t rover = rt::ld32(kRover);
    uint32_t steps = walk_limit();
    for (uint32_t prev = rover, p = next(rover);; prev = p, p = next(p)) {
        if (steps-- == 0) broken_list(kBuild.natives.malloc, p);
        if (units(p) >= want) {
            if (units(p) == want) {
                set_next(prev, next(p));
            } else {
                set_units(p, units(p) - want);
                p += units(p) * 32;
                set_units(p, want);
            }
            rt::st32(kRover, prev);
            return p + 32;
        }
        if (p == rover) return 0;
    }
}

void release(uint32_t block) {
    if (block == 0) return;
    // A block the allocator never gave out (outside the heap, not on a unit, a header that runs
    // past the heap's end) would be linked into the free list and handed out again over whatever
    // is there: stop, naming it.
    const uint32_t b = block - 32, start = rt::ld32(kStart), end = start + rt::ld32(kSize);
    if ((block & 31u) || b < start || b >= end || units(b) == 0 || uint64_t{b} + uint64_t{units(b)} * 32u > end)
        throw rt::Stop{rt::Stop::Unsupported, kBuild.natives.free, block};
    uint32_t p = rt::ld32(kRover);
    uint32_t steps = walk_limit();
    while (!(b > p && b < next(p))) {
        // Already in the free list: freed twice. (The guest's walk never ends then.)
        if (b == p || b == next(p)) throw rt::Stop{rt::Stop::Unsupported, kBuild.natives.free, block};
        if (p >= next(p) && (b > p || b < next(p))) break;
        if (steps-- == 0) broken_list(kBuild.natives.free, p);
        p = next(p);
    }
    // Nor may it overlap the free blocks it goes between: freed twice after a merge, it lies
    // inside one.
    const auto overlaps = [b](uint32_t h) {
        return units(h) != 0 && h < b + uint64_t{units(b)} * 32u && b < h + uint64_t{units(h)} * 32u;
    };
    if (overlaps(p) || overlaps(next(p))) throw rt::Stop{rt::Stop::Unsupported, kBuild.natives.free, block};
    if (b + units(b) * 32 == next(p)) {
        set_units(b, units(b) + units(next(p)));
        set_next(b, next(next(p)));
    } else {
        set_next(b, next(p));
    }
    if (p + units(p) * 32 == b) {
        set_units(p, units(p) + units(b));
        set_next(p, next(b));
    } else {
        set_next(p, b);
    }
    rt::st32(kRover, p);
}

uint32_t free_bytes() {
    uint32_t n = 0;
    const uint32_t base = rt::ld32(kRover);
    uint32_t p = base;
    uint32_t steps = walk_limit();
    do {
        if (steps-- == 0) broken_list(kBuild.natives.malloc, p);
        if (units(p) > 0) n += (units(p) - 1) * 32;
        p = next(p);
    } while (p != base);
    return n;
}

}  // namespace shinobi::heap
