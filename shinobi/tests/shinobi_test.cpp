// The shared Shinobi replacements (shinobi/src), run against guest RAM with no
// game files: the allocator, the interrupt chains, the clock, the thread
// scheduler's checks, the GD-ROM calls' request check, and the library's
// copy, clear and set-up checks. Built once for each game's library (its own
// addresses, build.hpp), as the game's program is.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>
#include <thread>
#include <vector>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include "build.hpp"
#include "bus.hpp"
#include "chain.hpp"
#include "gdrom.hpp"
#include "gdrom_bios.hpp"
#include "guest.hpp"
#include "heap.hpp"
#include "library.hpp"
#include "memory.hpp"
#include "read_ahead.hpp"
#include "rtc.hpp"
#include "system.hpp"
#include "threads.hpp"

// The program is linked without lifted code: a function table with a dead thread's clean-up (nothing here),
// a handler for the chains' tests (an rts) and a guest thread that reads the disc, at addresses no game has
// code at.
namespace {
constexpr uint32_t kNothing = 0x8CFF0000u;
void nothing(qilin::rt::Context& c) { c.ret = c.pr; }
constexpr uint32_t kReader = 0x8CFF0100u;
void disc_reader(qilin::rt::Context& c);
}  // namespace
namespace qilin::rt {
extern const FnEntry g_functions[] = {{shinobi::kBuild.thread_cleanup, nothing}, {kNothing, nothing}, {kReader, disc_reader}};
extern const size_t g_function_count = 3;
extern const char g_lifted_sha256[] = "";
}  // namespace qilin::rt

