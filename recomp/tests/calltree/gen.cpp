// qilin_calltree_gen: the whole-call-tree differential test's programs,
// lifted at build time the way the game build lifts (write_lifted: every
// function lifted unlinked, the footprints of the call graph, each direct
// call linked to its callee's).
//
// A program is a few functions calling one another: bsr, jsr through the
// literal pool, bsrf by an offset, tail calls by bra and jmp, each with an
// instruction in its delay slot; PR and the registers r8-r13 a function uses
// saved on the stack and restored (the last restore in rts's delay slot or a
// tail call's); branches, if/else, loops (with calls in them), SHC's braf
// switch; loads and stores of every size and addressing form, through RAM's
// other views and a device on the bus; GBR's forms; MACH/MACL (mac.l, mac.w
// with S); T, Q and M left by one function and used by its caller; and the
// FPU, with FPSCR set by constants, read-modify-write and save/restore around
// blocks, fschg and frchg inside them, calls in each mode, and callees that
// return in another mode than they were called in. Random programs come from
// a fixed seed; hand-written ones cover recursion, a jmp table of code
// addresses, a far branch, a branch into a delay slot and the rest the random
// ones can't reach. Every instruction is generated to be one the lifter lifts
// and the reference (difftest/ref.cpp) knows; a program the lifter refuses is
// left out and counted.
//
// Writes into <dir>: write_lifted's files (functions.hpp, table.cpp, stubs.cpp,
// lifted_000.cpp ... lifted_003.cpp, lift_report.txt) and cases.cpp.
//
//   qilin_calltree_gen <dir> [random-programs]
#include <algorithm>
#include <bit>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <format>
#include <fstream>
#include <map>
#include <optional>
#include <print>
#include <random>
#include <set>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

#include "cases.hpp"
#include "cfg.hpp"
#include "decoder.hpp"
#include "fpmode.hpp"
#include "lift_output.hpp"
#include "lift_programs.hpp"
#include "lifter.hpp"

using namespace qilin;
using test::Asm;
using test::imm;
using test::kNop;
using test::kRts;
using test::n_;
using test::nm;

namespace {

constexpr unsigned kFiles = 4;
constexpr uint32_t kPrograms0 = test::kBase + 0x1000u;  // where the programs start (the table of entries before)

// Words that decode as nothing, to fill the space between programs.
uint16_t filler(std::mt19937& rng) {
    for (;;) {
        const uint16_t w = static_cast<uint16_t>(0xF00Fu | (rng() & 0x0FF0u));
        if (!sh4::decode(w).valid()) return w;
    }
}

// FPSCR's PR and SZ as the generator knows them at a point of the code.
struct PrSz {
    bool pr = false, sz = false;
    bool operator==(const PrSz&) const = default;
};
uint32_t fpscr_of(PrSz m, bool fr) { return 0x00040000u | (m.pr ? 1u << 19 : 0u) | (m.sz ? 1u << 20 : 0u) | (fr ? 1u << 21 : 0u); }

struct FnInfo {
    std::string name;
    // Whether it returns with FPSCR as it was entered with; and the PR/SZ it
    // returns with when it sets them (none: as it was entered with).
    bool transparent = true;
    std::optional<PrSz> exit;
    // Whether what it does doesn't depend on the mode it's entered in (no
    // FPU instruction outside a block that sets the mode, in it or in what
    // it calls in the mode it was entered in): it may be called indirectly,
    // in any mode, though the analysis takes it as entered in the default one.
    bool entry_free = true;
};

class ProgramGen {
public:
    ProgramGen(Asm& a, uint32_t seed, std::string prefix) : a_(a), rng_(seed), prefix_(std::move(prefix)) {}

    // The functions' labels, the entry's first.
    std::vector<std::string> names() const {
        std::vector<std::string> out;
        for (const FnInfo& f : fns_) out.push_back(f.name);
        return out;
    }
    // Emits the program; returns its entry's label and how many functions it has.
    std::pair<std::string, unsigned> generate() {
        const unsigned k = 2 + rnd(5);
        fns_.assign(k, {});
        for (unsigned i = 0; i < k; ++i) fns_[i].name = std::format("{}f{}", prefix_, i);
        for (unsigned i = k; i-- > 0;) function(i);
        return {fns_[0].name, k};
    }

private:
    struct Ctx {
        uint16_t writable = 0;   // registers random code may write
        uint16_t reserved = 0;   // ... but not now (a loop's counter, a switch's index)
        std::optional<PrSz> mode;  // the FPU's mode here, when known
        bool can_change = true;  // FPSCR may change here (not on one path of a branch, not in a loop)
        bool in_block = false;   // inside an FPU block that restores FPSCR
        int depth = 0;
        bool calls_ok = true;    // calls may come here (not in a loop whose counter a call may change)
        std::vector<unsigned> callees;
        bool* transparent = nullptr;  // the function's flag
    };

    uint32_t rnd(uint32_t n) { return static_cast<uint32_t>(rng_() % n); }
    bool chance(unsigned percent) { return rnd(100) < percent; }
    uint16_t either(uint16_t a, uint16_t b) { return chance(50) ? a : b; }
    std::string fresh() { return std::format("{}l{}", prefix_, labels_++); }
    void w(uint16_t v) {
        if (!sh4::decode(v).valid()) throw std::logic_error(std::format("generated an invalid word {:04X}", v));
        a_.word(v);
    }

    unsigned pick(uint16_t mask) {
        if (!mask) throw std::logic_error("no register to pick");
        for (;;) {
            const unsigned r = rnd(16);
            if (mask & (1u << r)) return r;
        }
    }
    uint16_t free_of(const Ctx& c) const { return static_cast<uint16_t>(c.writable & ~c.reserved); }
    unsigned src() { return rnd(16); }  // any register may be read

    // A random 32-bit constant, or a small one.
    uint32_t value() {
        static const uint32_t special[] = {0, 1, 2, 31, 32, 0x7FFFFFFFu, 0x80000000u, 0xFFFFFFFFu, 0x8000u, 0xFFFF8000u, 0xFFu};
        return chance(30) ? special[rnd(std::size(special))] : static_cast<uint32_t>(rng_());
    }

