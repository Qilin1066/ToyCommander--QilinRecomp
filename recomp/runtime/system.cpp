// Runtime code: no std::format.
#include "system.hpp"

#include <algorithm>
#include <atomic>
#include <bit>
#include <cstdarg>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace qilin::rt {

namespace {

std::vector<Provided>& registry() {
    static std::vector<Provided> r;  // sorted by entry
    return r;
}

constexpr uint32_t kHostReturn = 0xFFFFFFF0u;  // where call_guest's calls return: no guest code is there

const char* kind_name(Stop::Kind k) {
    switch (k) {
    case Stop::Memory: return "an access to an address nothing handles (no RAM, no device)";
    case Stop::BadJump: return "a jump or call to an address with no function";
    case Stop::BadReturn: return "a return to an unexpected address";
    case Stop::Trap: return "a trap";
    case Stop::NotLifted: return "a function that isn't lifted";
    case Stop::Unsupported: return "an operation the port doesn't support";
    case Stop::Unregistered: return "a replaced function with no native code yet";
    case Stop::Hang: return "the game's own stop: a branch to itself (its fatal-error loop)";
    case Stop::Footprint: return "a native changed a register outside its footprint (tools/check/native_footprints.py)";
    }
    return "?";
}

}  // namespace

void provide(std::span<const Provided> natives) {
    auto& r = registry();
    r.insert(r.end(), natives.begin(), natives.end());
    std::sort(r.begin(), r.end(), [](const Provided& a, const Provided& b) { return a.entry < b.entry; });
    for (size_t i = 1; i < r.size(); ++i)
        if (r[i - 1].entry == r[i].entry) fatal("%08X has native code twice (%s, %s)", r[i].entry, r[i - 1].name, r[i].name);
}

const char* native_name(uint32_t entry) {
    const auto& r = registry();
    const auto it = std::lower_bound(r.begin(), r.end(), entry, [](const Provided& p, uint32_t a) { return p.entry < a; });
    return it != r.end() && it->entry == entry ? it->name : nullptr;
}

Fn native_of(uint32_t fn, uint32_t from) {
    const auto& r = registry();
    const auto it = std::lower_bound(r.begin(), r.end(), fn, [](const Provided& p, uint32_t a) { return p.entry < a; });
    if (it == r.end() || it->entry != fn) unregistered(fn, from);
    return it->fn;
}

void replaced(Context& c, uint32_t fn) { run_native(c, native_of(fn, c.pr)); }

namespace {
// The registers lifted code keeps in locals, as the lifter's RegSet numbers them.
struct Locals {
    uint32_t r[16], named[9], fr[16];  // named: T PR GBR MACH MACL S Q M FPUL; fr as bits (NaNs too)
};
Locals locals_of(const Context& c) {
    Locals l;
    std::memcpy(l.r, c.r, sizeof l.r);
    const uint32_t named[9] = {c.t, c.pr, c.gbr, c.mach, c.macl, c.s, c.q, c.m, c.fpul};
    std::memcpy(l.named, named, sizeof named);
    std::memcpy(l.fr, c.fr, sizeof l.fr);
    return l;
}
}  // namespace

void replaced_within(Context& c, uint32_t fn, uint64_t regs) { run_native_checked(c, native_of(fn, c.pr), fn, regs); }

void run_native_checked(Context& c, Fn f, uint32_t fn, uint64_t regs) {
    const Locals before = locals_of(c);
    run_native(c, f);
    const Locals after = locals_of(c);
    // Which changed, as a RegSet, without a branch a register; then one test.
    uint64_t changed = 0;
    for (unsigned n = 0; n < 16; ++n) changed |= uint64_t{after.r[n] != before.r[n]} << n;
    for (unsigned n = 0; n < 9; ++n) changed |= uint64_t{after.named[n] != before.named[n]} << (16 + n);
    for (unsigned n = 0; n < 16; ++n) changed |= uint64_t{after.fr[n] != before.fr[n]} << (32 + n);
    if (const uint64_t outside = changed & ~regs) [[unlikely]]
        throw Stop{Stop::Footprint, fn, static_cast<uint32_t>(std::countr_zero(outside))};
}

uint32_t function_containing(uint32_t address) {
    const FnEntry* end = g_functions + g_function_count;
    const FnEntry* it = std::upper_bound(g_functions, end, address, [](uint32_t a, const FnEntry& e) { return a < e.addr; });
    return it == g_functions ? 0 : (it - 1)->addr;
}

void call_guest(Context& c, uint32_t entry) {
    const uint32_t saved = c.pr;
    c.pr = kHostReturn;
    call(c, entry, kHostReturn);
    if (c.ret != kHostReturn) bad_return(entry, c.ret);
    c.pr = saved;
}

