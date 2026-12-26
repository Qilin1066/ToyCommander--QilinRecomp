// Runtime code: no std::format.
#include "bus.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <vector>

#include "guest.hpp"
#include "system.hpp"

namespace qilin::rt {

namespace {

std::vector<Device>& devices() {
    static std::vector<Device> d;  // sorted by lo
    return d;
}

// Which device each 64 KB page holds, so an access finds its device at once: the physical
// space's pages (0x00000000-0x1FFFFFFF), then P4's (0xE0000000-0xFFFFFFFF). An entry is the
// device's index + 1, kNone (0: what the table starts as) for no device, or kMany for a page
// several share (searched). From Metropolis Street Racer's bus.
constexpr unsigned kPageShift = 16, kPhysicalPages = 0x20000000u >> kPageShift, kP4Pages = 0x20000000u >> kPageShift;
constexpr int16_t kNone = 0, kMany = -1;
int16_t g_pages[kPhysicalPages + kP4Pages];
unsigned page_of(uint32_t key) { return key < 0xE0000000u ? key >> kPageShift : kPhysicalPages + ((key - 0xE0000000u) >> kPageShift); }

// The device the store queues last went to: the tile accelerator, nearly every time, 32 bytes at once.
const Device* g_queue_device = nullptr;

void index_pages() {
    g_queue_device = nullptr;
    std::fill(std::begin(g_pages), std::end(g_pages), kNone);
    const auto& v = devices();
    if (v.size() >= 0x7FFFu) fatal("%zu devices: more than the bus's page table holds", v.size());
    for (size_t i = 0; i < v.size(); ++i) {
        const Device& d = v[i];
        if (d.hi <= d.lo || (d.lo < 0xE0000000u && d.hi > 0x20000000u))
            fatal("device %s maps %08X-%08X: not a physical or P4 range", d.name, d.lo, d.hi);
        for (unsigned p = page_of(d.lo), last = page_of(d.hi - 1); p <= last; ++p)
            g_pages[p] = g_pages[p] == kNone ? static_cast<int16_t>(i + 1) : kMany;
    }
}
bool g_trace = std::getenv("QILIN_TRACE_BUS") != nullptr;

uint32_t current_pc() {
#ifdef QILIN_CHECKED_MEMORY
    return g_pc;
#else
    return 0;
#endif
}
[[noreturn]] void nothing_there(uint32_t a) { throw Stop{Stop::Memory, current_pc(), a}; }

// A device's own stops leave the instruction to the bus, which knows it.
template <class F>
auto at_instruction(uint32_t pc, F&& f) {
    try {
        return f();
    } catch (Stop& s) {
        if (s.pc == 0) s.pc = pc;
        throw;
    }
}

// QACR0/QACR1 (0xFF000038, 0xFF00003C): their bits 4-2 give the area of the address a store
// queue (guest.hpp) is sent to.
uint32_t g_qacr[2];
constexpr uint32_t kQacr0 = 0xFF000038u, kQacr1 = 0xFF00003Cu;

bool is_sq(uint32_t a) { return (a & 0xFC000000u) == 0xE0000000u; }

// RAM's other views: the physical address in area 3, any region but P4.
uint8_t* ram_view(uint32_t a, unsigned n) {
    if (a >= 0xE0000000u) return nullptr;
    const uint32_t phys = a & 0x1FFFFFFFu;
    if ((phys & 0x1C000000u) != 0x0C000000u) return nullptr;
    const uint32_t off = phys & 0x00FFFFFFu;
    if (off + n > kRamBytes) return nullptr;
    check(kRamLo + off, n);
    return g_mem + kRamLo + off;
}

const Device* device_at(uint32_t a, unsigned n) {
    const uint32_t key = a >= 0xE0000000u ? a : (a & 0x1FFFFFFFu);
    const int16_t entry = g_pages[page_of(key)];
    if (entry == kNone) return nullptr;
    if (entry != kMany) {
        const Device& d = devices()[static_cast<size_t>(entry - 1)];
        return key >= d.lo && uint64_t(key) + n <= d.hi ? &d : nullptr;
    }
    for (const Device& d : devices())
        if (key >= d.lo && uint64_t(key) + n <= d.hi) return &d;
    return nullptr;
}
uint32_t device_address(uint32_t a) { return a >= 0xE0000000u ? a : (a & 0x1FFFFFFFu); }

}  // namespace

void map(const Device& d) {
    auto& v = devices();
    for (const Device& o : v)
        if (d.lo < o.hi && o.lo < d.hi) fatal("devices %s and %s overlap (%08X-%08X, %08X-%08X)", d.name, o.name, d.lo, d.hi, o.lo, o.hi);
    v.push_back(d);
    std::sort(v.begin(), v.end(), [](const Device& x, const Device& y) { return x.lo < y.lo; });
    index_pages();
}

void trace_bus(bool on) { g_trace = on; }

uint32_t store_queue_target(uint32_t sq_address) {
    const uint32_t q = (sq_address >> 5) & 1u;
    return ((g_qacr[q] & 0x1Cu) << 24) | (sq_address & 0x03FFFFE0u);
}

uint32_t bus_read(uint32_t a, unsigned n) {
    uint32_t v = 0;
    if (uint8_t* p = ram_view(a, n)) {
        std::memcpy(&v, p, n);
    } else if (a == kQacr0 || a == kQacr1) {
        v = g_qacr[a == kQacr1];
    } else if (const Device* d = device_at(a, n); d && d->read) {
        v = at_instruction(current_pc(), [&] { return d->read(device_address(a), n); });
    } else {
        nothing_there(a);
    }
    if (g_trace) std::fprintf(stderr, "bus: %08X read%u %08X -> %08X\n", current_pc(), n * 8, a, v);
    return v;
}

void bus_write(uint32_t a, uint32_t v, unsigned n) {
    if (g_trace) std::fprintf(stderr, "bus: %08X write%u %08X <- %08X\n", current_pc(), n * 8, a, v);
    if (uint8_t* p = ram_view(a, n)) {
        std::memcpy(p, &v, n);
    } else if (is_sq(a)) {
        if ((a & 31u) + n > 32) nothing_there(a);
        std::memcpy(g_store_queues + (a & 63u), &v, n);
    } else if (a == kQacr0 || a == kQacr1) {
        g_qacr[a == kQacr1] = v;
    } else if (const Device* d = device_at(a, n); d && d->write) {
        at_instruction(current_pc(), [&] { d->write(device_address(a), v, n); });
    } else {
        nothing_there(a);
    }
}

// A word stored outside RAM. The store queues first: eight of these make each 32 bytes of what the
// game draws. (A call, not inline: the program would be a tenth larger for it.)
void bus_store32(uint32_t a, uint32_t v) {
    if ((a & 0xFC000003u) != 0xE0000000u || g_trace) [[unlikely]] return bus_write(a, v, 4);
    std::memcpy(g_store_queues + (a & 0x3Cu), &v, 4);
}

void bus_flush_store_queue(uint32_t a, uint32_t pc) {
    const uint8_t* q = g_store_queues + (a & 32u);
    const uint32_t target = store_queue_target(a);
    if (g_trace) std::fprintf(stderr, "bus: %08X store queue %u -> %08X\n", pc, (a >> 5) & 1u, target);
    if (uint8_t* p = ram_view(target, 32)) {
        std::memcpy(p, q, 32);
        return;
    }
    const uint32_t key = device_address(target);
    const Device* d = g_queue_device;
    if (!d || key < d->lo || uint64_t{key} + 32 > d->hi) {
        d = device_at(target, 32);
        if (!d) throw Stop{Stop::Memory, pc, target};
        g_queue_device = d;
    }
    if (d->write_block) {
        at_instruction(pc, [&] { d->write_block(device_address(target), q, 32); });
        return;
    }
    if (!d->write) throw Stop{Stop::Memory, pc, target};
    for (unsigned k = 0; k < 32; k += 4) {
        uint32_t w;
        std::memcpy(&w, q + k, 4);
        d->write(device_address(target) + k, w, 4);
    }
}

}  // namespace qilin::rt