    // ---- one integer instruction: writes only free registers (and T, Q, M, MACH, MACL, S) ----
    uint16_t alu(const Ctx& c) {
        const uint16_t f = free_of(c);
        const unsigned d = pick(f), s = src();
        const bool r0 = f & 1u;
        switch (rnd(r0 ? 62 : 56)) {
        case 0: return nm(0x6003, d, s);   // mov
        case 1: return nm(0x300C, d, s);   // add
        case 2: return nm(0x300E, d, s);   // addc
        case 3: return nm(0x300F, d, s);   // addv
        case 4: return nm(0x3008, d, s);   // sub
        case 5: return nm(0x300A, d, s);   // subc
        case 6: return nm(0x300B, d, s);   // subv
        case 7: return nm(0x2009, d, s);   // and
        case 8: return nm(0x200B, d, s);   // or
        case 9: return nm(0x200A, d, s);   // xor
        case 10: return nm(0x6007, d, s);  // not
        case 11: return nm(0x600B, d, s);  // neg
        case 12: return nm(0x600A, d, s);  // negc
        case 13: return imm(0xE000, d, static_cast<int>(rnd(256)) - 128);  // mov #imm
        case 14: return imm(0x7000, d, static_cast<int>(rnd(256)) - 128);  // add #imm
        case 15: return nm(0x3000, src(), s);  // cmp/eq
        case 16: return nm(0x3002, src(), s);  // cmp/hs
        case 17: return nm(0x3003, src(), s);  // cmp/ge
        case 18: return nm(0x3006, src(), s);  // cmp/hi
        case 19: return nm(0x3007, src(), s);  // cmp/gt
        case 20: return n_(0x4015, s);         // cmp/pl
        case 21: return n_(0x4011, s);         // cmp/pz
        case 22: return nm(0x200C, src(), s);  // cmp/str
        case 23: return nm(0x2008, src(), s);  // tst
        case 24: return imm(0x8800, 0, static_cast<int>(rnd(256)));  // cmp/eq #imm,r0
        case 25: return imm(0xC800, 0, static_cast<int>(rnd(256)));  // tst #imm,r0
        case 26: return nm(0x600E, d, s);  // exts.b
        case 27: return nm(0x600F, d, s);  // exts.w
        case 28: return nm(0x600C, d, s);  // extu.b
        case 29: return nm(0x600D, d, s);  // extu.w
        case 30: {
            static const uint16_t shifts[] = {0x4000, 0x4001, 0x4020, 0x4021, 0x4004, 0x4005, 0x4024, 0x4025,
                                              0x4008, 0x4009, 0x4018, 0x4019, 0x4028, 0x4029};
            return n_(shifts[rnd(std::size(shifts))], d);
        }
        case 31: return nm(0x400C, d, s);  // shad
        case 32: return nm(0x400D, d, s);  // shld
        case 33: return nm(0x6008, d, s);  // swap.b
        case 34: return nm(0x6009, d, s);  // swap.w
        case 35: return nm(0x200D, d, s);  // xtrct
        case 36: return n_(0x0029, d);     // movt
        case 37: return 0x0018;            // sett
        case 38: return 0x0008;            // clrt
        case 39: return n_(0x4010, d);     // dt
        case 40: return nm(0x0007, src(), s);  // mul.l
        case 41: return nm(0x200F, src(), s);  // muls.w
        case 42: return nm(0x200E, src(), s);  // mulu.w
        case 43: return nm(0x300D, src(), s);  // dmuls.l
        case 44: return nm(0x3005, src(), s);  // dmulu.l
        case 45: return nm(0x2007, src(), s);  // div0s
        case 46: return 0x0019;                // div0u
        case 47: return nm(0x3004, d, s);      // div1
        case 48: return n_(0x001A, d);         // sts macl
        case 49: return n_(0x000A, d);         // sts mach
        case 50: return n_(0x401A, s);         // lds macl
        case 51: return n_(0x400A, s);         // lds mach
        case 52: return either(0x0028, either(0x0058, 0x0048));  // clrmac, sets, clrs
        case 53: return n_(0x0012, d);         // stc gbr
        case 54: return n_(0x0002, d);         // stc sr
        case 55: return chance(50) ? n_(0x005A, d) : n_(0x405A, s);  // sts fpul / lds fpul
        // r0's immediates
        case 56: case 57: return imm(0xC900, 0, static_cast<int>(rnd(256)));  // and #imm,r0
        case 58: case 59: return imm(0xCB00, 0, static_cast<int>(rnd(256)));  // or #imm,r0
        default: return imm(0xCA00, 0, static_cast<int>(rnd(256)));           // xor #imm,r0
        }
    }
    // A delay slot's instruction: an integer one, or a nop.
    void slot(const Ctx& c) { w(chance(15) ? kNop : alu(c)); }
    void ops(const Ctx& c, unsigned n) {
        for (unsigned k = 0; k < n; ++k) {
            if (free_of(c) && chance(12)) {
                const unsigned d = pick(free_of(c));
                a_.movl(d, value());
            }
            else w(alu(c));
        }
    }

    // ---- memory ----
    // An address in the data area, in one of RAM's views: P1 (as the game
    // links), P2 (uncached), P0 or P3, the last three through the bus.
    uint32_t data_address(uint32_t align, uint32_t room) {
        const uint32_t off = (rnd(calltree::kDataSize - room - 0x40u) + 0x20u) & ~(align - 1);
        const uint32_t phys = (calltree::kData & 0x1FFFFFFFu) + off;
        switch (rnd(10)) {
        case 0: return 0xA0000000u | phys;
        case 1: return phys;                // P0
        case 2: return 0xC0000000u | phys;  // P3
        case 3: return 0x0D000000u | phys;  // area 3's second view of RAM
        default: return 0x80000000u | phys;
        }
    }
    uint32_t device_address(uint32_t align) {
        const uint32_t off = rnd(calltree::kDeviceSize - 8) & ~(align - 1);
        static const uint32_t views[] = {0x00000000u, 0x80000000u, 0xA0000000u};
        return views[rnd(3)] | (calltree::kDevice + off);
    }

    void memory(Ctx& c) {
        uint16_t f = free_of(c);
        if (!(f & 0xFEu)) return ops(c, 1);
        const unsigned base = pick(static_cast<uint16_t>(f & 0xFEu));  // not r0: the r0 forms use it as an index
        const unsigned sz = 1u << rnd(3);
        const bool device = chance(12);
        const uint32_t addr = device ? device_address(4) : data_address(4, 0x80);
        a_.movl(base, addr);
        const unsigned data = src();
        const unsigned dst = pick(static_cast<uint16_t>(f & ~(1u << base)) ? static_cast<uint16_t>(f & ~(1u << base)) : f);
        const uint16_t szbits = sz == 1 ? 0 : sz == 2 ? 1 : 2;
        switch (rnd(device ? 3 : 11)) {
        case 0: w(nm(static_cast<uint16_t>(0x2000 | szbits), base, data)); break;  // mov.x Rm,@Rn
        case 1: w(nm(static_cast<uint16_t>(0x6000 | szbits), dst, base)); break;   // mov.x @Rm,Rn
        case 2:  // a store, then a load of another size
            w(nm(static_cast<uint16_t>(0x2000 | szbits), base, data));
            w(nm(static_cast<uint16_t>(0x6000 | rnd(3)), dst, base));
            break;
        case 3: w(nm(static_cast<uint16_t>(0x2004 | szbits), base, data)); break;  // mov.x Rm,@-Rn
        case 4: w(nm(static_cast<uint16_t>(0x6004 | szbits), dst, base)); break;   // mov.x @Rm+,Rn
        case 5: w(static_cast<uint16_t>(0x1000 | base << 8 | data << 4 | rnd(16))); break;   // mov.l Rm,@(disp,Rn)
        case 6: w(static_cast<uint16_t>(0x5000 | dst << 8 | base << 4 | rnd(16))); break;    // mov.l @(disp,Rm),Rn
        case 7: {  // mov.b/w R0,@(disp,Rm) and back
            const uint16_t st = either(0x8000, 0x8100), ld = either(0x8400, 0x8500);
            const uint32_t d1 = rnd(16), d2 = rnd(16);
            w(static_cast<uint16_t>(st | base << 4 | d1));
            if (f & 1u) w(static_cast<uint16_t>(ld | base << 4 | d2));
            break;
        }
        case 8:  // the r0-indexed forms
            if (!(f & 1u)) break;
            w(imm(0xE000, 0, static_cast<int>(rnd(16) * 4)));
            if (chance(50)) w(nm(static_cast<uint16_t>(0x0004 | szbits), base, data == 0 ? 1 : data));
            else w(nm(static_cast<uint16_t>(0x000C | szbits), dst == 0 ? base : dst, base));
            break;
        case 9: w(n_(0x401B, base)); break;  // tas.b
        default: {  // mac.l / mac.w through two pointers
            const uint16_t g = static_cast<uint16_t>(f & ~(1u << base) & 0xFFFEu);
            if (!g) break;
            const unsigned other = pick(g);
            a_.movl(other, data_address(4, 0x80));
            const bool l = chance(50);
            for (unsigned k = 0, n = 1 + rnd(3); k < n; ++k) w(nm(static_cast<uint16_t>(l ? 0x000F : 0x400F), base, other));
            break;
        }
        }
    }

    // GBR: set to a data address sometimes, then its forms (GBR is always one).
    void gbr(Ctx& c) {
        const uint16_t f = free_of(c);
        if (chance(35) && (f & 0xFEu)) {
            const unsigned x = pick(static_cast<uint16_t>(f & 0xFEu));
            a_.movl(x, (data_address(4, 0x400) & ~0x3u));
            w(n_(0x401E, x));  // ldc rX,gbr
        }
        for (unsigned k = 0, n = 1 + rnd(3); k < n; ++k) {
            const unsigned d = rnd(256);
            switch (rnd(f & 1u ? 6 : 1)) {
            case 0: w(static_cast<uint16_t>(0xC000 | rnd(3) << 8 | d)); break;  // mov.b/w/l r0,@(disp,gbr)
            case 1: w(static_cast<uint16_t>(0xC400 | rnd(3) << 8 | d)); break;  // mov.b/w/l @(disp,gbr),r0
            default:  // and.b / xor.b / or.b / tst.b #imm,@(r0,gbr)
                w(imm(0xE000, 0, static_cast<int>(rnd(128))));
                {
                    const uint32_t op = 0xCC00u | rnd(4) << 8;
                    w(static_cast<uint16_t>(op | rnd(256)));
                }
                break;
            }
        }
    }

