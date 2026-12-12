// What Toy Commander's port gives the shared Dreamcast code (dreamcast/src/game.hpp).
#include "game.hpp"
#include "aspect.hpp"
#include "video.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>

#include "chain.hpp"
#include "library.hpp"
#include "natives.hpp"

namespace dreamcast::game {

// The interrupts, as Shinobi's handlers (shinobi/src/library.cpp, chain.cpp) take them.
void graphics_interrupt(qilin::rt::Context& c) { shinobi::graphics_interrupt(c); }
void system_bus_interrupt(qilin::rt::Context& c) { shinobi::system_bus_interrupt(c); }
void timer_interrupt(qilin::rt::Context& c, uint32_t intevt) { shinobi::timer_interrupt(c, intevt); }
void set_console(unsigned language, bool stereo) { shinobi::set_console(language, stereo); }
void on_sound_mode(void (*save)(bool stereo)) { shinobi::on_sound_mode(save); }
// The factor the projection reads (1, or what the screen mode switch, a native, widened it by).
float widening() { return qilin::rt::flt(qilin::rt::ld32(0x8C0A4120u)); }

// What the game's screen mode switch (0x8C018F42) does when its option
// changes, to any widening rather than its 4/3: the view of each of the four
// camera records in use (0x8C0D5904, 0x26C bytes each, in use when its first
// word has any of bits 0, 1, 3; the scaler 0x8C03D6C2) scaled at +40 and +84,
// one more value always (0x8C0C766C) and another while 0x8C0A4110's bit 3 is
// set (0x8C0C7408), the factor the projection reads and that new cameras take
// (0x8C0A4120) and the state word (0x8C0A410C).
void widen_to(float target) {
    using namespace qilin::rt;
    constexpr uint32_t kState = 0x8C0A410Cu, kFlags = 0x8C0A4110u, kFactor = 0x8C0A4120u;
    constexpr uint32_t kCameras = 0x8C0D5904u, kCameraSize = 0x26Cu, kAlways = 0x8C0C766Cu, kSometimes = 0x8C0C7408u;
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
    const uint32_t flags = qilin::rt::ld32(0x8C0A4110u);
    return !(flags & 8u) || (flags & 0x10u) || (qilin::rt::ld32(0x8C0A5A6Cu) & 0x800u);
}
hud::Viewports hud_viewports(const ta::Scene& scene) {
    using namespace qilin::rt;
    hud::Viewports out;
    static const bool trace = [] {  // set and not 0 (QILIN_TRACE_HUD=0 turned it on)
        const char* t = std::getenv("QILIN_TRACE_HUD");
        return t && *t && *t != '0';
    }();

    const uint32_t menu = ld32(0x8C0A5A6Cu);
    if (movie_playing()) return out;
    if (menu & 0x800u) {
        // 0x8C028114 draws the Screen Borders page using these temporary
        // values; B applies them (0x8C02846C) to the four saved insets.
        const auto inset = [](uint32_t at) { return float(std::min(ld32(at), 50u)); };
        const float left = inset(0x8C0D220Cu), top = inset(0x8C0D2210u);
        const float right = 639.0f - inset(0x8C0D2214u), bottom = 479.0f - inset(0x8C0D2218u);
        out.player[0] = {0, 0, 640, 480};
        out.safe[0] = {left, top, right - left, bottom - top};
        if (!hud::adjustment_frame(scene, out.safe[0])) return {};
        out.count = 1, out.preview = true;
        // Optional native layout diagnostics, including unchanged borders on resize.
        static hud::Rect last{};
        static float last_shape = 0;
        const float shape = video::screen_widening();
        if (trace && (last != out.safe[0] || last_shape != shape)) {
            last = out.safe[0], last_shape = shape;
            std::fprintf(stderr, "hud preview: %.0f,%.0f,%.0f,%.0f factor %.6f\n",
                         double(left), double(top), double(639 - right), double(479 - bottom), double(shape));
        }
        out.minimum_depth = flt(ld32(0x8C028240u)) - 0.02f; // HUD/frame layer; menu labels are farther back
        return out;
    }
    // Bits 0,1,5 persist in the menu system; the other bits select a page.
    // Do not reposition the main/options menus or their animated models.
    if (menu & ~0x23u) return out;
    // The mission loop (0x8C0271F0) uses bit 1 for play and bit 4 for
    // pause; bits 7/8 enter/leave the mission. Camera rectangles are the
    // integer x/y/width/height used by 0x8C03EC90's viewport clip.
    const uint32_t flags = ld32(0x8C0A4110u);
    if (!(flags & 2u) || (flags & 0x190u)) return out;
    for (unsigned i = 0; i < 4; ++i) {
        const uint32_t camera = 0x8C0D5904u + i * 0x26Cu;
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
