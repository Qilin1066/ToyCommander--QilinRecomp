// qilin_calltree: every generated program (whole call trees, lifted as the
// game build lifts them), run lifted and on the reference interpreter
// (difftest/ref.cpp) from the same random states. At the end the registers,
// T, S, Q, M, MACH, MACL, GBR, PR, FPUL, FPSCR, both FPU banks, where the
// code returned to, any stop, the data window, the stack and the device's
// bytes must all agree.
//
// Lifted code runs with checked memory, RAM's other views and the device
// through the bus, and on some runs an interrupt at every backward branch
// whose service changes the whole context and the stack below r15 (an
// interrupt's return puts the context back, so nothing may show).
#include <algorithm>
#include <bit>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <format>
#include <random>
#include <string>
#include <vector>

#include "bus.hpp"
#include "cases.hpp"
#include "decoder.hpp"
#include "functions.hpp"
#include "guest.hpp"
#include "lift_programs.hpp"
#include "ref.hpp"

using namespace qilin;
using calltree::kWin;
using calltree::kWinSize;

namespace qilin::rt {
extern const FnEntry g_functions[];
extern const size_t g_function_count;
}  // namespace qilin::rt

namespace {

constexpr uint32_t kLo = 0x8C000000u, kSize = 0x00800000u;
constexpr uint32_t kReturn = 0xDEAD0000u;
constexpr int kTrials = 12, kHandTrials = 48;

uint8_t g_device[calltree::kDeviceSize];
uint32_t device_read(uint32_t a, unsigned n) {
    uint32_t v = 0;
    for (unsigned k = 0; k < n; ++k) v |= uint32_t(g_device[a - calltree::kDevice + k]) << (8 * k);
    return v;
}
void device_write(uint32_t a, uint32_t v, unsigned n) {
    for (unsigned k = 0; k < n; ++k) g_device[a - calltree::kDevice + k] = static_cast<uint8_t>(v >> (8 * k));
}

std::mt19937 g_rng(23122026);
uint32_t u32() { return static_cast<uint32_t>(g_rng()); }
uint32_t value() {
    static const uint32_t special[] = {0, 1, 2, 31, 32, 33, 0x7FFFFFFFu, 0x80000000u, 0xFFFFFFFFu, 0xFFFFFFFEu, 0x8000u, 0xFFFF8000u, 0xFFu, 0x80u};
    return g_rng() % 4 == 0 ? special[g_rng() % std::size(special)] : u32();
}
// FPU registers: ordinary magnitudes, zeros, infinities, denormals and raw
// bits, but no NaN (only the host's default NaN then appears, the same on
// both sides, whichever operand order the host compiler picked).
uint32_t fvalue() {
    static const uint32_t special[] = {0, 0x80000000u, 0x3F800000u, 0xBF800000u, 0x7F800000u, 0xFF800000u, 0x00000001u,
                                       0x807FFFFFu, 0x00800000u, 0x7F7FFFFFu, 0x4F000000u, 0xCF000000u, 0x3F000000u};
    for (;;) {
        uint32_t v;
        switch (g_rng() % 6) {
        case 0: v = special[g_rng() % std::size(special)]; break;
        case 1: v = u32(); break;
        default: v = (u32() & 0x807FFFFFu) | (127u - 20u + u32() % 41u) << 23; break;
        }
        if ((v & 0x7F800000u) != 0x7F800000u || !(v & 0x7FFFFFu)) return v;
    }
}

bool is_nan(uint32_t v) { return (v & 0x7F800000u) == 0x7F800000u && (v & 0x7FFFFFu); }

// The interrupt: changes everything the context holds and the stack below
// r15, and asks to come again at the next backward branch.
void scramble(rt::Context& c) {
    for (uint32_t& r : c.r) r = u32();
    c.pr = u32(), c.gbr = u32(), c.mach = u32(), c.macl = u32(), c.fpul = u32(), c.ret = u32();
    c.t = c.s = c.q = c.m = 1;
    c.fpscr ^= rt::kFpscrSZ | (1u << 19);
    for (float& f : c.fr) f = std::bit_cast<float>(u32());
    for (float& f : c.xf) f = std::bit_cast<float>(u32());
    rt::g_irq_pending.store(true, std::memory_order_relaxed);
}
void service(rt::Context& c) {
    for (uint32_t a = c.r[15] - 64; a < c.r[15]; ++a) rt::st8(a, u32());  // the handler's frame
    scramble(c);
}

const char* kKind[] = {"returned", "memory", "bad jump", "bad return", "trap", "not lifted", "unsupported", "unregistered", "error", "hang", "footprint"};
const char* kind_name(int k) { return k >= 0 && k < static_cast<int>(std::size(kKind)) ? kKind[k] : "?"; }

}  // namespace