namespace {

namespace rt = qilin::rt;
using shinobi::kBuild;

// QILIN_CLOCK for the run with a fixed clock (shinobi/src/rtc.cpp).
constexpr char kFixedClock[] = "2000-11-30T12:00:00";

int g_failures = 0;
#define CHECK(x)                                                                 \
    do {                                                                         \
        if (!(x)) {                                                              \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #x); \
            ++g_failures;                                                        \
        }                                                                        \
    } while (0)

// Runs `f` and checks it stopped with Unsupported at `pc` (and `value`, unless ~0).
template <class F>
bool stops(F f, uint32_t pc, uint32_t value = ~0u) {
    try {
        f();
    } catch (const rt::Stop& s) {
        if (s.kind == rt::Stop::Unsupported && s.pc == pc && (value == ~0u || s.value == value)) return true;
        std::fprintf(stderr, "  stopped with kind %u at %08X value %08X, not at %08X value %08X\n", static_cast<unsigned>(s.kind), s.pc, s.value,
                     pc, value);
        return false;
    }
    std::fprintf(stderr, "  didn't stop (expected %08X)\n", pc);
    return false;
}

void call(uint32_t native, rt::Context& c) { rt::native_of(native, 0)(c); }

constexpr uint32_t kHeap = 0x8C400000u, kHeapBytes = 0x10000u;

void test_heap() {
    namespace heap = shinobi::heap;
    heap::init(kHeap + 5, kHeapBytes + 31);  // rounded: the start up, the size down
    CHECK(rt::ld32(kBuild.shinobi_data + 0x28u) == kHeap + 32);
    CHECK(heap::free_bytes() == kHeapBytes - 32);
    const uint32_t a = heap::alloc(100), b = heap::alloc(1);
    CHECK(a != 0 && b != 0 && a != b);
    CHECK(a % 32 == 0 && b % 32 == 0);
    CHECK(b < a);  // cut from the top of the free block
    CHECK(heap::free_bytes() == kHeapBytes - 32 - 5 * 32 - 2 * 32);
    heap::release(a);
    heap::release(b);
    CHECK(heap::free_bytes() == kHeapBytes - 32);  // merged back into one block
    heap::release(0);                               // ignored, as the guest ignores it
    // A request within 31 bytes of 4 GB: 0, not a block from the wrapped 32-bit sum.
    CHECK(heap::alloc(0xFFFFFFF0u) == 0);
    CHECK(heap::alloc(kHeapBytes) == 0);  // larger than the heap
    // Freed twice: once while the block is still a free block of its own...
    const uint32_t c = heap::alloc(64), d = heap::alloc(64);
    heap::release(c);
    CHECK(stops([&] { heap::release(c); }, kBuild.natives.free, c));
    // ... and once it has been merged into its neighbour.
    heap::release(d);
    CHECK(stops([&] { heap::release(d); }, kBuild.natives.free, d));
    CHECK(heap::free_bytes() == kHeapBytes - 32);
    // Blocks the allocator never gave out.
    CHECK(stops([] { heap::release(0x8C010000u); }, kBuild.natives.free, 0x8C010000u));  // outside the heap
    const uint32_t e = heap::alloc(64);
    CHECK(stops([&] { heap::release(e + 4); }, kBuild.natives.free, e + 4));  // not on a unit
    heap::release(e);
    // A free list that no longer comes back to where its walk began.
    const uint32_t first = rt::ld32(kBuild.shinobi_data + 0x4u);
    rt::st32(first, first + 32);  // the heap's one free block now links to a word inside itself
    rt::st32(first + 32, first + 32);
    rt::st32(first + 36, 1);
    CHECK(stops([] { (void)heap::free_bytes(); }, kBuild.natives.malloc));
    heap::init(kHeap, kHeapBytes);
}

void test_heap_init_native() {
    rt::Context c;
    c.r[4] = 0x0C000000u, c.r[5] = 0x1000u;  // RAM's uncached view, not where the heap's headers are written
    CHECK(stops([&] { call(kBuild.natives.heap_init, c); }, kBuild.natives.heap_init, 0x0C000000u));
    c.r[4] = 0x8CFFFF00u, c.r[5] = 0x1000u;  // past RAM's end
    CHECK(stops([&] { call(kBuild.natives.heap_init, c); }, kBuild.natives.heap_init, 0x8CFFFF00u));
    c.r[4] = kHeap, c.r[5] = 63;  // too small for a block
    CHECK(stops([&] { call(kBuild.natives.heap_init, c); }, kBuild.natives.heap_init, kHeap));
    c.r[4] = kHeap, c.r[5] = kHeapBytes;
    call(kBuild.natives.heap_init, c);
    CHECK(shinobi::heap::free_bytes() == kHeapBytes - 32);
    c.r[4] = 200;
    call(kBuild.natives.malloc, c);
    CHECK(c.r[0] >= kHeap && c.r[0] < kHeap + kHeapBytes);
    c.r[4] = c.r[0];
    call(kBuild.natives.free, c);
    CHECK(shinobi::heap::free_bytes() == kHeapBytes - 32);
    // Another operations table than the default stops the entry points.
    rt::st32(shinobi::heap::kTablePointer, 0x8C001234u);
    c.r[4] = 16;
    CHECK(stops([&] { call(kBuild.natives.malloc, c); }, kBuild.natives.malloc, 0x8C001234u));
    rt::st32(shinobi::heap::kTablePointer, shinobi::heap::kDefaultTable);
}

void test_chain() {
    rt::Context c;
    // An index chain_add never returns.
    c.r[4] = 0;
    CHECK(stops([&] { call(kBuild.natives.chain_remove, c); }, kBuild.natives.chain_remove, 0));
    c.r[4] = 256;
    CHECK(stops([&] { call(kBuild.natives.chain_remove, c); }, kBuild.natives.chain_remove, 256));
    // An event chain_add doesn't take (a CPU exception code).
    c.r[4] = 0x100, c.r[5] = 0x8C010000u, c.r[6] = 1, c.r[7] = 0;
    CHECK(stops([&] { call(kBuild.natives.chain_add, c); }, kBuild.natives.chain_add, 0x100));
    // A list whose head links a word outside the records: the dispatcher stops rather than
    // calling through it. (Event 0x900's head, 0x1000 after the records.)
    const uint32_t head = kBuild.chain_records + 0x1000u + (0x900u >> 4) * 4;
    rt::st32(head, 0x8C010000u);
    CHECK(stops([&] { call(kBuild.natives.chain_dispatch_900, c); }, kBuild.natives.chain_dispatch_900, 0x8C010000u));
    // A list that loops: record 1 links itself (its handler a native that does nothing).
    const uint32_t record = kBuild.chain_records + 16;
    rt::st32(head, record);
    rt::st32(record, kNothing), rt::st32(record + 4, record);
    CHECK(stops([&] { call(kBuild.natives.chain_dispatch_900, c); }, kBuild.natives.chain_dispatch_900, record));
    rt::st32(head, 0), rt::st32(record + 4, 0);
    // An empty list dispatches nothing, with IMASK 6.
    c.sr = 0;
    call(kBuild.natives.chain_dispatch_900, c);
    CHECK(((c.sr >> 4) & 15u) == 6);
}

void test_clock() {
    rt::Context c;
    constexpr uint32_t kDate = 0x8C500000u;
    c.r[4] = kDate;
    call(kBuild.natives.rtc_get_date, c);
    CHECK(c.r[0] == 0);
    const uint32_t year = rt::ld16(kDate), month = rt::ld8(kDate + 2), day = rt::ld8(kDate + 3);
    if (const char* fixed = std::getenv("QILIN_CLOCK"); fixed && std::strcmp(fixed, kFixedClock) == 0) {
        // The fixed clock (the second run, CMakeLists.txt): the date, its weekday, the moon's
        // age and the kept count all known. 2000-11-30 was a Thursday, 4.7 days after the new
        // moon of 2000-11-25, 18,596 days after 1950-01-01. The clock runs with guest time,
        // from this program's start: well under a minute here.
        CHECK(year == 2000 && month == 11 && day == 30);
        CHECK(rt::ld8(kDate + 4) == 12 && rt::ld8(kDate + 5) == 0 && rt::ld8(kDate + 6) < 30);
        CHECK(rt::ld8(kDate + 7) == 4);
        CHECK(rt::ld8(kDate + 8) == 4);
        CHECK(rt::ld32(kBuild.shinobi_data + 0x34u) == 18596u * 86400u + 12u * 3600u + rt::ld8(kDate + 6));
    } else {
        CHECK(year >= 2024 && year <= 2099);
    }
    CHECK(month >= 1 && month <= 12 && day >= 1 && day <= 31);
    CHECK(rt::ld8(kDate + 4) < 24 && rt::ld8(kDate + 5) < 60 && rt::ld8(kDate + 6) < 60 && rt::ld8(kDate + 7) < 7);
    CHECK(rt::ld8(kDate + 8) < 30);  // the moon's age in days
    // The request flags set: something the port doesn't do stops.
    rt::st32(kBuild.shinobi_data + 0x38u, 1);
    CHECK(stops([&] { call(kBuild.natives.rtc_get_date, c); }, kBuild.natives.rtc_get_date, 1));
    rt::st32(kBuild.shinobi_data + 0x38u, 0);
    if constexpr (kBuild.natives.rtc_date_to_count != 0) {
        // The date back into the count: what get_date kept beside it.
        const uint32_t kept = rt::ld32(kBuild.shinobi_data + 0x34u);
        // The guest's month table (the days before each month), as the image has it.
        static constexpr uint32_t kBefore[12] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
        for (uint32_t k = 0; k < 12; ++k) rt::st32(kBuild.rtc_month_days + 4 * k, kBefore[k]);
        c.r[4] = kDate, c.r[5] = kDate + 16;
        call(kBuild.natives.rtc_date_to_count, c);
        CHECK(rt::ld32(kDate + 16) == kept);
        CHECK(c.r[6] == kept && c.r[7] == 60 && c.r[0] == rt::ld8(kDate + 6));
        // 2000-03-01 00:00:00: 18,322 days after 1950-01-01.
        rt::st16(kDate, 2000), rt::st8(kDate + 2, 3), rt::st8(kDate + 3, 1), rt::st8(kDate + 4, 0), rt::st8(kDate + 5, 0), rt::st8(kDate + 6, 0);
        call(kBuild.natives.rtc_date_to_count, c);
        CHECK(rt::ld32(kDate + 16) == 18322u * 86400u);
        // A month the table hasn't.
        rt::st8(kDate + 2, 13);
        CHECK(stops([&] { call(kBuild.natives.rtc_date_to_count, c); }, kBuild.natives.rtc_date_to_count, 13));
        rt::st8(kDate + 2, 0);
        CHECK(stops([&] { call(kBuild.natives.rtc_date_to_count, c); }, kBuild.natives.rtc_date_to_count, 0));
    }
}

void test_scheduler() {
    rt::Context c;
    constexpr uint32_t kScheduler = 0x8C600000u;
    rt::st32(kScheduler + 0x208u, 11);  // more threads than the scheduler has records for
    c.r[4] = kScheduler;
    CHECK(stops([&] { call(kBuild.natives.thread_scheduler_pass, c); }, kBuild.natives.thread_scheduler_pass, 11));
    // No threads: the tick count goes up and the scheduler before is current again.
    rt::st32(kScheduler + 0x208u, 0), rt::st32(kScheduler + 0x204u, 41);
    rt::st32(kBuild.thread_current, 0x8C123450u);
    call(kBuild.natives.thread_scheduler_pass, c);
    CHECK(rt::ld32(kScheduler + 0x204u) == 42);
    CHECK(rt::ld32(kBuild.thread_current) == 0x8C123450u);
    // A yield outside any guest thread.
    CHECK(stops([&] { call(kBuild.natives.thread_yield, c); }, kBuild.natives.thread_yield, 0));
}

void test_gdrom() {
    rt::Context c;
    // The state of a request never sent: none such.
    for (const uint32_t id : {77u, 0u}) {
        c.r[4] = id, c.r[5] = 0x8C500100u;
        call(kBuild.natives.gd_check_command, c);
        CHECK(c.r[0] == 0 && rt::ld32(0x8C500108u) == 0);
    }
    // Two sent: either is known, in any order.
    uint32_t ids[2];
    for (uint32_t& id : ids) {
        c.r[4] = 24, c.r[5] = 0;
        call(kBuild.natives.gd_send_command, c);
        id = c.r[0];
    }
    for (const uint32_t id : {ids[0], ids[1], ids[0]}) {
        c.r[4] = id, c.r[5] = 0x8C500100u;
        call(kBuild.natives.gd_check_command, c);
        CHECK(c.r[0] == 2);
    }
    // A stream's DMA: gd_send_command takes no stream command, so reaching it stops.
    c.r[4] = 5;
    CHECK(stops([&] { call(kBuild.natives.gd_dma_transfer, c); }, kBuild.natives.gd_dma_transfer, 5));
}

// A drive that drops out while a guest thread reads, and comes back: the read waits for it, tried again on the
// program's main thread (the window's, which alone can ask the player).
constexpr uint32_t kReadTo = 0x8C510000u, kReadCommand = 0x8C500200u;
std::thread::id g_asked_on;
bool g_window_answered = true;  // (Windows) a message to the window, sent by a guest thread as a graphics driver does
#if defined(_WIN32)
HWND g_window = nullptr;
#endif
uint32_t g_read_id = 0;
void test_disc_away() {
    namespace fs = std::filesystem;
    const fs::path folder = fs::temp_directory_path() / ("qilin-disc-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(folder);
    const auto file = [&](const char* name, size_t bytes) {
        std::string data(bytes, '\0');
        for (size_t k = 0; k < bytes; ++k) data[k] = static_cast<char>('a' + k / 2048 % 26);
        std::ofstream(folder / name, std::ios::binary) << data;
    };
    file("1.bin", 4 * 2048), file("2.raw", 4 * 2352), file("3.bin", 64 * 2048);
    std::ofstream(folder / "disc.gdi", std::ios::binary) << "3\n1 0 4 2048 1.bin 0\n2 600 0 2352 2.raw 0\n3 45000 4 2048 3.bin 0\n";
    const auto disc = qilin::gdrom::Disc::open(folder / "disc.gdi");
    CHECK(disc.has_value());
    if (!disc) return void(std::fprintf(stderr, "%s\n", disc.error().c_str()));
    shinobi::insert_disc(*disc);
    fs::rename(folder / "3.bin", folder / "away.bin");
    std::thread back([&] {
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
        fs::rename(folder / "away.bin", folder / "3.bin");
    });
    // {frame address (150 before sector 0), sectors, buffer, 0}
    rt::st32(kReadCommand, 45000 + 150 + 2), rt::st32(kReadCommand + 4, 3), rt::st32(kReadCommand + 8, kReadTo), rt::st32(kReadCommand + 12, 0);
    constexpr uint32_t kScheduler = 0x8C610000u, kThread = kScheduler + 0x210u;
    std::memset(rt::g_mem + kScheduler, 0, 0x1000);
    rt::st32(kScheduler + 0x208u, 1);
    rt::st32(kThread + 12, 1), rt::st32(kThread + 24, 0x8C620000u), rt::st32(kThread + 24 + 8, kReader);
    rt::Context c;
    c.r[4] = kScheduler;
#if defined(_WIN32)
    g_window = CreateWindowExW(0, L"STATIC", L"window", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr);
    CHECK(g_window != nullptr);
#endif
    call(kBuild.natives.thread_scheduler_pass, c);
    CHECK(g_window_answered);
#if defined(_WIN32)
    DestroyWindow(g_window);
#endif
    back.join();
    CHECK(g_read_id != 0 && g_asked_on == std::this_thread::get_id());
    CHECK(rt::ld8(kReadTo) == 'c' && rt::ld8(kReadTo + 3 * 2048 - 1) == 'e');
    for (int pass = 0; pass < 2; ++pass) {  // the thread ends: marked dead, then buried
        rt::st32(kThread + 12, 2 + pass);
        c.r[4] = kScheduler;
        call(kBuild.natives.thread_scheduler_pass, c);
    }
    shinobi::insert_disc(*disc);  // (its files closed)
    std::error_code ec;
    fs::remove_all(folder, ec);
}

void test_library() {
    rt::Context c;
    constexpr uint32_t kFrom = 0x8C700000u, kTo = 0x8C700100u;
    for (uint32_t k = 0; k < 16; ++k) rt::st8(kFrom + k, 0x10 + k);
    // An 8-byte-unit copy: the bytes, fr0/fr1 the last unit, the registers as the guest leaves them.
    c.r[4] = kTo, c.r[5] = kFrom, c.r[6] = 16;
    call(kBuild.natives.copy, c);
    CHECK(std::memcmp(rt::g_mem + kTo, rt::g_mem + kFrom, 16) == 0);
    CHECK(c.r[4] == kTo + 16 && c.r[5] == kFrom + 16 && c.r[6] == 0 && c.t == 1);
    CHECK(rt::bits(c.fr[0]) == rt::ld32(kFrom + 8) && rt::bits(c.fr[1]) == rt::ld32(kFrom + 12));
    // A byte-unit copy: r0 the last byte, sign-extended.
    rt::st8(kFrom + 2, 0x80);
    c.r[4] = kTo + 1, c.r[5] = kFrom, c.r[6] = 3;
    call(kBuild.natives.copy, c);
    CHECK(rt::ld8(kTo + 3) == 0x80 && c.r[0] == 0xFFFFFF80u);
    // A count of 0 would wrap the guest's loop.
    c.r[4] = kTo, c.r[5] = kFrom, c.r[6] = 0;
    CHECK(stops([&] { call(kBuild.natives.copy, c); }, kBuild.natives.copy, 0));
    c.r[4] = kTo, c.r[5] = 0;
    CHECK(stops([&] { call(kBuild.natives.clear, c); }, kBuild.natives.clear, 0));
    // A clear in 2-byte units.
    c.r[4] = kTo + 2, c.r[5] = 6;
    call(kBuild.natives.clear, c);
    CHECK(rt::ld16(kTo + 2) == 0 && rt::ld32(kTo + 4) == 0 && rt::ld8(kTo + 1) == 0x10);
    CHECK(c.r[4] == kTo + 8 && c.r[5] == 0 && c.r[0] == 0);
    // memclr leaves fr0/fr1 zero only when it would take the store queues' path.
    c.fr[0] = c.fr[1] = 1.0f;
    c.r[4] = kTo + 1, c.r[5] = 40;  // 31 to the boundary, then 9: no whole block
    call(kBuild.natives.memclr, c);
    CHECK(c.fr[0] == 1.0f && c.r[0] == kTo + 1);
    c.r[4] = kTo, c.r[5] = 64;
    call(kBuild.natives.memclr, c);
    CHECK(c.fr[0] == 0.0f && c.fr[1] == 0.0f);
    // memset with a non-zero byte keeps fpul as r8 on that path.
    c.r[4] = kTo, c.r[5] = 0x1AB, c.r[6] = 64, c.r[8] = 0x12345678u, c.fpul = 0;
    call(kBuild.natives.memset, c);
    CHECK(rt::ld8(kTo + 63) == 0xAB && c.fpul == 0x12345678u);
    // The sound mode can't be set without a work area, nor to anything but 0 and 1.
    rt::st32(kBuild.work_area, 0);
    c.r[4] = 1;
    call(kBuild.natives.set_sound_mode, c);
    CHECK(c.r[0] == 0xFFFFFFFFu);
    c.r[4] = 0x8C710000u;
    call(kBuild.natives.set_work_area, c);
    c.r[4] = 2;
    call(kBuild.natives.set_sound_mode, c);
    CHECK(c.r[0] == 0xFFFFFFFFu);
    c.r[4] = 1;
    call(kBuild.natives.set_sound_mode, c);
    CHECK(c.r[0] == 0 && rt::ld8(0x8C00007Eu) == 1);
    c.r[4] = kTo;
    call(kBuild.natives.sound_mode, c);
    CHECK(c.r[0] == 0 && rt::ld32(kTo) == 1);
    c.r[4] = 0;
    call(kBuild.natives.language, c);
    CHECK(c.r[0] == 0xFFFFFFFFu);  // a null r4
    shinobi::set_console(3, true);
    c.r[4] = kTo;
    call(kBuild.natives.language, c);
    CHECK(rt::ld32(kTo) == 3);
}

// The disc's next sectors read ahead: what is ready is given, a part too; a failure is given as nothing,
// and not tried again until another place is asked for.
void test_read_ahead() {
    using shinobi::ReadAhead;
    std::atomic<int> reads{0}, bad{0};
    ReadAhead ahead([&](uint32_t sector, uint32_t count, uint8_t* out) {
        ++reads;
        if (sector >= 9000) return ++bad, false;
        for (uint32_t k = 0; k < count; ++k) std::memset(out + size_t{k} * ReadAhead::kSector, int((sector + k) & 0xFF), ReadAhead::kSector);
        return true;
    });
    std::vector<uint8_t> out(size_t{8} * ReadAhead::kSector);
    CHECK(ahead.copy(100, 4, out.data()) == 0);  // nothing is ready before it is asked for
    ahead.request(100, 6);
    const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(10);
    uint32_t got = 0;
    while ((got = ahead.copy(100, 4, out.data())) == 0 && std::chrono::steady_clock::now() < until) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    CHECK(got == 4 && out[0] == 100 && out[size_t{4} * ReadAhead::kSector - 1] == 103);  // the sectors asked for
    CHECK(ahead.copy(104, 8, out.data()) == 2 && out[0] == 104 && out[ReadAhead::kSector] == 105);  // as many as are ready
    CHECK(ahead.copy(106, 1, out.data()) == 0 && ahead.copy(99, 1, out.data()) == 0);  // none outside them
    ahead.request(102, 8);
    CHECK(ahead.copy(102, 1, out.data()) == 1 && reads == 1);  // what is ready isn't read again
    ahead.request(9000, 4);
    while (bad == 0 && std::chrono::steady_clock::now() < until) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    ahead.request(9001, 4);
    CHECK(ahead.copy(9000, 1, out.data()) == 0 && bad == 1);  // a failed read gives nothing and isn't tried again there
}

// The menu backdrop's ring (issue #9): the last of its 36 wedges ends on the points the first began
// with, not 16 angle units short; every other vertex goes to the store queue as the game made it.
void test_backdrop() {
    constexpr uint32_t kVertex = 0x8C500000u, kCentre = 0x8C500020u, kFrame = 0x8C500040u;
    constexpr uint32_t kQueue = 0x8C500100u;  // (RAM in the store queue's place, to read back what is sent)
    rt::st32(kVertex + 4, rt::bits(700.0f)), rt::st32(kVertex + 8, rt::bits(239.0f)), rt::st32(kVertex + 12, rt::bits(0.5f));
    rt::st32(kCentre, rt::bits(320.0f)), rt::st32(kCentre + 4, rt::bits(240.0f));
    rt::st32(kFrame, rt::bits(100.0f)), rt::st32(kFrame + 4, rt::bits(400.0f));  // the inner and outer radii
    const auto sent = [&](uint32_t pr, uint32_t wedges_left, float x, float y) {
        rt::Context c;
        c.r[4] = kVertex, c.r[5] = 0xFF123456u, c.r[6] = 0xE0000000u, c.r[9] = kCentre, c.r[10] = wedges_left;
        c.r[14] = kQueue, c.r[15] = kFrame, c.pr = pr;
        call(kBuild.natives.submit_colour_vertex, c);
        return c.r[0] == rt::bits(x) && c.r[5] == rt::bits(y) && c.r[4] == rt::bits(0.5f) && c.r[7] == kQueue && c.r[14] == kQueue + 32 &&
               rt::ld32(kQueue) == 0xE0000000u && rt::ld32(kQueue + 4) == rt::bits(x) && rt::ld32(kQueue + 8) == rt::bits(y) &&
               rt::ld32(kQueue + 12) == rt::bits(0.5f) && rt::ld32(kQueue + 24) == 0xFF123456u;
    };
    CHECK(sent(kBuild.backdrop_outer_edge, 1, 720.0f, 240.0f));
    CHECK(sent(kBuild.backdrop_inner_edge, 1, 420.0f, 240.0f));
    CHECK(sent(kBuild.backdrop_outer_edge, 2, 700.0f, 239.0f));
    CHECK(sent(kBuild.backdrop_inner_edge, 36, 700.0f, 239.0f));
    CHECK(sent(kBuild.game_main, 1, 700.0f, 239.0f));
}

// A null pointer leads to the boot ROM (reads 0, writes dropped); past its 2 MB the bus still stops.
void test_null_pointers() {
    shinobi::map_boot_rom();
    const auto passes = [](uint32_t a) {
        try {
            for (const unsigned n : {1u, 2u, 4u}) {
                rt::bus_write(a & ~3u, 0x12345678u, n);
                if (rt::bus_read(a & ~3u, n) != 0) return false;
            }
        } catch (const rt::Stop&) {
            return false;
        }
        return true;
    };
    for (const uint32_t a : {0u, 0x5Du, 0x001FFFFCu, 0x80000000u, 0xA0000010u}) CHECK(passes(a));
    CHECK(!passes(0x00200000u) && !passes(0x02000000u));
}

// Toy Racer's online menu choice: the answer is the game's own "no", not a stop.
void test_online_choice() {
    if (kBuild.natives.submit_colour_vertex != 0x8C0677A0u) return;
    rt::Context c;
    c.r[0] = 1;
    call(0x8C011860u, c);
    CHECK(c.r[0] == 0);
}

void read_disc_once(rt::Context& c) {
#if defined(_WIN32)
    DWORD_PTR length = 0;
    g_window_answered = SendMessageTimeoutW(g_window, WM_GETTEXTLENGTH, 0, 0, SMTO_NORMAL, 3000, &length) != 0 && length == 6;
#endif
    shinobi::on_main_thread([] { g_asked_on = std::this_thread::get_id(); });
    c.r[4] = 16, c.r[5] = kReadCommand;
    call(kBuild.natives.gd_send_command, c);
    g_read_id = c.r[0];
    c.r[4] = 0xFFFFFFFFu;  // until woken: never
    call(kBuild.natives.thread_yield, c);
}

}  // namespace

namespace {
void disc_reader(qilin::rt::Context& c) {
    const uint32_t back = c.pr;
    read_disc_once(c);
    c.pr = back, c.ret = back;
}
}  // namespace

int main() {
    rt::GuestMemory memory;
    if (!memory.ok()) {
        std::fprintf(stderr, "shinobi_test: cannot map guest RAM: %s\n", memory.error());
        return 1;
    }
    rt::g_mem = memory.base();
#ifdef QILIN_CHECKED_MEMORY
    rt::g_regions[0] = {0x8C000000u, 0x8D000000u};
    rt::g_region_count = 1;
#endif
    shinobi::provide_library();
    shinobi::provide_chain();
    shinobi::provide_rtc();
    shinobi::provide_threads();
    shinobi::provide_gdrom_bios();
    shinobi::provide_game_natives();
    test_heap();
    test_heap_init_native();
    test_chain();
    test_clock();
    test_scheduler();
    test_gdrom();
    test_disc_away();
    test_read_ahead();
    test_library();
    test_backdrop();
    test_null_pointers();
    test_online_choice();
    if (g_failures) {
        std::fprintf(stderr, "shinobi_test: %d failed\n", g_failures);
        return 1;
    }
    std::printf("shinobi_test: all passed\n");
    return 0;
}
