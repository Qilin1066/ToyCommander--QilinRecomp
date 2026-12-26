// What Toy Racer's port gives the shared Dreamcast code (dreamcast/src/game.hpp).
#include "game.hpp"
#include "aspect.hpp"
#include "video.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "chain.hpp"
#include "draw_distance.hpp"
#include "library.hpp"
#include "build.hpp"
#include "natives.hpp"
#include "program.hpp"

namespace dreamcast::game {

using toyracer::kGame;

bool menu_scene() {
    if (program::unchecked()) return true;
    const uint32_t flags = qilin::rt::ld32(kGame.flags);
    return !(flags & 4u) || (flags & 0x1008u);
}
hud::Viewports hud_viewports(const ta::Scene& scene) {
    using namespace qilin::rt;
    hud::Viewports out;
    if (program::unchecked()) return out;
    const uint32_t flags = ld32(kGame.flags);
    const uint32_t page = ld32(kGame.page);
    // 0x8C046314 draws the native Screen Borders page directly from the
    // saved insets. Subpage 10 plus all nine actual panel patches prevents a
    // stale menu state from affecting another scene.
    if (menu_scene() && page == 10u) {
        // Input can update the saved integers before the previously submitted
        // PVR scene is consumed. Read that scene's actual frame bounds so a
        // held adjustment never alternates between edge and menu placement.
        const float depth = flt(ld32(kGame.borders_near));
        float left = 640, top = 480, right = 0, bottom = 0;
        for (unsigned list = ta::kOpaque; list <= ta::kPunchThrough; ++list)
        for (const auto& strip : scene.strips(ta::List(list))) {
            if (strip.count < 3 || size_t(strip.first) + strip.count > scene.vertices.size()) continue;
            bool frame_layer = true;
            for (unsigned k = 0; frame_layer && k < strip.count; ++k) {
                const auto& v = scene.vertices[strip.first + k];
                frame_layer = v.z == depth && std::isfinite(v.x) && std::isfinite(v.y);
            }
            if (!frame_layer) continue;
            for (unsigned k = 0; k < strip.count; ++k) {
                const auto& v = scene.vertices[strip.first + k];
                left = std::min(left, v.x), top = std::min(top, v.y);
                right = std::max(right, v.x), bottom = std::max(bottom, v.y);
            }
        }
        const hud::Rect safe{left, top, right - left, bottom - top};
        if (left >= 0 && top >= 0 && right <= 640 && bottom <= 480 && hud::adjustment_frame(scene, safe, 32)) {
            out.player[0] = {0, 0, 640, 480};
            out.safe[0] = safe;
            out.count = 1, out.preview = true, out.frame_tile = 32;
            out.maximum_depth = flt(ld32(kGame.borders_far)) + 0.000001f;
            out.minimum_depth = flt(ld32(kGame.borders_near)) - 0.000001f;
        }
    } else if (!menu_scene()) {
        // 0x8C02C9A0 builds the integer viewport and floating safe rectangle
        // for each local camera. The remaining four records are AI racers.
        for (unsigned i = 0; i < 4; ++i) {
            const uint32_t camera = kGame.cameras + i * kGame.camera_size;
            if (!(ld32(camera) & 1u) || !ld32(camera + 0x78u)) continue;
            hud::Rect r{float(ld32(camera + 0x58u)), float(ld32(camera + 0x5Cu)),
                        float(ld32(camera + 0x60u)), float(ld32(camera + 0x64u))};
            if (!(r.width > 0 && r.height > 0 && r.x + r.width <= 640 && r.y + r.height <= 480)) continue;
            const auto value = [camera](uint32_t offset) { return flt(ld32(camera + offset)); };
            const float left = value(0x68u), top = value(0x6Cu), right = value(0x70u), bottom = value(0x74u);
            if (!(left >= r.x && top >= r.y && right <= r.x + r.width && bottom <= r.y + r.height && right > left && bottom > top)) continue;
            out.player[out.count] = r;
            out.safe[out.count++] = {left, top, right - left, bottom - top};
        }
    }
    static const bool trace = [] {  // set and not 0 (QILIN_TRACE_HUD=0 turned it on)
        const char* t = std::getenv("QILIN_TRACE_HUD");
        return t && *t && *t != '0';
    }();
    static hud::Viewports last;
    static float last_shape = 0;
    static uint32_t last_flags = ~0u, last_page = ~0u;
    const float shape = video::screen_widening();
    if (trace && (last.count != out.count || last.player != out.player || last.safe != out.safe || last.preview != out.preview || last_shape != shape || last_flags != flags || last_page != page)) {
        last = out, last_shape = shape, last_flags = flags, last_page = page;
        std::fprintf(stderr, "racer hud: game %08X page %u count %u preview %u factor %.6f borders %u,%u,%u,%u\n", flags, page, out.count, unsigned(out.preview), double(shape), ld32(kGame.borders), ld32(kGame.borders + 4), ld32(kGame.borders + 8), ld32(kGame.borders + 12));
        for (unsigned i = 0; i < out.count; ++i) {
            const auto& r = out.player[i]; const auto& s = out.safe[i];
            std::fprintf(stderr, "  player %u rect %.0f,%.0f %.0fx%.0f safe %.0f,%.0f %.0fx%.0f\n", i,
                         double(r.x), double(r.y), double(r.width), double(r.height),
                         double(s.x), double(s.y), double(s.width), double(s.height));
        }
    }
    return out;
}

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

// What the game's screen mode switch (0x8C01AC4E) does when its option
// changes, to any widening rather than its 4/3: the view of each of the four
// camera records in use (0x8C109124, 0x438 bytes each, in use when its first
// word's bit 0 is set; the scaler 0x8C02BAD0) scaled at +72 and +156, one
// more value while 0x8C0ADDC0's bit 2 is set (0x8C1045D0), the factor the
// projection reads and that new cameras take (0x8C0ADDD0) and the state word
// (0x8C0ADDBC).
void widen_to(float target) {
    using namespace qilin::rt;
    if (program::unchecked()) return;
    shinobi::extend_camera_distance(kGame.cameras, kGame.camera_size, 1u, std::array<uint32_t, 2>{0x2Cu, 0x80u},
                                    0x8C1A3F60u, 0x8C1A3F70u);
    constexpr uint32_t kState = kGame.state, kFlags = kGame.flags, kFactor = kGame.factor;
    constexpr uint32_t kCameras = kGame.cameras, kCameraSize = kGame.camera_size, kSometimes = kGame.sometimes;
    target = aspect::valid(target);
    const float applied = flt(ld32(kFactor));
    if (target == applied || !(applied > 0.0f)) return;
    const float ratio = target / applied;
    const auto scale = [ratio](uint32_t at) { st32(at, bits(flt(ld32(at)) * ratio)); };
    for (uint32_t k = 0; k < 4; ++k) {
        const uint32_t camera = kCameras + k * kCameraSize;
        if (ld32(camera) & 1u) scale(camera + 72), scale(camera + 156);
    }
    if (ld32(kFlags) & 4u) scale(kSometimes);
    st32(kState, target != 1.0f ? 1u : 0u);
    st32(kFactor, bits(target));
}
// Toy Racer has no movies (its logos are pictures it draws).
bool movie_playing() { return false; }
// The race goes by the engine's clock, so it can be drawn at any rate (natives.cpp).
bool frame_rate_choice() { return true; }
void set_frame_rate(unsigned rate, double display_hz) { toyracer::set_frame_rate(rate, display_hz); }

}  // namespace dreamcast::game