int main() {
    std::vector<uint8_t> mem_a(kSize), mem_b(kSize);
    const uint32_t image_end = test::kBase + calltree::kImageWords * 2;
    std::memcpy(mem_a.data() + (test::kBase - kLo), calltree::kImage, calltree::kImageWords * 2);
    std::memcpy(mem_b.data() + (test::kBase - kLo), calltree::kImage, calltree::kImageWords * 2);
    rt::g_mem = reinterpret_cast<uint8_t*>(reinterpret_cast<uintptr_t>(mem_a.data()) - kLo);
    rt::g_regions[0] = {test::kBase, image_end};
    rt::g_regions[1] = {kWin, kWin + kWinSize};
    rt::g_region_count = 2;
    rt::map({calltree::kDevice, calltree::kDevice + calltree::kDeviceSize, "calltree device", device_read, device_write, nullptr});
    rt::host_fp_setup();
    const auto is_function = [](uint32_t a) {
        const rt::FnEntry* end = rt::g_functions + rt::g_function_count;
        const rt::FnEntry* it = std::lower_bound(rt::g_functions, end, a, [](const rt::FnEntry& e, uint32_t x) { return e.addr < x; });
        return it != end && it->addr == a;
    };
    const auto is_code = [](uint32_t a) { return std::binary_search(calltree::kLocalTargets, calltree::kLocalTargets + calltree::kLocalTargetCount, a); };
    // RAM's views as the bus decodes them, and the device, onto the reference's memory.
    const auto translate = [](uint32_t a) {
        if (a >= 0xE0000000u) return a;
        const uint32_t phys = a & 0x1FFFFFFFu;
        if ((phys & 0x1C000000u) == 0x0C000000u) return kLo | (phys & 0x00FFFFFFu);
        if (phys >= calltree::kDevice && phys < calltree::kDevice + calltree::kDeviceSize) return calltree::kDeviceShadow + (phys - calltree::kDevice);
        return a;
    };
    // CALLTREE_DEBUG=<program>:<trial>: that run's states and the reference's every step.
    int debug_program = -1, debug_trial = -1;
    if (const char* d = std::getenv("CALLTREE_DEBUG")) std::sscanf(d, "%d:%d", &debug_program, &debug_trial);
    bool tracing = false;
    const auto dump = [](const char* what, const uint32_t* r, uint32_t pr, uint32_t t, uint32_t fpscr, uint32_t fpul, const uint32_t* fr, const uint32_t* xf) {
        std::printf("%s:", what);
        for (int i = 0; i < 16; ++i) std::printf(" r%d=%08X", i, r[i]);
        std::printf(" pr=%08X t=%u fpscr=%08X fpul=%08X\n ", pr, t, fpscr, fpul);
        for (int i = 0; i < 16; ++i) std::printf(" fr%d=%08X", i, fr[i]);
        std::printf("\n ");
        for (int i = 0; i < 16; ++i) std::printf(" xf%d=%08X", i, xf[i]);
        std::printf("\n");
    };
    ref::Machine machine{mem_b.data(),
                               kLo,
                               kSize,
                               [&](uint32_t a, uint32_t n) {
                                   return (a >= test::kBase && uint64_t(a) + n <= image_end) || (a >= kWin && uint64_t(a) + n <= kWin + kWinSize);
                               },
                               is_function,
                               is_code,
                               translate,
                               kReturn,
                               {}};
    machine.trace = [&](uint32_t pc, const ref::State& st) {
        if (!tracing) return;
        const sh4::Insn in = sh4::decode(static_cast<uint16_t>(mem_b[pc - kLo] | mem_b[pc - kLo + 1] << 8));
        std::printf("  %08X %-28s", pc, sh4::disasm(in, pc).c_str());
        for (int i = 0; i < 16; ++i) std::printf(" %08X", st.fr[i]);
        std::printf(" fpscr=%08X r0=%08X t=%u\n", st.fpscr, st.r[0], st.t);
    };
    std::vector<uint8_t> window(kWinSize);
    unsigned failures = 0, runs = 0, shown = 0, irq_runs = 0, functions = 0, stops = 0, ambiguous = 0;
    for (uint32_t k = 0; k < calltree::kProgramCount; ++k) {
        const calltree::Program& p = calltree::kPrograms[k];
        functions += p.functions;
        const int trials = p.hand ? kHandTrials : kTrials;
        for (int trial = 0; trial < trials; ++trial, ++runs) {
            ref::State s;
            for (uint32_t& r : s.r) r = value();
            s.r[15] = calltree::kStackTop;
            if (p.hand && trial % 2 == 0) s.r[4] = u32() % 12, s.r[5] = u32() % 3;  // small arguments the hand-written ones count with
            s.pr = kReturn, s.gbr = calltree::kData + (u32() % 0x800u & ~3u), s.mach = value(), s.macl = value(), s.fpul = value();
            s.t = u32() & 1, s.s = trial % 4 == 0 ? 1u : 0u, s.q = u32() & 1, s.m = u32() & 1;
            s.sr = 0x40000000u | (u32() & 0x000000F0u);
            for (uint32_t& f : s.fr) f = fvalue();
            for (uint32_t& f : s.xf) f = fvalue();
            for (uint8_t& b : window) b = static_cast<uint8_t>(g_rng());
            std::memcpy(mem_a.data() + (kWin - kLo), window.data(), kWinSize);
            std::memcpy(mem_b.data() + (kWin - kLo), window.data(), kWinSize);
            std::memcpy(g_device, window.data() + (calltree::kDeviceShadow - kWin), sizeof g_device);
            const bool irq = trial % 3 == 2;
            tracing = static_cast<int>(k) == debug_program && trial == debug_trial;
            if (tracing) dump("start", s.r, s.pr, s.t, s.fpscr, s.fpul, s.fr, s.xf);
            irq_runs += irq;

            rt::Context c;
            std::memcpy(c.r, s.r, sizeof c.r);
            c.pr = s.pr, c.gbr = s.gbr, c.mach = s.mach, c.macl = s.macl, c.t = s.t, c.s = s.s, c.q = s.q, c.m = s.m, c.fpul = s.fpul, c.fpscr = s.fpscr, c.sr = s.sr;
            for (int i = 0; i < 16; ++i) c.fr[i] = std::bit_cast<float>(s.fr[i]), c.xf[i] = std::bit_cast<float>(s.xf[i]);
            rt::g_irq_service = irq ? service : nullptr;
            rt::g_irq_pending.store(irq, std::memory_order_relaxed);
            ref::Outcome lifted{ref::Outcome::returned, 0, 0, {}};
            int lifted_kind = 0;
            try {
                rt::call(c, p.entry, 0);
                lifted.value = c.ret;
            } catch (const rt::Stop& st) {
                lifted_kind = static_cast<int>(st.kind) + (st.kind <= rt::Stop::Unregistered ? 1 : 2);
                lifted = {st.kind <= rt::Stop::Unregistered ? static_cast<ref::Outcome::Kind>(st.kind + 1) : ref::Outcome::error, st.pc, st.value, {}};
            }
            rt::g_irq_service = nullptr;
            rt::g_irq_pending.store(false, std::memory_order_relaxed);
            const ref::Outcome want = ref::run(s, machine, p.entry, 400000);
            stops += want.kind != ref::Outcome::returned;

            if (tracing) {
                uint32_t fr[16], xf[16];
                for (int i = 0; i < 16; ++i) fr[i] = std::bit_cast<uint32_t>(c.fr[i]), xf[i] = std::bit_cast<uint32_t>(c.xf[i]);
                dump("lifted", c.r, c.pr, c.t, c.fpscr, c.fpul, fr, xf);
                dump("reference", s.r, s.pr, s.t, s.fpscr, s.fpul, s.fr, s.xf);
                tracing = false;
            }
            std::string diff;
            const auto cmp = [&](const std::string& what, uint32_t got, uint32_t expected) {
                if (got != expected) diff += std::format(" {}={:08X}/{:08X}", what, got, expected);
            };
            // FPU arithmetic on two NaNs: the result's bits are the host's choice, and
            // they go on into memory and integer registers. Not compared.
            if (s.nan_operands && want.kind != ref::Outcome::error) {
                ++ambiguous;
                continue;
            }
            if (want.kind == ref::Outcome::error) diff += std::format(" reference error at {:08X}: {}", want.pc, want.why);
            if (lifted.kind != want.kind || lifted_kind > 8)
                diff += std::format(" outcome={}/{} (at {:08X}/{:08X}, value {:08X}/{:08X})", kind_name(lifted_kind), kind_name(want.kind), lifted.pc, want.pc,
                                    lifted.value, want.value);
            else if (lifted.kind != ref::Outcome::returned) cmp("stop pc", lifted.pc, want.pc), cmp("stop value", lifted.value, want.value);
            else cmp("returned to", lifted.value, want.value);
            if (lifted.kind == want.kind && want.kind == ref::Outcome::returned) {
                for (int i = 0; i < 16; ++i) cmp(std::format("r{}", i), c.r[i], s.r[i]);
                cmp("pr", c.pr, s.pr), cmp("gbr", c.gbr, s.gbr), cmp("mach", c.mach, s.mach), cmp("macl", c.macl, s.macl);
                cmp("t", c.t, s.t), cmp("s", c.s, s.s), cmp("q", c.q, s.q), cmp("m", c.m, s.m), cmp("fpscr", c.fpscr, s.fpscr), cmp("sr", c.sr, s.sr);
                const auto fcmp = [&](const std::string& what, uint32_t got, uint32_t expected) {
                    if (is_nan(got) && is_nan(expected)) return;
                    cmp(what, got, expected);
                };
                fcmp("fpul", c.fpul, s.fpul);
                for (int i = 0; i < 16; ++i)
                    fcmp(std::format("fr{}", i), std::bit_cast<uint32_t>(c.fr[i]), s.fr[i]), fcmp(std::format("xf{}", i), std::bit_cast<uint32_t>(c.xf[i]), s.xf[i]);
                // The window: data and the stack (but below the stack pointer where an interrupt wrote), and the device.
                for (uint32_t a = 0; a < kWinSize; ++a) {
                    const uint32_t at = kWin + a;
                    if (at >= calltree::kDeviceShadow && at < calltree::kDeviceShadow + calltree::kDeviceSize) continue;
                    if (irq && at >= calltree::kData + calltree::kDataSize && at < calltree::kStackTop) continue;
                    const uint8_t x = mem_a[at - kLo], y = mem_b[at - kLo];
                    if (x != y) {
                        diff += std::format(" mem[{:08X}]={:02X}/{:02X}", at, x, y);
                        break;
                    }
                }
                for (uint32_t a = 0; a < calltree::kDeviceSize; ++a)
                    if (g_device[a] != mem_b[calltree::kDeviceShadow - kLo + a]) {
                        diff += std::format(" device[{:02X}]={:02X}/{:02X}", a, g_device[a], mem_b[calltree::kDeviceShadow - kLo + a]);
                        break;
                    }
            }
            if (!diff.empty()) {
                ++failures;
                if (shown++ < 30) std::printf("MISMATCH program %u (%s, %08X) trial %d%s:%s\n", k, p.name, p.entry, trial, irq ? " (interrupts)" : "", diff.c_str());
            }
        }
    }
    std::printf("calltree: %u programs (%u functions), %u runs (%u with interrupts), %u of them ending at a stop, %u not compared "
                "(FPU arithmetic on two NaNs); %u mismatches\n",
                calltree::kProgramCount, functions, runs, irq_runs, stops, ambiguous, failures);
    // The programs are made to return: more than a few stops is the test gone wrong.
    if (stops * 20 > runs || ambiguous * 10 > runs) {
        std::printf("calltree: too many runs end at a stop or aren't compared\n");
        return 1;
    }
    return failures ? 1 : 0;
}