    // ---- control flow ----
    void seg(Ctx& c) {
        const unsigned r = rnd(100);
        if (r < 28 || c.depth >= 3) return ops(c, 1 + rnd(4));
        if (r < 40) return memory(c);
        if (r < 45) return gbr(c);
        if (r < 55) return if_(c);
        if (r < 60) return if_else(c);
        if (r < 66 && c.depth < 2) return loop(c);
        if (r < 80) return call(c);
        if (r < 84 && c.depth < 1) return switch_(c);
        if (r < 95) return fpu_block(c);
        return fpu_any(c);
    }
    Ctx nested(const Ctx& c) {
        Ctx n = c;
        n.can_change = false;
        ++n.depth;
        return n;
    }
    void body(Ctx& c, unsigned n) {
        for (unsigned k = 0; k < n; ++k) seg(c);
    }

    void set_t(const Ctx& c) {
        static const uint16_t cmps[] = {0x3000, 0x3002, 0x3003, 0x3006, 0x3007, 0x2008, 0x200C};
        if (chance(25)) return;  // T as it is (from a call, an earlier compare)
        const uint16_t op = cmps[rnd(std::size(cmps))];
        const unsigned n = src(), m = src();
        w(nm(op, n, m));
        (void)c;
    }
    void if_(Ctx& c) {
        set_t(c);
        const std::string skip = fresh();
        Ctx in = nested(c);
        switch (rnd(4)) {
        case 0: a_.b8(0x8900, skip); break;            // bt
        case 1: a_.b8(0x8B00, skip); break;            // bf
        case 2: a_.b8(0x8D00, skip), slot(c); break;   // bt/s (the slot runs on both paths)
        default: a_.b8(0x8F00, skip), slot(c); break;  // bf/s
        }
        body(in, 1 + rnd(2));
        a_.label(skip);
    }
    void if_else(Ctx& c) {
        set_t(c);
        const std::string other = fresh(), end = fresh();
        Ctx in = nested(c);
        a_.b8(either(0x8900, 0x8B00), other);
        body(in, 1 + rnd(2));
        a_.b12(0xA000, end), slot(c);  // bra
        a_.label(other);
        body(in, 1 + rnd(2));
        a_.label(end);
    }
    void loop(Ctx& c) {
        // The counter: a saved register (calls keep it), else a scratch one with no calls in the body.
        const uint16_t saved = static_cast<uint16_t>(free_of(c) & 0x3F00u), scratch = static_cast<uint16_t>(free_of(c) & 0x00FEu);
        if (!saved && !scratch) return ops(c, 2);
        const bool keeps = saved && (chance(70) || !scratch);
        const unsigned rc = pick(keeps ? saved : scratch);
        w(imm(0xE000, rc, static_cast<int>(1 + rnd(4))));
        const std::string top = fresh();
        a_.label(top);
        Ctx in = nested(c);
        in.reserved = static_cast<uint16_t>(in.reserved | 1u << rc);
        if (!keeps) in.calls_ok = false;
        body(in, 1 + rnd(3));
        switch (rnd(3)) {
        case 0: w(n_(0x4010, rc)), a_.b8(0x8B00, top); break;              // dt ; bf
        case 1: w(n_(0x4010, rc)), a_.b8(0x8F00, top), slot(in); break;    // dt ; bf/s
        default: w(imm(0x7000, rc, -1)), w(n_(0x4015, rc)), a_.b8(0x8900, top); break;  // add #-1 ; cmp/pl ; bt
        }
    }
    void switch_(Ctx& c) {
        const uint16_t f = static_cast<uint16_t>(free_of(c) & 0xFEu);
        if (!(free_of(c) & 1u) || std::popcount(f) < 2) return ops(c, 2);
        const unsigned ri = pick(f), rb = pick(static_cast<uint16_t>(f & ~(1u << ri)));
        const unsigned cases = 2 + rnd(5);
        w(nm(0x6003, 0, src())), w(imm(0xC900, 0, 7)), w(nm(0x6003, ri, 0));  // mov rS,r0 ; and #7,r0 ; mov r0,ri
        w(imm(0xE000, rb, static_cast<int>(cases))), w(nm(0x3002, ri, rb));  // mov #cases,rb ; cmp/hs rb,ri
        const std::string table = fresh(), def = fresh(), end = fresh(), base = fresh();
        a_.b8(0x8900, def);                                                   // bt default
        w(nm(0x6003, 0, ri)), w(n_(0x4000, 0)), w(nm(0x6003, rb, 0));        // mov ri,r0 ; shll r0 ; mov r0,rb
        a_.mova(table), w(nm(0x000D, 0, rb));                                 // mova table,r0 ; mov.w @(r0,rb),r0
        w(n_(0x0023, 0));                                                     // braf r0
        Ctx in = nested(c);
        slot(in);
        a_.label(base);
        a_.align4();
        a_.label(table);
        std::vector<std::string> labels;
        for (unsigned k = 0; k < cases; ++k) labels.push_back(fresh()), a_.word_diff(labels.back(), base);
        for (unsigned k = 0; k < cases; ++k) {
            a_.label(labels[k]);
            body(in, 1);
            if (k + 1 < cases || chance(50)) a_.b12(0xA000, end), slot(in);
        }
        a_.label(def);
        body(in, 1);
        a_.label(end);
    }

    void call(Ctx& c) {
        if (!c.calls_ok || c.callees.empty()) return ops(c, 1);
        // On one path of a branch or in a loop: only a callee that leaves FPSCR as it was.
        std::vector<unsigned> ok;
        for (unsigned j : c.callees)
            if (c.can_change || fns_[j].transparent) ok.push_back(j);
        if (ok.empty()) return ops(c, 1);
        const unsigned j = ok[rnd(static_cast<uint32_t>(ok.size()))];
        const FnInfo& f = fns_[j];
        if (chance(50)) ops(c, 1 + rnd(2));  // arguments
        const uint16_t scratch = static_cast<uint16_t>(free_of(c) & 0x00FEu);
        const uint16_t saved = static_cast<uint16_t>(free_of(c) & 0x3F00u);
        const bool indirect_ok = f.transparent && f.entry_free && std::popcount(scratch) >= 2;
        switch (scratch ? rnd(indirect_ok ? 7 : 6) : 0) {
        case 0: a_.b12(0xB000, f.name), slot(c); break;  // bsr
        case 1: {  // jsr through the pool
            const unsigned rn = pick(scratch);
            a_.movl_label(rn, f.name), w(n_(0x400B, rn)), slot(c);
            break;
        }
        case 2: {  // bsrf: the offset from the call's return address
            const unsigned rn = pick(scratch);
            const std::string back = fresh();
            a_.movl_diff(rn, f.name, back), w(n_(0x0003, rn)), slot(c);
            a_.label(back);
            break;
        }
        case 3:
            if (saved && !c.callees.empty()) {  // the address loaded into a saved register, a call made in between
                const unsigned rn = pick(saved);
                a_.movl_label(rn, f.name);
                Ctx keep = c;
                keep.reserved = static_cast<uint16_t>(keep.reserved | 1u << rn);
                if (chance(50)) call(keep);
                else ops(keep, 1);
                c.mode = keep.mode;
                w(n_(0x400B, rn)), slot(keep);
            } else {
                a_.b12(0xB000, f.name), slot(c);
            }
            break;
        case 4:  // PR loaded by hand, then bra: a call that returns where PR points
        case 5: {  // ... or jmp
            const unsigned rp = pick(scratch);
            const std::string back = fresh();
            a_.movl_label(rp, back);
            if (rnd(2) == 0 || std::popcount(scratch) < 2) {
                w(n_(0x402A, rp));  // lds rP,pr
                a_.b12(0xA000, f.name), slot(c);
            } else {
                const unsigned rt = pick(static_cast<uint16_t>(scratch & ~(1u << rp)));
                a_.movl_label(rt, f.name);
                w(n_(0x402A, rp));  // lds rP,pr
                w(n_(0x402B, rt)), slot(c);
            }
            a_.label(back);
            break;
        }
        default: {  // through a pointer in memory: an indirect call through the function table
            const unsigned rx = pick(scratch), ra = pick(static_cast<uint16_t>(scratch & ~(1u << rx)));
            a_.movl_label(rx, f.name), a_.movl(ra, data_address(4, 0x10));
            w(nm(0x2002, ra, rx)), w(nm(0x6002, rx, ra));  // mov.l rX,@rA ; mov.l @rA,rX
            w(n_(0x400B, rx)), slot(c);
            break;
        }
        }
        if (c.mode == std::nullopt && !f.entry_free) entry_free_ = false;
        after_call(c, f);
        if (chance(30)) if_(c);  // on what the callee left in T
    }
    void after_call(Ctx& c, const FnInfo& f) {
        if (f.exit) c.mode = *f.exit;
        if (!f.transparent && !c.in_block && c.transparent) *c.transparent = false;
    }

