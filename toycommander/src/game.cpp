// What Toy Commander's port gives the shared Dreamcast code (dreamcast/src/game.hpp).
#include "game.hpp"
#include "aspect.hpp"
#include "video.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>

#include "chain.hpp"
#include "draw_distance.hpp"
#include "library.hpp"
#include "build.hpp"
#include "natives.hpp"
#include "program.hpp"

namespace dreamcast::game {

using toycommander::kGame;

// The interrupts, as Shinobi's handlers (shinobi/src/library.cpp, chain.cpp) take them.
void graphics_interrupt(qilin::rt::Context& c) { shinobi::graphics_interrupt(c); }
void system_bus_interrupt(qilin::rt::Context& c) { shinobi::system_bus_interrupt(c); }
void timer_interrupt(qilin::rt::Context& c, uint32_t intevt) { shinobi::timer_interrupt(c, intevt); }
void set_console(unsigned language, bool stereo) { shinobi::set_console(language, stereo); }
// (Its text files: English, French, German and Spanish. A build the port doesn't know may have others.)
bool has_language(unsigned language) { return !program::unchecked() && language >= 1 && language <= 4; }
void on_sound_mode(void (*save)(bool stereo)) { shinobi::on_sound_mode(save); }
// The factor the projection reads (1, or what the screen mode switch, a native, widened it by).
// (1 for another build: unchecked, the game's places aren't known.)
float widening() { return program::unchecked() ? 1.0f : qilin::rt::flt(qilin::rt::ld32(kGame.factor)); }

// What the game's screen mode switch (0x8C018F42) does when its option
// changes, to any widening rather than its 4/3: the view of each of the four
// camera records in use (kGame.cameras, 0x8C0D5904, 0x26C bytes each, in use when its first
// word has any of bits 0, 1, 3; the scaler 0x8C03D6C2) scaled at +40 and +84,
// one more value always (0x8C0C766C) and another while 0x8C0A4110's bit 3 is
// set (0x8C0C7408), the factor the projection reads and that new cameras take
// (0x8C0A4120) and the state word (0x8C0A410C).
void widen_to(float target) {
    using namespace qilin::rt;
    if (program::unchecked()) return;
    shinobi::extend_camera_distance(kGame.cameras, kGame.camera_size, 11u, std::array<uint32_t, 1>{0x0Cu},
                                    0x8C0FD5ECu, 0x8C0FD5FCu);
    constexpr uint32_t kState = kGame.state, kFlags = kGame.flags, kFactor = kGame.factor;
    constexpr uint32_t kCameras = kGame.cameras, kCameraSize = kGame.camera_size, kAlways = kGame.always, kSometimes = kGame.sometimes;
    target = aspect::valid(target);
    const float applied = flt(ld32(kFactor));
    if (target == applied || !(applied > 0.0f)) return;
    const float ratio = target / applied;
    const auto scale = [ratio](uint32_t at) { st32(at, bits(flt(ld32(at)) * ratio)); };
    for (uint32_t k = 0; k < 4; ++k) {
        const uint32_t camera = kCameras + k * kCameraSize;
        if (ld32(camera) & 11u) scale(camera + 40), scale(camera + 84);
    }
    scale(kAlways);
    if (ld32(kFlags) & 8u) scale(kSometimes);
    st32(kState, target != 1.0f ? 1u : 0u);
    st32(kFactor, bits(target));
}
bool movie_playing() { return toycommander::movie_playing(); }
// The game goes by its own clock, so a mission can be drawn at any rate (natives.cpp).
bool frame_rate_choice() { return true; }
void set_frame_rate(unsigned rate, double display_hz) { toycommander::set_frame_rate(rate, display_hz); }
bool menu_scene() {
    if (program::unchecked()) return true;
    const uint32_t flags = qilin::rt::ld32(kGame.flags);
    return !(flags & 8u) || (flags & 0x10u) || (qilin::rt::ld32(kGame.menu) & 0x800u);
}
hud::Viewports hud_viewports(const ta::Scene& scene) {
    using namespace qilin::rt;
    hud::Viewports out;
    static const bool trace = [] {  // set and not 0 (QILIN_TRACE_HUD=0 turned it on)
        const char* t = std::getenv("QILIN_TRACE_HUD");
        return t && *t && *t != '0';
    }();

    if (program::unchecked()) return out;
    const uint32_t menu = ld32(kGame.menu);
    if (movie_playing()) return out;
    // The Screen Borders page, from the submitted scene: the guest's insets can
    // already be the next picture's, and its page bit is clear from the page's
    // drawing (0x8C030FBA) to its next update, when a render can start too.
    // Such a render took the page for another menu, and the HUD jumped to the
    // 4:3 layout for one picture (issue #6).
    static hud::AdjustmentPage borders;
    const float borders_depth = flt(ld32(kGame.borders_depth)) - 0.02f;
    // (Nor may the page's very first picture be such a render: with no page bit at all outside play,
    // the scene alone tells.)
    const bool page = (menu & 0x800u) || (!(menu & ~0x23u) && menu_scene());
    const auto frame = borders.frame(page, scene, {0, 0, 639, 479}, 50, borders_depth);
    if ((menu & 0x800u) && !frame) return out;
    if (frame) {
        out.minimum_depth = borders_depth;
        out.player[0] = {0, 0, 640, 480};
        out.safe[0] = *frame;
        out.count = 1, out.preview = true;

        static hud::Rect last{};
        static float last_shape = 0;
        const float shape = video::screen_widening();
        if (trace && (last != *frame || last_shape != shape)) {
            last = *frame, last_shape = shape;
            std::fprintf(stderr, "hud preview: %.0f,%.0f,%.0f,%.0f factor %.6f\n",
                         double(frame->x), double(frame->y), double(639 - frame->x - frame->width),
                         double(479 - frame->y - frame->height), double(shape));
        }
        return out;
    }
    // Bits 0,1,5 persist in the menu system; the other bits select a page.
    // Do not reposition the main/options menus or their animated models.
    if (menu & ~0x23u) return out;
    // The mission loop (0x8C0271F0) uses bit 1 for play and bit 4 for
    // pause; bits 7/8 enter/leave the mission. Camera rectangles are the
    // integer x/y/width/height used by 0x8C03EC90's viewport clip.
    const uint32_t flags = ld32(kGame.flags);
    if (!(flags & 2u) || (flags & 0x190u)) return out;
    for (unsigned i = 0; i < 4; ++i) {
        const uint32_t camera = kGame.cameras + i * kGame.camera_size;
        if (!(ld32(camera) & 11u) || !ld32(camera + 0x84u)) continue;
        hud::Rect r{float(ld32(camera + 0x64u)), float(ld32(camera + 0x68u)),
                    float(ld32(camera + 0x6Cu)), float(ld32(camera + 0x70u))};
        if (r.width > 0 && r.height > 0 && r.x + r.width <= 640 && r.y + r.height <= 480) {
            const auto value = [camera](uint32_t offset) { return flt(ld32(camera + offset)); };
            const float left = value(0x74u), top = value(0x78u), right = value(0x7Cu), bottom = value(0x80u);
            if (!(left >= r.x && top >= r.y && right <= r.x + r.width && bottom <= r.y + r.height && right > left && bottom > top)) continue;
            out.player[out.count] = r;
            out.safe[out.count++] = {left, top, right - left, bottom - top};
        }
    }
    static hud::Viewports last;
    static float last_shape = 0;
    const float shape = video::screen_widening();
    if (trace && (last.count != out.count || last.player != out.player || last.safe != out.safe || last_shape != shape)) {
        last = out, last_shape = shape;
        std::fprintf(stderr, "hud cameras: menu %08X game %08X count %u factor %.6f\n", menu, flags, out.count, double(shape));
        for (unsigned i = 0; i < out.count; ++i) {
            const auto& player = out.player[i];
            const auto& safe = out.safe[i];
            std::fprintf(stderr, "  player %u rect %.0f,%.0f %.0fx%.0f safe %.0f,%.0f %.0fx%.0f\n", i,
                         double(player.x), double(player.y), double(player.width), double(player.height),
                         double(safe.x), double(safe.y), double(safe.width), double(safe.height));
        }
    }
    return out;
}

}  // namespace dreamcast::game