void report(std::FILE* out, const Stop& s, const Context* c) {
    write_build_line(out);
    std::fprintf(out, "stopped: %s\n", kind_name(s.kind));
    switch (s.kind) {
    case Stop::Unregistered:
    case Stop::NotLifted:
        std::fprintf(out, "  function fn_%08X", s.pc);
        if (s.kind == Stop::Unregistered) {
            if (s.value == kHostReturn) std::fprintf(out, ", called by the runtime");
            else std::fprintf(out, ", called with the return address %08X (in fn_%08X)", s.value, function_containing(s.value));
        }
        std::fprintf(out, "\n");
        break;
    default:
        std::fprintf(out, "  at %08X (in fn_%08X), value %08X\n", s.pc, function_containing(s.pc), s.value);
        break;
    }
    if (c) {
        for (int i = 0; i < 16; ++i) std::fprintf(out, "  r%-2d %08X%s", i, c->r[i], i % 4 == 3 ? "\n" : "");
        if (c->pr == kHostReturn) std::fprintf(out, "  pr  %08X (the runtime)", c->pr);
        else std::fprintf(out, "  pr  %08X (in fn_%08X)", c->pr, function_containing(c->pr));
        std::fprintf(out, "  gbr %08X  sr %08X  t %u  fpscr %08X  fpul %08X\n", c->gbr, c->sr, c->t, c->fpscr, c->fpul);
    }
    write_report_note(out);
}

namespace {
// A word that is a return address: the instruction 4 bytes before it is a
// call (jsr, bsr, bsrf) in a function of the table.
bool return_address(uint32_t v) {
    // Inside the program's code: from its first function to its last (plus that one's length, at most).
    if (v & 1u || g_function_count == 0 || v < g_functions[0].addr + 4 || v > g_functions[g_function_count - 1].addr + 0x1000u) return false;
    if (function_containing(v - 4) != function_containing(v)) return false;
    uint16_t w;
    std::memcpy(&w, g_mem + (v - 4), 2);
    return (w & 0xF0FFu) == 0x400Bu || (w & 0xF000u) == 0xB000u || (w & 0xF0FFu) == 0x0003u;
}
}  // namespace

void backtrace(std::FILE* out, const Context& c, uint32_t stack_top, unsigned most) {
    // SHC keeps no frame chain; every function that calls saves PR on the
    // stack, so the return addresses there are the call chain (with the odd
    // stale one from an earlier call).
    std::fprintf(out, "  called from (return addresses on the stack, innermost first):\n");
    unsigned shown = 0;
    for (uint32_t a = c.r[15] & ~3u; a + 4 <= stack_top && shown < most; a += 4) {
        if (!in_ram(a, 4)) break;  // the stack pointer outside RAM: nothing more to read
        uint32_t v;
        std::memcpy(&v, g_mem + a, 4);
        if (!return_address(v)) continue;
        std::fprintf(out, "    %08X: %08X (in fn_%08X)\n", a, v, function_containing(v));
        ++shown;
    }
}

namespace {
void (*g_show_fatal)(const char*) = nullptr;
std::atomic<std::FILE*> g_log_file{nullptr};
const char* g_build_line = nullptr;
const char* g_report_note = nullptr;
}

void on_fatal(void (*show)(const char* message)) { g_show_fatal = show; }
std::atomic<void (*)()> g_before_end{nullptr};
void on_end(void (*before_end)()) { g_before_end = before_end; }

void set_log_file(std::FILE* file) { g_log_file.store(file, std::memory_order_release); }
std::FILE* log_file() { return g_log_file.load(std::memory_order_acquire); }

void set_build_line(const char* line) { g_build_line = line; }
void set_report_note(const char* note) { g_report_note = note; }
void write_report_note(std::FILE* out) {
    if (g_report_note) std::fprintf(out, "%s\n", g_report_note);
}
void write_build_line(std::FILE* out) {
    if (g_build_line) std::fprintf(out, "%s\n", g_build_line);
}

void fatal(const char* format, ...) {
    va_list args;
    va_start(args, format);
    char text[1024] = "";
    if (g_show_fatal) {
        va_list again;
        va_copy(again, args);
        std::vsnprintf(text, sizeof text, format, again);
        va_end(again);
    }
    if (std::FILE* f = log_file()) {
        va_list again;
        va_copy(again, args);
        write_build_line(f);
        std::fputs("qilin_run: ", f);
        std::vfprintf(f, format, again);
        std::fputc('\n', f);
        write_report_note(f);
        va_end(again);
    }
    write_build_line(stderr);
    std::fputs("qilin_run: ", stderr);
    std::vfprintf(stderr, format, args);
    std::fputc('\n', stderr);
    write_report_note(stderr);
    va_end(args);
    if (g_show_fatal) {
        std::fflush(nullptr);
        g_show_fatal(text);
    }
    end(3);
}

void end(int code) {
    // (Once: a second end, from the hook or another thread's stop, doesn't run it again.)
    if (void (*before_end)() = g_before_end.exchange(nullptr)) before_end();
    std::fflush(nullptr);
    std::_Exit(code);
}

void log(const char* format, ...) {
    va_list args;
    va_start(args, format);
    if (std::FILE* f = log_file()) {
        va_list again;
        va_copy(again, args);
        std::vfprintf(f, format, again);
        std::fputc('\n', f);
        va_end(again);
    }
    std::vfprintf(stderr, format, args);
    std::fputc('\n', stderr);
    va_end(args);
}

}  // namespace qilin::rt