    // ---- the FPU ----
    unsigned fr() { return rnd(16); }
    unsigned dr() { return rnd(8) * 2; }
    // (The random numbers drawn in one order whatever the host compiler: the
    // same programs from every build.)
    uint16_t ff(uint16_t op) {
        const unsigned n = fr(), m = fr();
        return nm(op, n, m);
    }
    uint16_t dd(uint16_t op) {
        const unsigned n = dr(), m = dr();
        return nm(op, n, m);
    }
    uint16_t f1(uint16_t op) { return n_(op, fr()); }
    uint16_t d1(uint16_t op) { return n_(op, dr()); }
    // One FPU instruction for the mode (known), or a call, an fschg or frchg.
    void fpu_op(Ctx& c) {
        const PrSz m = *c.mode;
        const uint16_t f = free_of(c);
        const unsigned r = rnd(100);
        if (r < 6 && c.can_change && !m.pr) {  // fschg / frchg (undefined with PR = 1)
            if (chance(50)) w(0xF3FD), c.mode->sz = !m.sz;
            else w(0xFBFD);
            return;
        }
        if (r < 12 && c.calls_ok && !c.callees.empty()) return call(c);
        if (r < 24 && (f & 0xFEu)) {  // memory
            const unsigned base = pick(static_cast<uint16_t>(f & 0xFEu));
            a_.movl(base, data_address(8, 0x40));
            const unsigned x = m.sz ? rnd(16) : fr();
            switch (rnd((f & 1u) ? 6 : 4)) {
            case 0: w(nm(0xF008, x, base)); break;  // fmov @Rm,FRn
            case 1: w(nm(0xF00A, base, x)); break;  // fmov FRm,@Rn
            case 2: w(nm(0xF009, x, base)); break;  // fmov @Rm+,FRn
            case 3: w(nm(0xF00B, base, x)); break;  // fmov FRm,@-Rn
            case 4: w(imm(0xE000, 0, static_cast<int>(rnd(4) * 8))), w(nm(0xF006, x, base)); break;  // fmov @(r0,Rm),FRn
            default: w(imm(0xE000, 0, static_cast<int>(rnd(4) * 8))), w(nm(0xF007, base, x)); break;  // fmov FRm,@(r0,Rn)
            }
            return;
        }
        if (r < 30) return w(ff(0xF00C));  // fmov (an odd field: XD, with SZ = 1)
        if (r < 34) return w(chance(50) ? n_(0xF01D, fr()) : n_(0xF00D, fr()));        // flds / fsts
        if (r < 37 && f) return w(chance(50) ? n_(0x005A, pick(f)) : n_(0x405A, src()));  // sts / lds fpul
        if (m.pr) {
            switch (rnd(12)) {
            case 0: case 1: return w(dd(0xF000));  // fadd
            case 2: return w(dd(0xF001));          // fsub
            case 3: case 4: return w(dd(0xF002));  // fmul
            case 5: return w(dd(0xF003));          // fdiv
            case 6: return w(dd(either(0xF004, 0xF005)));  // fcmp/eq, fcmp/gt
            case 7: return w(n_(0xF02D, dr()));                // float fpul,DRn
            case 8: return w(n_(0xF03D, dr()));                // ftrc DRm,fpul
            case 9: return w(n_(0xF0AD, dr()));                // fcnvsd fpul,DRn
            case 10: return w(n_(0xF0BD, dr()));               // fcnvds DRm,fpul
            default: return w(d1(either(0xF04D, 0xF05D)));  // fneg, fabs
            }
        }
        switch (rnd(16)) {
        case 0: case 1: return w(ff(0xF000));  // fadd
        case 2: return w(ff(0xF001));          // fsub
        case 3: case 4: return w(ff(0xF002));  // fmul
        case 5: return w(ff(0xF003));          // fdiv
        case 6: return w(ff(either(0xF004, 0xF005)));  // fcmp/eq, fcmp/gt
        case 7: return w(f1(either(0xF08D, 0xF09D)));         // fldi0 / fldi1
        case 8: return w(n_(0xF02D, fr()));  // float
        case 9: return w(n_(0xF03D, fr()));  // ftrc
        case 10: return w(f1(either(0xF04D, 0xF05D)));  // fneg, fabs
        case 11: return w(ff(0xF00E));                   // fmac
        case 12: return w(f1(either(0xF06D, 0xF07D)));   // fsqrt, fsrra
        case 13: return w(static_cast<uint16_t>(0xF0ED | rnd(16) << 8));  // fipr
        case 14: return w(static_cast<uint16_t>(0xF1FD | rnd(4) << 10));  // ftrv
        default: return w(static_cast<uint16_t>(0xF0FD | rnd(8) << 9));  // fsca
        }
    }
    void fpu_ops(Ctx& c, unsigned n) {
        for (unsigned k = 0; k < n; ++k) {
            fpu_op(c);
            if (chance(8) && c.depth < 3) {  // a branch on what fcmp left in T, FPU code on one path
                const std::string skip = fresh();
                a_.b8(either(0x8900, 0x8B00), skip);
                Ctx in = nested(c);
                fpu_op(in);
                a_.label(skip);
            }
        }
    }
    // A block in a mode it sets: restoring FPSCR at its end (anywhere), or
    // leaving the mode it ends in (where FPSCR may change).
    void fpu_block(Ctx& c) {
        const uint16_t f = free_of(c);
        if (!(f & 0xFEu)) return ops(c, 1);
        const unsigned x = pick(static_cast<uint16_t>(f & 0xFEu));
        const PrSz m{chance(40), chance(30)};
        const unsigned style = c.can_change ? rnd(3) : 0;
        Ctx in = c;
        in.mode = m;
        if (style == 0) {  // sts.l fpscr,@-r15 ; ... ; lds.l @r15+,fpscr
            w(0x4F62);
            in.in_block = true, in.can_change = true;
        }
        if (style == 2) {  // read-modify-write: PR and SZ set, RM cleared, DN set, FR as it is
            const unsigned y = pick(static_cast<uint16_t>((f & 0xFEu) & ~(1u << x)) ? static_cast<uint16_t>((f & 0xFEu) & ~(1u << x)) : static_cast<uint16_t>(f & 0xFEu));
            if (y == x) return ops(c, 1);
            w(n_(0x006A, x));                                        // sts fpscr,rX
            a_.movl(y, ~(0x00180003u)), w(nm(0x2009, x, y));         // and rY,rX
            a_.movl(y, fpscr_of(m, false)), w(nm(0x200B, x, y));     // or rY,rX
        } else {
            a_.movl(x, fpscr_of(m, chance(25)));
        }
        w(n_(0x406A, x));  // lds rX,fpscr
        fpu_ops(in, 2 + rnd(7));
        if (style == 0) {
            w(0x4F66);  // FPSCR as before the block
        } else {
            c.mode = in.mode;
            if (c.transparent && !c.in_block) *c.transparent = false;
        }
    }
    // FPU instructions where the mode isn't known here: those that don't
    // depend on it, and fmov, which the lifter lifts for both transfer sizes
    // where the function's callers disagree on SZ.
    void fpu_any(Ctx& c) {
        if (c.mode) return fpu_ops(c, 1 + rnd(3));
        for (unsigned k = 0, n = 1 + rnd(3); k < n; ++k) {
            switch (rnd(4)) {
            case 3: w(ff(0xF00C)), entry_free_ = false; break;  // fmov: in whatever SZ the function is entered with
            case 0: w(n_(0xF01D, fr())); break;  // flds
            case 1: w(n_(0xF00D, fr())); break;  // fsts
            default:
                if (free_of(c)) w(chance(50) ? n_(0x005A, pick(free_of(c))) : n_(0x405A, src()));
                break;
            }
        }
    }

