// Native replacements for guest functions (rt::provide). Each one does what
// its guest code does, as analysis of that code shows (docs/code-analysis.md),
// with what reaches hardware done the host's way. The natives both games
// share are in shinobi/src/library.cpp; these are Toy Commander's own.
#include "natives.hpp"

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "game.hpp"
#include "interrupts.hpp"
#include "save_history.hpp"
#include "settings.hpp"
#include "system.hpp"
#include "video.hpp"

namespace toycommander {

using namespace dreamcast;

namespace rt = qilin::rt;

namespace {

// 0x8C0B487A, Shinobi's exit: on the console, interrupts masked, its
// libraries shut down and a jump to the boot ROM's start (its menu). The
// port's equivalent is to quit.
void shinobi_exit(rt::Context&) {
    rt::log("the game exited to the console's menu (Shinobi's exit, 0x8C0B487A)");
    finish_saves();
    std::fflush(nullptr);
    std::_Exit(0);
}

// 0x8C0BADE0, Shinobi's boot of the next program: with a program named
// (0x8C0BCFE0 puts the name at 0x8C0080F0 and sets 0x8C0080FC), the boot
// ROM loads and runs it; without, it returns to its menu. The port runs one
// program, this one: a name stops, naming it; no name quits.
void shinobi_boot_next(rt::Context& c) {
    if (rt::ld8(0x8C0080FCu) == 1) {
        // The name as text (its 12 bytes, to a NUL; anything unprintable as '?'), then the stop
        // with its first word.
        char name[13] = {};
        for (uint32_t k = 0; k < 12; ++k) {
            const uint32_t ch = rt::ld8(0x8C0080F0u + k);
            if (ch == 0) break;
            name[k] = ch >= 0x20 && ch < 0x7F ? static_cast<char>(ch) : '?';
        }
        rt::log("the game asks the boot ROM to run another program, \"%s\": this port runs only this one", name);
        throw rt::Stop{rt::Stop::Unsupported, 0x8C0BADE0u, rt::ld32(0x8C0080F0u)};
    }
    shinobi_exit(c);
}

// 0x8C0C1078, 0x8C0C108C, 0x8C0C10A0: the boot ROM's font (its address, and
// locking and unlocking it). The font is the boot ROM's own, and the port has
// no boot ROM: stop if the game ever draws with it, each naming its own address.
void rom_font_address(rt::Context&) { throw rt::Stop{rt::Stop::Unsupported, 0x8C0C1078u, 0}; }
void rom_font_lock(rt::Context&) { throw rt::Stop{rt::Stop::Unsupported, 0x8C0C108Cu, 0}; }
void rom_font_unlock(rt::Context&) { throw rt::Stop{rt::Stop::Unsupported, 0x8C0C10A0u, 0}; }

// 0x8C0B27E4: sets up a three-word record at r4 as {0, r5, 0} and returns
// r4 (the middleware gives it a 0x400-byte block it just allocated). r6 ends 0.
void shinobi_record_init_8C0B27E4(rt::Context& c) {
    rt::st32(c.r[4], 0), rt::st32(c.r[4] + 4, c.r[5]), rt::st32(c.r[4] + 8, 0);
    c.r[6] = 0, c.r[0] = c.r[4];
}

// 0x8C04C700: plays a movie, r4 its file's name, to its end or until the
// player skips it; returns in r0 whether it was skipped (0x8C0DF1F4, which
// its input callback sets). A native only so the port knows a movie is on
// screen: the movies are 4:3 pictures, shown at 4:3 even in the game's 16:9
// mode (game::movie_playing). Otherwise it does what the guest code does,
// call for call, in the same frame (0x254 bytes below the saved PR): the
// busy count up (0x8C04F482), the skip flag cleared, the player's record at
// sp + 4 set up with its callbacks (0x8C06D268), the name copied into it
// (0x8C067E90, its arguments in r0 and r1), its buffer size and mode
// (0x100000, 6) stored, the movie played (0x8C06D3E2), the busy count down
// (0x8C04F4D8).
std::atomic<int> g_movies{0};
void play_movie(rt::Context& c) {
    constexpr uint32_t kFrame = 0x254, kSkipped = 0x8C0DF1F4u;
    const uint32_t name = c.r[4], pr = c.pr;
    c.r[15] -= 4;
    rt::st32(c.r[15], pr);
    c.r[15] -= kFrame;
    const uint32_t sp = c.r[15];
    rt::st32(sp, name);
    rt::call_guest(c, 0x8C04F482u);
    rt::st32(kSkipped, 0);
    c.r[4] = sp + 4, c.r[5] = 0x8C04C6ECu, c.r[6] = 0x8C06DC30u;
    rt::call_guest(c, 0x8C06D268u);
    c.r[0] = sp + 0xC0, c.r[1] = rt::ld32(sp);
    rt::call_guest(c, 0x8C067E90u);
    rt::st32(sp + 0x1E0, 0x00100000u), rt::st32(sp + 0x218, 6);
    c.r[4] = sp + 4;
    {
        // Counted down however the player's call ends: a stop or a guest thread's unwinding
        // left the count up, and the game shown at 4:3 for good after.
        struct Playing {
            Playing() { ++g_movies; }
            ~Playing() { --g_movies; }
            Playing(const Playing&) = delete;
            Playing& operator=(const Playing&) = delete;
        } playing;
        rt::call_guest(c, 0x8C06D3E2u);
    }
    rt::call_guest(c, 0x8C04F4D8u);
    c.r[0] = rt::ld32(kSkipped);
    c.r[15] = sp + kFrame;
    c.pr = rt::ld32(c.r[15]);
    c.r[15] += 4;
}

// The screen mode switch (0x8C018F42): the cameras widened for the screen,
// not for the game's option (game.cpp's widen_to).
void screen_mode_switch(rt::Context&) { dreamcast::game::widen_to(dreamcast::game::menu_scene() ? 1.0f : dreamcast::video::screen_widening()); }

// The frame rate (docs/runtime.md, "Frame rate"). The game is paced by its own clock: each
// picture the engine (0x8C04F436) takes the milliseconds since the last from timer 0 (0x8C04F388,
// through Shinobi's timer: 0x8C0A76C0) as an int (0x8C0A76C8) and a float (0x8C0A76CC) and adds
// them to the game's time (0x8C0A76C4), which everything that moves goes by. How often it draws
// is Kamui 2's: a picture every n vertical blanks, n - 1 at 0x8C10FC80, which each render takes
// (0x8C088D3C) and the blank counts down (0x8C0884B0). The game asks for 2 (30 a second) when a
// mission starts or goes on after its pause (0x8C019E46, 0x8C027332, 0x8C02741C) and 1 (60) in
// its pause and when the mission ends (0x8C0272F6, 0x8C025C62). With a frame rate chosen, a
// mission is drawn every blank and the blank comes at that rate (dreamcast::set_blank_rate);
// the menus, the pause and movies keep the console's 60 a second.
constexpr uint32_t kWaitBlanks = 0x8C10FC80u;   // Kamui 2's blanks a picture, less one
constexpr uint32_t kWaitLimit = 0x8C10FCB8u;    // set by r4 <= 0 only (the engine's set-up)
constexpr double kConsoleRate = 60.0;           // the console's vertical blank (VGA, NTSC)

uint32_t g_asked = 0;                           // the blanks a picture the game asked for (0: none yet)
unsigned g_rate = kFrameRateOriginal;           // the player's choice (Settings::frame_rate)
double g_display_hz = 0;                        // the display's refresh, for kFrameRateDisplay
uint32_t g_blanks = 0;                          // what's applied: Kamui 2's blanks a picture (0: nothing yet)
double g_blank_hz = kConsoleRate;               // and the blank's rate (0: unlimited's 1 ms)

// The rate a mission is drawn at, or 0 for the game's own.
double chosen_rate() {
    switch (g_rate) {
    case kFrameRateOriginal: return 0;
    case kFrameRateDisplay: return g_display_hz > 30.0 ? g_display_hz : kConsoleRate;
    case kFrameRateUnlimited: return kFrameRateMax;
    default: return g_rate;
    }
}

// Kamui 2's blanks a picture and the blank's rate, for what the game asked and the player chose;
// written only when they change (or the game asked again: its own value was just stored).
void apply_frame_rate(bool asked) {
    if (g_asked == 0) {  // before the game's first call, or the engine's set-up form: its own
        if (g_blank_hz != kConsoleRate) dreamcast::set_blank_rate(kConsoleRate);
        g_blanks = 0, g_blank_hz = kConsoleRate;
        return;
    }
    const double rate = g_asked >= 2 && !movie_playing() ? chosen_rate() : 0;
    const bool faster = rate > kConsoleRate / g_asked;
    const uint32_t blanks = faster ? 1u : g_asked;
    const double hz = !faster ? kConsoleRate : g_rate == kFrameRateUnlimited ? 0.0 : rate;
    if (!asked && blanks == g_blanks && hz == g_blank_hz) return;
    rt::st32(kWaitBlanks, blanks - 1);
    g_blanks = blanks, g_blank_hz = hz;
    dreamcast::set_blank_rate(hz);
}

// 0x8C04C050, Kamui 2's kmSetWaitVsyncCount: r4 > 0, a picture every r4 blanks (0x8C10FC80 =
// r4 - 1); r4 <= 0, -r4 of them and 0x8C10FCB8 = 1 - r4. Returns 0. As the guest code, but that
// a mission's 2 is applied as the frame rate chosen.
void wait_vsync_count(rt::Context& c) {
    const uint32_t n = c.r[4];
    const bool positive = static_cast<int32_t>(n) > 0;
    const uint32_t blanks = positive ? n : 0u - n;
    if (!positive) rt::st32(kWaitLimit, blanks + 1);
    rt::st32(kWaitBlanks, blanks - 1);
    g_asked = positive ? blanks : 0;
    apply_frame_rate(true);
    c.r[0] = 0;
}

// 0x8C058368 submits a packed-colour vertex through the store queue. The
// menu backdrop (0x8C029034) takes 36 angular steps of 0x71C, stopping
// 16 angle units short of a full turn. Close the last wedge with the same
// inner and outer endpoints as the first, before the vertex reaches the TA.
void submit_colour_vertex(rt::Context& c) {
    const uint32_t vertex = c.r[4], colour = c.r[5];
    uint32_t x = rt::ld32(vertex + 4), y = rt::ld32(vertex + 8);
    const uint32_t z = rt::ld32(vertex + 12);
    constexpr uint32_t kOuterEdge = 0x8C0291C6u, kInnerEdge = 0x8C029292u;
    if ((c.pr == kOuterEdge || c.pr == kInnerEdge) && c.r[10] == 1) {
        // The backdrop keeps its centre in r9 and its inner/outer radii
        // in the first two stack slots. r10 counts down the wedges.
        const uint32_t centre = c.r[9], frame = c.r[15];
        const float radius = rt::flt(rt::ld32(frame + (c.pr == kOuterEdge ? 4u : 0u)));
        x = rt::bits(rt::flt(rt::ld32(centre)) + radius);
        y = rt::ld32(centre + 4);
    }
    const uint32_t queue = c.r[14];
    rt::st32(queue + 24, colour);
    rt::st32(queue + 12, z);
    rt::st32(queue + 8, y);
    rt::st32(queue + 4, x);
    rt::st32(queue, c.r[6]);
    QILIN_PC(0x8C058384u);
    rt::pref(queue, 0x8C058384u);
    c.r[0] = x, c.r[4] = z, c.r[5] = y, c.r[7] = queue, c.r[14] = queue + 32;
}

const rt::Provided kNatives[] = {
    {0x8C04C050u, "wait_vsync_count", wait_vsync_count},
    {0x8C04C700u, "play_movie", play_movie},
    {0x8C018F42u, "screen_mode_switch", screen_mode_switch},
    {0x8C058368u, "submit_colour_vertex", submit_colour_vertex},
    {0x8C0B487Au, "shinobi_exit", shinobi_exit},
    {0x8C0BADE0u, "shinobi_boot_next", shinobi_boot_next},
    {0x8C0C1078u, "rom_font_address", rom_font_address},
    {0x8C0C108Cu, "rom_font_lock", rom_font_lock},
    {0x8C0C10A0u, "rom_font_unlock", rom_font_unlock},
    {0x8C0B27E4u, "shinobi_record_init_8C0B27E4", shinobi_record_init_8C0B27E4},
};

}  // namespace

void provide_natives() { rt::provide(kNatives); }
bool movie_playing() { return g_movies.load(std::memory_order_relaxed) > 0; }

void set_frame_rate(unsigned rate, double display_hz) {
    g_rate = rate;
    g_display_hz = rate == kFrameRateDisplay ? display_hz : 0;
    apply_frame_rate(false);
}

}  // namespace toycommander