    // ---- a function ----
    void function(unsigned i) {
        FnInfo& f = fns_[i];
        std::vector<unsigned> callees;
        for (unsigned j = i + 1; j < fns_.size(); ++j)
            if (chance(70)) callees.push_back(j);
        const bool leaf = callees.empty() || chance(15);
        uint16_t saved = 0;
        for (unsigned r = 8; r <= 13; ++r)
            if (chance(30)) saved = static_cast<uint16_t>(saved | 1u << r);
        std::vector<unsigned> order;
        for (unsigned r = 8; r <= 13; ++r)
            if (saved & (1u << r)) order.push_back(r);
        const bool pr_first = chance(50);  // PR pushed before the registers (else after)
        while (a_.here() % 4) a_.word(kNop);
        a_.label(f.name);
        entry_free_ = true;
        if (leaf && !saved && chance(20)) {  // a loop back to the entry itself: r1 shifted right until it's 0
            w(n_(0x4001, 1)), w(nm(0x2008, 1, 1)), a_.b8(0x8B00, f.name);  // shlr r1 ; tst r1,r1 ; bf entry
        }
        if (!leaf && pr_first) w(0x4F22);  // sts.l pr,@-r15
        for (unsigned r : order) w(nm(0x2006, 15, r));
        if (!leaf && !pr_first) w(0x4F22);
        bool transparent = true;
        Ctx c;
        c.writable = static_cast<uint16_t>(0x00FFu | saved);
        c.callees = leaf ? std::vector<unsigned>{} : callees;
        c.transparent = &transparent;
        body(c, 2 + rnd(5));
        // The end: a return, or a tail call (by bra or jmp) to a callee.
        const bool tail = !callees.empty() && chance(25);
        std::optional<unsigned> to;
        if (tail) {
            std::vector<unsigned> ok;
            for (unsigned j : callees) ok.push_back(j);
            to = ok[rnd(static_cast<uint32_t>(ok.size()))];
        }
        // Restores: PR first if it was pushed last.
        std::vector<uint16_t> restores;
        if (!leaf && !pr_first) restores.push_back(0x4F26);
        for (auto it = order.rbegin(); it != order.rend(); ++it) restores.push_back(nm(0x6006, *it, 15));
        if (!leaf && pr_first) restores.push_back(0x4F26);
        // The last restore may go in the delay slot: not PR's under rts.
        std::optional<uint16_t> in_slot;
        if (!restores.empty() && chance(60) && (tail || restores.back() != 0x4F26)) in_slot = restores.back(), restores.pop_back();
        for (uint16_t r : restores) w(r);
        Ctx end = c;
        end.writable = 0x00FEu;  // r1-r7 (r0 may be the result)
        end.reserved = 0;
        if (!tail) {
            w(kRts);
            in_slot ? w(*in_slot) : slot(end);
        } else if (const FnInfo& g = fns_[*to]; g.transparent && g.entry_free && chance(30)) {
            // through a pointer in memory: an indirect tail call
            a_.movl_label(1, g.name), a_.movl(2, data_address(4, 0x10));
            w(nm(0x2002, 2, 1)), w(nm(0x6002, 1, 2)), w(n_(0x402B, 1));  // mov.l r1,@r2 ; mov.l @r2,r1 ; jmp @r1
            in_slot ? w(*in_slot) : w(kNop);
        } else if (chance(50)) {
            a_.b12(0xA000, g.name);  // bra
            in_slot ? w(*in_slot) : w(kNop);
        } else {
            a_.movl_label(1, g.name), w(n_(0x402B, 1));  // jmp @r1
            in_slot ? w(*in_slot) : w(kNop);
        }
        a_.pool();
        if (tail) {
            const FnInfo& g = fns_[*to];
            if (c.mode == std::nullopt && !g.entry_free) entry_free_ = false;
            if (g.exit) c.mode = *g.exit;
            transparent = transparent && g.transparent;
        }
        f.transparent = transparent;
        f.entry_free = entry_free_;
        // The mode it returns with: set by its own code or a callee's (else as entered).
        f.exit = transparent ? std::nullopt : c.mode;
    }

    Asm& a_;
    std::mt19937 rng_;
    std::string prefix_;
    unsigned labels_ = 0;
    std::vector<FnInfo> fns_;
    bool entry_free_ = true;  // the function being written's
};

// ---- hand-written programs: what the random ones don't reach ----
struct Hand {
    const char* name;
    void (*emit)(Asm&, const std::string&);  // labels prefixed; the entry is prefix + "main"
    unsigned functions;
};

// fib(r4) by double recursion, the result in r0; r8 and PR saved per frame.
void hand_fib(Asm& a, const std::string& p) {
    a.label(p + "main");
    a.word(0x4F22), a.word(imm(0xE000, 4, 7));  // sts.l pr,@-r15 ; mov #7,r4
    a.b12(0xB000, p + "fib"), a.word(kNop);
    a.word(0x4F26), a.word(kRts), a.word(nm(0x6003, 1, 0));  // lds.l @r15+,pr ; rts ; mov r0,r1
    a.align4();
    a.label(p + "fib");
    a.word(imm(0xE000, 0, 2)), a.word(nm(0x3002, 4, 0));  // mov #2,r0 ; cmp/hs r0,r4
    a.b8(0x8900, p + "rec");                               // bt rec
    a.word(kRts), a.word(nm(0x6003, 0, 4));               // rts ; mov r4,r0
    a.label(p + "rec");
    a.word(nm(0x2006, 15, 8)), a.word(0x4F22);            // mov.l r8,@-r15 ; sts.l pr,@-r15
    a.word(nm(0x2006, 15, 4));                            // mov.l r4,@-r15
    a.b12(0xB000, p + "fib"), a.word(imm(0x7000, 4, -1)); // bsr fib ; add #-1,r4
    a.word(nm(0x6006, 4, 15)), a.word(nm(0x6003, 8, 0));  // mov.l @r15+,r4 ; mov r0,r8
    a.b12(0xB000, p + "fib"), a.word(imm(0x7000, 4, -2)); // bsr fib ; add #-2,r4
    a.word(nm(0x300C, 0, 8));                             // add r8,r0
    a.word(0x4F26), a.word(kRts), a.word(nm(0x6006, 8, 15));  // lds.l @r15+,pr ; rts ; mov.l @r15+,r8
    a.pool();
}

// even/odd by mutual recursion through the literal pool (jsr), T the answer.
void hand_mutual(Asm& a, const std::string& p) {
    a.label(p + "main");
    a.word(0x4F22), a.word(nm(0x6003, 4, 4)), a.word(imm(0xC900, 0, 0));  // sts.l pr ; (r4 as given) ; and #0,r0
    a.word(nm(0x6003, 0, 4)), a.word(imm(0xC900, 0, 15)), a.word(nm(0x6003, 4, 0));  // r4 = r4 & 15
    a.movl_label(1, p + "even"), a.word(n_(0x400B, 1)), a.word(kNop);
    a.word(0x4F26), a.word(kRts), a.word(n_(0x0029, 5));  // lds.l @r15+,pr ; rts ; movt r5
    a.pool();
    a.label(p + "even");
    a.word(n_(0x4015, 4)), a.b8(0x8B00, p + "even_yes");   // cmp/pl r4 ; bf yes (r4 == 0: even)
    a.word(0x4F22), a.movl_label(2, p + "odd"), a.word(n_(0x400B, 2)), a.word(imm(0x7000, 4, -1));
    a.word(0x4F26), a.word(kRts), a.word(kNop);
    a.label(p + "even_yes");
    a.word(kRts), a.word(0x0018);  // rts ; sett
    a.pool();
    a.label(p + "odd");
    a.word(n_(0x4015, 4)), a.b8(0x8B00, p + "odd_no");
    a.word(0x4F22), a.movl_label(2, p + "even"), a.word(n_(0x400B, 2)), a.word(imm(0x7000, 4, -1));
    a.word(0x4F26), a.word(kRts), a.word(kNop);
    a.label(p + "odd_no");
    a.word(kRts), a.word(0x0008);  // rts ; clrt
    a.pool();
}

// A jmp through a table of code addresses into an unrolled sequence (the
// table's entries count down to the sequence's start), in a callee.
void hand_addr_table(Asm& a, const std::string& p) {
    a.label(p + "main");
    a.word(0x4F22);
    a.b12(0xB000, p + "leaf"), a.word(nm(0x6003, 0, 4));  // bsr leaf ; mov r4,r0
    a.b12(0xB000, p + "unrolled"), a.word(kNop);
    a.word(0x4F26), a.word(kRts), a.word(nm(0x6003, 6, 5));  // lds.l @r15+,pr ; rts ; mov r5,r6
    a.label(p + "leaf");
    a.word(kRts), a.word(imm(0x7000, 4, 1));
    a.align4();
    a.label(p + "unrolled");
    a.word(imm(0xC900, 0, 3)), a.word(n_(0x4008, 0));     // and #3,r0 ; shll2 r0
    a.movl_label(1, p + "table");
    a.word(nm(0x000E, 2, 1));                            // mov.l @(r0,r1),r2
    a.word(n_(0x402B, 2)), a.word(imm(0xE000, 5, 0));    // jmp @r2 ; mov #0,r5
    a.label(p + "u3"), a.word(imm(0x7000, 5, 1));
    a.label(p + "u2"), a.word(imm(0x7000, 5, 2));
    a.label(p + "u1"), a.word(imm(0x7000, 5, 4));
    a.label(p + "u0"), a.word(kRts), a.word(imm(0x7000, 5, 8));
    a.align4();
    a.label(p + "table");
    a.long_of(p + "u0"), a.long_of(p + "u1"), a.long_of(p + "u2"), a.long_of(p + "u3");
    a.pool();
}

// A branch made through a register inside a function (SHC's far branch),
// and a branch into a delay slot.
void hand_far(Asm& a, const std::string& p) {
    a.label(p + "main");  // (the far branch's label is in the pool: called, its function is found as a call target)
    a.word(0x4F22), a.b12(0xB000, p + "far_fn"), a.word(kNop);
    a.word(0x4F26), a.word(kRts), a.word(kNop);
    a.label(p + "far_fn");
    a.word(nm(0x2008, 4, 4));             // tst r4,r4
    a.b8(0x8900, p + "near");             // bt near
    a.movl_label(1, p + "far");
    a.word(n_(0x402B, 1)), a.word(imm(0xE000, 0, 2));  // jmp @r1 ; mov #2,r0
    a.label(p + "near");
    a.word(imm(0xE000, 0, 1));
    a.label(p + "far");
    a.word(imm(0x7000, 0, 40));
    a.word(nm(0x2008, 5, 5));             // tst r5,r5
    a.b8(0x8900, p + "into_slot");        // bt into the slot below
    a.word(imm(0x7000, 0, 3));
    a.b12(0xA000, p + "out");             // bra out
    a.label(p + "into_slot");
    a.word(imm(0x7000, 0, 5));            //  add #5,r0 (the slot, also branched to)
    a.word(imm(0x7000, 0, 7));
    a.label(p + "out");
    a.word(kRts), a.word(kNop);
    a.pool();
}

// A call made by loading PR by hand (lds ; jmp), returning to a place that
// returns through the saved return address (jmp @r2).
void hand_prcall(Asm& a, const std::string& p) {
    a.label(p + "main");
    a.word(n_(0x002A, 2));  // sts pr,r2
    a.movl_label(1, p + "back");
    a.movl_label(0, p + "callee");
    a.word(0x412A);         // lds r1,pr
    a.word(n_(0x402B, 0)), a.word(kNop);  // jmp @r0
    a.label(p + "back");
    a.word(imm(0x7000, 4, 1)), a.word(n_(0x402B, 2)), a.word(kNop);  // add #1,r4 ; jmp @r2
    a.pool();
    a.label(p + "callee");
    a.word(kRts), a.word(nm(0x300C, 4, 4));
}

// The FPU across calls: a callee that returns in double precision, one that
// returns with the banks swapped, one that saves and restores FPSCR around
// 64-bit transfers; the caller goes on in each mode it returns in.
void hand_fpu(Asm& a, const std::string& p) {
    a.label(p + "main");
    a.word(0x4F22);
    a.b12(0xB000, p + "to_double"), a.word(kNop);
    a.word(nm(0xF000, 0, 2)), a.word(n_(0xF02D, 4)), a.word(n_(0xF0BD, 0));  // fadd dr2,dr0 ; float fpul,dr4 ; fcnvds dr0,fpul
    a.b12(0xB000, p + "to_single"), a.word(kNop);
    a.word(nm(0xF002, 1, 3));                       // fmul fr3,fr1
    a.b12(0xB000, p + "swap"), a.word(kNop);         // returns with FR = 1
    a.word(nm(0xF000, 5, 6)), a.word(n_(0xF01D, 5));  // fadd fr6,fr5 ; flds fr5,fpul (the other bank)
    a.b12(0xB000, p + "swap"), a.word(kNop);         // back to FR = 0
    a.b12(0xB000, p + "sz64"), a.word(kNop);
    a.word(nm(0xF001, 7, 1));                       // fsub fr1,fr7
    a.word(0x4F26), a.word(kRts), a.word(n_(0x005A, 1));  // sts fpul,r1
    a.pool();
    a.label(p + "to_double");
    a.movl(1, 0x000C0000u), a.word(n_(0x406A, 1)), a.word(kRts), a.word(nm(0xF000, 8, 10));  // lds ; rts ; fadd dr10,dr8
    a.pool();
    a.label(p + "to_single");
    a.movl(1, 0x00040000u), a.word(kRts), a.word(n_(0x406A, 1));
    a.pool();
    a.label(p + "swap");
    a.word(0xFBFD), a.word(kRts), a.word(nm(0xF000, 2, 3));  // frchg ; rts ; fadd fr3,fr2
    a.label(p + "sz64");
    a.word(0x4F62), a.word(0xF3FD);                  // sts.l fpscr,@-r15 ; fschg
    a.movl(2, calltree::kData + 0x200u);
    a.word(nm(0xF00A, 2, 3)), a.word(nm(0xF00C, 4, 3)), a.word(nm(0xF009, 9, 2));  // fmov xd2,@r2 ; fmov xd2,dr4 ; fmov @r2+,xd8
    a.word(nm(0xF00C, 11, 0)), a.word(0xF3FD), a.word(nm(0xF002, 9, 4));            // fmov dr0,xd10 ; fschg ; fmul fr4,fr9
    a.word(kRts), a.word(0x4F66);                    // rts ; lds.l @r15+,fpscr
    a.pool();
}

// MAC, GBR, S, Q, M and T across calls: the caller clears MAC and sets S and
// GBR; callees accumulate, divide by steps, store through GBR; the caller
// reads what they left.
void hand_state(Asm& a, const std::string& p) {
    a.label(p + "main");
    a.word(0x4F22), a.word(0x0028), a.word(0x0058);  // sts.l pr ; clrmac ; sets
    a.movl(1, calltree::kData + 0x400u), a.word(n_(0x401E, 1));  // gbr = data + 0x400
    a.b12(0xB000, p + "acc"), a.word(kNop);
    a.b12(0xB000, p + "acc"), a.word(0x0048);  // clrs in the slot
    a.b12(0xB000, p + "divstep"), a.word(nm(0x6003, 6, 5));
    a.word(n_(0x0029, 2)), a.word(n_(0x001A, 3)), a.word(n_(0x000A, 4));  // movt r2 ; sts macl,r3 ; sts mach,r4
    a.word(0xC608), a.word(nm(0x6003, 7, 0));    // mov.l @(32,gbr),r0 ; mov r0,r7
    a.word(0x4F26), a.word(kRts), a.word(n_(0x0002, 8));  // stc sr,r8
    a.pool();
    a.label(p + "acc");
    a.movl(2, calltree::kData + 0x100u), a.movl(3, calltree::kData + 0x180u);
    a.word(nm(0x400F, 2, 3)), a.word(nm(0x000F, 2, 3)), a.word(nm(0x400F, 3, 2));  // mac.w, mac.l, mac.w
    a.word(n_(0x001A, 0)), a.word(kRts), a.word(0xC208);  // sts macl,r0 ; rts ; mov.l r0,@(32,gbr)
    a.pool();
    a.label(p + "divstep");
    a.word(nm(0x2007, 4, 6)), a.word(nm(0x3004, 4, 6)), a.word(nm(0x3004, 4, 6));  // div0s r6,r4 ; div1 ; div1
    a.word(kRts), a.word(nm(0x3004, 4, 6));
    a.pool();
}

// A loop calling a function that changes every scratch register, its
// counter in r8 (saved); bt/s with a slot that changes T; a tail call by bra
// with PR restored in its slot.
void hand_loop_calls(Asm& a, const std::string& p) {
    a.label(p + "main");
    a.word(nm(0x2006, 15, 8)), a.word(0x4F22);  // mov.l r8,@-r15 ; sts.l pr,@-r15
    a.word(imm(0xE000, 8, 5)), a.word(imm(0xE000, 9, 0));
    a.label(p + "top");
    a.b12(0xB000, p + "clobber"), a.word(nm(0x6003, 4, 8));
    a.word(nm(0x300C, 9, 0));                    // add r0,r9
    a.word(n_(0x4010, 8)), a.b8(0x8F00, p + "top"), a.word(0x0018);  // dt r8 ; bf/s top ; sett
    a.word(0x4F26);                              // lds.l @r15+,pr
    a.b12(0xA000, p + "tail"), a.word(nm(0x6006, 8, 15));  // bra tail ; mov.l @r15+,r8
    a.pool();
    a.label(p + "clobber");
    for (unsigned r = 1; r < 8; ++r) a.word(imm(0xE000, r, static_cast<int>(r * 3)));
    a.word(kRts), a.word(nm(0x6003, 0, 4));
    a.label(p + "tail");  // (a prologue: a bra to it is a tail call)
    a.word(nm(0x2006, 15, 14)), a.word(nm(0x6003, 0, 9)), a.word(imm(0x7000, 0, 100));
    a.word(kRts), a.word(nm(0x6006, 14, 15));
}

// A shared tail that restores the FPSCR the function jumping to it saved: main
// saves it, goes to double precision and tail-calls `tail` by bra, which
// restores it from the stack and adds in single precision.
void hand_fpu_tail(Asm& a, const std::string& p) {
    a.label(p + "main");
    a.word(0x4F62);                                  // sts.l fpscr,@-r15
    a.movl(1, 0x000C0000u), a.word(n_(0x406A, 1));   // lds r1,fpscr (PR = 1)
    a.word(nm(0xF000, 0, 2));                        // fadd dr2,dr0
    a.b12(0xA000, p + "tail"), a.word(kNop);
    a.pool();
    a.label(p + "tail");  // (a prologue: a bra to it is a tail call)
    a.word(nm(0x2006, 15, 14)), a.word(nm(0x6006, 14, 15));  // mov.l r14,@-r15 ; mov.l @r15+,r14
    a.word(0x4F66), a.word(nm(0xF000, 0, 1));        // lds.l @r15+,fpscr ; fadd fr1,fr0
    a.word(kRts), a.word(kNop);
}

// FPU values the host compiler could know: 1 and 0 made by `float` from a
// small constant, fldi1, 1.0 through FPUL by fsts, and a literal denormal
// widened by fcnvsd, each met by an operand that may be a denormal (the runs'
// registers often are), which FPSCR.DN flushes: x * 1, x - 0, x / 1 in single
// and double precision mustn't be folded away to x.
void hand_fpu_consts(Asm& a, const std::string& p) {
    a.label(p + "main");
    a.movl(1, 0x00040000u), a.word(n_(0x406A, 1));  // lds r1,fpscr (single precision)
    a.word(imm(0xE000, 2, 1)), a.word(n_(0x405A, 2)), a.word(n_(0xF02D, 4));  // mov #1,r2 ; lds r2,fpul ; float fpul,fr4
    a.word(nm(0xF002, 5, 4));                                                  // fmul fr4,fr5
    a.word(imm(0xE000, 2, 0)), a.word(n_(0x405A, 2)), a.word(n_(0xF02D, 6));  // mov #0,r2 ; lds r2,fpul ; float fpul,fr6
    a.word(nm(0xF001, 7, 6));                                                  // fsub fr6,fr7
    a.word(n_(0xF09D, 8)), a.word(nm(0xF003, 9, 8));                           // fldi1 fr8 ; fdiv fr8,fr9
    a.word(n_(0xF09D, 10)), a.word(nm(0xF002, 11, 10));                        // fldi1 fr10 ; fmul fr10,fr11
    a.movl(3, 0x3F800000u), a.word(n_(0x405A, 3)), a.word(n_(0xF00D, 12));    // lds r3,fpul ; fsts fpul,fr12 (1.0)
    a.word(nm(0xF002, 13, 12));                                                // fmul fr12,fr13
    a.movl(1, 0x000C0000u), a.word(n_(0x406A, 1));  // lds r1,fpscr (double precision)
    a.word(imm(0xE000, 2, 1)), a.word(n_(0x405A, 2)), a.word(n_(0xF02D, 2));  // mov #1,r2 ; lds r2,fpul ; float fpul,dr2
    a.word(nm(0xF002, 0, 2));                                                  // fmul dr2,dr0
    a.movl(3, 0x807100B0u), a.word(n_(0x405A, 3)), a.word(n_(0xF0AD, 4));    // lds r3,fpul ; fcnvsd fpul,dr4 (a denormal)
    a.word(nm(0xF002, 4, 2));                                                  // fmul dr2,dr4
    a.movl(1, 0x00040000u), a.word(kRts), a.word(n_(0x406A, 1));              // rts ; lds r1,fpscr (single again)
    a.pool();
}

// fneg and fabs of a double register just written (fcnvsd), then used: the
// sign must change as the instruction says (MSVC joined the pair's halves with
// the whole double where its low half belonged, so the sign bit stayed set).
void hand_fpu_dsign(Asm& a, const std::string& p) {
    a.label(p + "main");
    a.movl(1, 0x000C0000u), a.word(n_(0x406A, 1));                            // lds r1,fpscr (double precision)
    a.movl(3, 0xBFC00000u), a.word(n_(0x405A, 3)), a.word(n_(0xF0AD, 4));    // lds r3,fpul ; fcnvsd fpul,dr4 (-1.5)
    a.word(n_(0xF04D, 4)), a.word(nm(0xF002, 4, 0));                           // fneg dr4 ; fmul dr0,dr4
    a.word(n_(0xF0AD, 6)), a.word(n_(0xF05D, 6)), a.word(nm(0xF000, 6, 0));   // fcnvsd fpul,dr6 ; fabs dr6 ; fadd dr0,dr6
    a.movl(3, 0x3FC00000u), a.word(n_(0x405A, 3)), a.word(n_(0xF0AD, 8));    // lds r3,fpul ; fcnvsd fpul,dr8 (1.5)
    a.word(n_(0xF04D, 8)), a.word(nm(0xF002, 8, 2));                           // fneg dr8 ; fmul dr2,dr8
    a.movl(1, 0x00040000u), a.word(kRts), a.word(n_(0x406A, 1));              // rts ; lds r1,fpscr (single again)
    a.pool();
}

const Hand kHand[] = {
    {"fib", hand_fib, 2},       {"mutual", hand_mutual, 3}, {"addr_table", hand_addr_table, 3}, {"far", hand_far, 2},
    {"prcall", hand_prcall, 2}, {"fpu", hand_fpu, 5},       {"state", hand_state, 3},           {"loop_calls", hand_loop_calls, 3},
    {"fpu_tail", hand_fpu_tail, 2}, {"fpu_consts", hand_fpu_consts, 1}, {"fpu_dsign", hand_fpu_dsign, 1},
};

struct Planned {
    bool hand;
    unsigned index;  // into kHand, or the random program's seed
};
struct Built {
    std::vector<uint16_t> image;
    std::vector<uint32_t> entries;
    std::vector<unsigned> functions;
    std::vector<std::vector<uint32_t>> written;  // each program's functions as written (some may be part of another)
};

// Emits one program at the assembler's position (4-byte aligned): its entry
// label, function count and the labels of its functions.
std::tuple<std::string, unsigned, std::vector<std::string>> emit(Asm& a, const Planned& p, unsigned k) {
    const std::string prefix = std::format("p{}_", k);
    if (p.hand) {
        kHand[p.index].emit(a, prefix);
        return {prefix + "main", kHand[p.index].functions, {prefix + "main"}};
    }
    ProgramGen g(a, p.index, prefix);
    const auto [entry, n] = g.generate();
    return {entry, n, g.names()};
}

// A program's functions: its entry, the functions it was written with that
// analysis found as functions (those called through pointers among them),
// and everything those call or tail-call directly.
std::vector<uint32_t> program_functions(const Cfg& cfg, uint32_t entry, const std::vector<uint32_t>& written) {
    std::vector<uint32_t> fns{entry};
    for (const uint32_t w : written)
        if (cfg.functions.contains(w) && std::ranges::find(fns, w) == fns.end()) fns.push_back(w);
    for (size_t i = 0; i < fns.size(); ++i) {
        const auto it = cfg.functions.find(fns[i]);
        if (it == cfg.functions.end()) continue;
        for (const auto* m : {&it->second.calls, &it->second.tail_jumps})
            for (const auto& [site, target] : *m)
                if (std::ranges::find(fns, target) == fns.end()) fns.push_back(target);
    }
    return fns;
}

// Whether a random program fits its branches' and literals' reach.
bool fits(uint32_t seed) {
    try {
        Asm a;
        ProgramGen(a, seed, "t_").generate();
        (void)a.finish();
        return true;
    } catch (const std::logic_error&) {
        return false;
    }
}

Built build(const std::vector<Planned>& plan, uint32_t seed) {
    std::mt19937 rng(seed);
    Asm a;
    a.word(kRts), a.word(kNop);  // the boot file's entry, a function on its own
    std::vector<std::string> names;  // each program's entry
    for (size_t k = 0; k < plan.size(); ++k)
        names.push_back(std::format("p{}_{}", k, plan[k].hand ? "main" : "f0")), a.long_of(names.back());
    if (a.here() > kPrograms0) throw std::runtime_error("too many programs for the table");
    while (a.here() < kPrograms0) a.word(filler(rng));
    Built b;
    std::vector<std::vector<std::string>> written;
    for (size_t k = 0; k < plan.size(); ++k) {
        while (a.here() % 16) a.word(filler(rng));
        for (int n = 0; n < 8; ++n) a.word(filler(rng));
        const auto [entry, fns, labels] = emit(a, plan[k], static_cast<unsigned>(k));
        if (entry != names[k]) throw std::logic_error("a program's entry label: " + entry);
        b.functions.push_back(fns);
        written.push_back(labels);
    }
    for (int n = 0; n < 64; ++n) a.word(filler(rng));
    b.image = a.finish();
    for (const std::string& n : names) b.entries.push_back(a.at(n));
    for (const auto& labels : written) {
        b.written.emplace_back();
        for (const std::string& n : labels) b.written.back().push_back(a.at(n));
    }
    return b;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        std::println(stderr, "usage: qilin_calltree_gen <dir> [random-programs [first-seed]]");
        return 2;
    }
    const std::filesystem::path dir = argv[1];
    const int randoms = argc > 2 ? std::atoi(argv[2]) : 160;
    // (Another first seed gives other random programs, for a longer look by hand; the test uses the default.)
    const uint32_t first_seed = argc > 3 ? static_cast<uint32_t>(std::strtoul(argv[3], nullptr, 10)) : 20261223u;
    try {
        std::vector<Planned> plan;
        for (unsigned h = 0; h < std::size(kHand); ++h) plan.push_back({true, h});
        unsigned skipped_fit = 0;
        for (uint32_t seed = first_seed; static_cast<int>(plan.size() - std::size(kHand)) < randoms; ++seed) {
            if (fits(seed)) plan.push_back({false, seed});
            else ++skipped_fit;
        }
        const auto to_bytes = [](const std::vector<uint16_t>& image) {
            std::vector<uint8_t> bytes;
            for (const uint16_t v : image) bytes.push_back(static_cast<uint8_t>(v)), bytes.push_back(static_cast<uint8_t>(v >> 8));
            return bytes;
        };
        // Pass 1: keep the programs whose functions are all found and lift.
        std::vector<Planned> kept;
        std::map<std::string, int> refused;
        {
            const Built b = build(plan, 1);
            // (QILIN_CALLTREE_IMAGE=<file>: the programs as a boot file, for `qilin cfg` or `qilin fpmode --list`.)
            if (const char* path = std::getenv("QILIN_CALLTREE_IMAGE"); path && *path) {
                const auto bytes = to_bytes(b.image);
                std::ofstream(path, std::ios::binary).write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
            }
            auto boot = BootFile::parse(to_bytes(b.image));
            if (!boot) throw std::runtime_error(boot.error());
            const Cfg cfg = analyse(*boot);
            const auto modes = fp_modes(*boot, cfg);
            const Lifter lifter(*boot, cfg, modes);
            for (size_t k = 0; k < plan.size(); ++k) {
                std::string why;
                for (const uint32_t f : program_functions(cfg, b.entries[k], b.written[k])) {
                    const auto it = cfg.functions.find(f);
                    if (it == cfg.functions.end()) {
                        why = std::format("{:08X} isn't found as a function", f);
                        for (const Rejected& rj : cfg.rejected)
                            if (rj.address == f) why += ": " + rj.reason;
                        break;
                    }
                    if (const LiftResult r = lifter.lift(it->second); !r.ok) {
                        why = std::format("{} (at {:08X})", r.why, r.fail_at);
                        break;
                    }
                }
                // (How many functions analysis makes of it may differ from how many were
                // written: code only a bra reaches is part of its caller unless it starts
                // with a prologue, and a branch to a prologue is a tail call.)
                if (why.empty()) {
                    kept.push_back(plan[k]);
                    continue;
                }
                if (plan[k].hand) throw std::runtime_error(std::format("hand-written program {} doesn't lift: {}", kHand[plan[k].index].name, why));
                ++refused[why.substr(0, why.find(':'))];
                if (refused.size() <= 40) std::println("calltree_gen: program {} (seed {}) left out: {}", k, plan[k].index, why);
            }
        }
        // Pass 2: the programs kept, lifted where they now are as the game build lifts.
        const Built b = build(kept, 2);
        auto boot = BootFile::parse(to_bytes(b.image));
        if (!boot) throw std::runtime_error(boot.error());
        const Cfg cfg = analyse(*boot);
        LiftOptions options;
        options.files = kFiles;
        const LiftSummary sum = write_lifted(*boot, cfg, {}, dir, options, "calltree");
        // Every program's functions lift. (Others may not: analysis also tries the
        // addresses in literal pools as functions, and a return address loaded
        // into PR by hand starts one in the middle of its function, whose FPU
        // code, taken as entered in the default mode, may not be.)
        std::set<uint32_t> failed;
        for (const auto& [why, list] : sum.failures) failed.insert(list.begin(), list.end());
        for (size_t k = 0; k < kept.size(); ++k)
            for (const uint32_t f : program_functions(cfg, b.entries[k], b.written[k]))
                if (!cfg.functions.contains(f) || failed.contains(f))
                    throw std::runtime_error(std::format("program {}'s function {:08X} doesn't lift in pass 2:\n{}", k, f, sum.report));
        std::set<uint32_t> local;
        for (const auto& [e, f] : cfg.functions) {
            for (const Switch& sw : f.switches) local.insert(sw.targets.begin(), sw.targets.end());
            for (const auto& [site, target] : f.computed_branches) local.insert(target);
        }
        std::string out = "// Generated by qilin_calltree_gen (synthetic code, no game data).\n#include \"cases.hpp\"\n\nnamespace qilin::calltree {\n\n";
        out += "extern const uint16_t kImage[] = {";
        for (size_t i = 0; i < b.image.size(); ++i) out += std::format("{}0x{:04X},", i % 16 ? "" : "\n    ", b.image[i]);
        out += std::format("\n}};\nextern const uint32_t kImageWords = {};\n\nextern const Program kPrograms[] = {{\n", b.image.size());
        for (size_t k = 0; k < kept.size(); ++k) {
            const std::string name = kept[k].hand ? kHand[kept[k].index].name : std::format("random {}", kept[k].index);
            out += std::format("    {{0x{:08X}u, {}u, {}, \"{}\"}},\n", b.entries[k], b.functions[k], kept[k].hand ? "true" : "false", name);
        }
        out += std::format("}};\nextern const uint32_t kProgramCount = {};\n\nextern const uint32_t kLocalTargets[] = {{", kept.size());
        for (const uint32_t t : local) out += std::format("0x{:08X}u, ", t);
        if (local.empty()) out += "0u";
        out += std::format("}};\nextern const uint32_t kLocalTargetCount = {};\n\n}}  // namespace qilin::calltree\n", local.size());
        {
            std::ofstream f(dir / "cases.cpp", std::ios::binary);
            f << out;
            if (!f) throw std::runtime_error("cannot write cases.cpp");
        }
        size_t total_refused = 0;
        for (const auto& [why, n] : refused) total_refused += n;
        std::println("calltree_gen: {} programs ({} hand-written), {} functions lifted ({} others not); {} random programs the lifter refuses, {} that didn't fit:",
                     kept.size(), std::size(kHand), sum.lifted, sum.failed, total_refused, skipped_fit);
        for (const auto& [why, n] : refused) std::println("  {:5}  {}", n, why);
        return 0;
    } catch (const std::exception& e) {
        std::println(stderr, "calltree_gen: {}", e.what());
        return 1;
    }
}
