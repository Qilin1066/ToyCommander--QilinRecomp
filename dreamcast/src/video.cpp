// The port's screen (video.hpp).
#include "video.hpp"
#include "aspect.hpp"
#include "video_options.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <iterator>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include <SDL3/SDL.h>

#include "clock.hpp"
#include "game.hpp"
#include "guest.hpp"
#include "menu.hpp"
#include "pvr.hpp"
#include "qilin/host/display.hpp"
#include "qilin/host/paths.hpp"
#include "renderer.hpp"
#include "save_history.hpp"
#include "sound.hpp"
#include "settings.hpp"
#include "system.hpp"
#include "ta.hpp"

namespace dreamcast::video {

namespace rt = qilin::rt;

namespace {

std::unique_ptr<qilin::host::Display> g_display;
std::unique_ptr<renderer::Renderer> g_renderer;
Settings g_settings;
std::filesystem::path g_data;
std::unique_ptr<Menu> g_menu;
std::thread::id g_thread;
std::string g_shot_folder;
uint64_t g_shot_every = 60, g_pictures = 0;
uint32_t g_scale = 2, g_last_drawn = 0;
uint32_t g_shown_width = 0, g_shown_height = 0;  // the last picture shown (F9's capture)
// QILIN_SHOT_SCREEN=1 (headless): each shot also as the screen shows it (screen_<n>.ppm: the
// window's picture after scaling, SMAA, FSR and the look), at the headless target's size.
bool g_shot_screen = false;
uint32_t g_target_width = 0, g_target_height = 0;
bool g_drawn = false;  // a render since the last picture shown
// The widening the screen asks for (screen_widening), kept by the window's
// thread for the guest's.
std::atomic<float> g_screen_widening{1.0f};

// Headless resize regression runs: QILIN_RESIZE=540x960@3000,720x720@3200,...
// Uses real display extents and the normal camera/renderer resize path.
void scripted_resize() {
    struct Resize { unsigned width, height; uint64_t from; };
    static const std::vector<Resize> sizes = [] {
        std::vector<Resize> out;
        const char* raw = std::getenv("QILIN_RESIZE");
        if (!raw) return out;
        const std::string all = raw;
        for (size_t at = 0; at < all.size();) {
            size_t end = all.find(',', at);
            if (end == std::string::npos) end = all.size();
            const std::string item = all.substr(at, end - at);
            unsigned width = 0, height = 0;
            unsigned long long from = 0;
            int consumed = 0;
            if (std::sscanf(item.c_str(), "%ux%u@%llu%n", &width, &height, &from, &consumed) != 3 ||
                size_t(consumed) != item.size() || width < 64 || height < 64 || width > 8192 || height > 8192 ||
                (!out.empty() && from <= out.back().from))
                rt::fatal("QILIN_RESIZE: ordered <width>x<height>@<picture>, each side 64 to 8192");
            out.push_back({width, height, from});
            at = end + 1;
        }
        return out;
    }();
    static size_t next = 0;
    while (next < sizes.size() && g_pictures >= sizes[next].from) {
        const auto& size = sizes[next++];
        if (!g_display->resize_headless(size.width, size.height)) rt::fatal("QILIN_RESIZE is for headless runs");
        g_target_width = size.width, g_target_height = size.height;
    }
}

void measure_screen() {
    scripted_resize();
    // The screen's shape, or the shape the settings ask for (aspect): the window letterboxes or
    // pillarboxes a picture of another shape.
    const float ratio = g_display->screen_aspect();
    if (ratio > 0.0f) g_screen_widening.store(aspect::factor(aspect_ratio(g_settings, ratio)), std::memory_order_relaxed);
}

// iPadOS: the app in the background (the display saw it at its last poll):
// the game parks here, on the window's thread, with its time stopped and its
// sound paused, and nothing drawn (the system allows no GPU work there);
// nothing extra is saved. It goes on where it was once the app is in front
// again (the display makes its images again at the next present).
// `time_stopped`: the caller (the settings menu) has stopped the time
// already, and starts it again itself. Nothing to do elsewhere.
void park_in_background(bool time_stopped) {
    if (!g_display->in_background()) return;
    if (!time_stopped) pause_guest_time(true);
    sound::set_paused(true);
    while (g_display->in_background()) {
        if (!g_display->poll()) {
            std::fflush(nullptr);
            std::_Exit(0);
        }
        SDL_Delay(50);  // the system suspends the app meanwhile: this only runs on the way in and out
    }
    sound::set_paused(false);
    if (!time_stopped) pause_guest_time(false);
}

// The registers the renderer reads (the console's names).
constexpr uint32_t kFbRCtrl = 0x005F8044u, kFbRSof1 = 0x005F8050u, kFbRSize = 0x005F805Cu, kFbWSof1 = 0x005F8060u,
                   kSpgControl = 0x005F80D0u;
constexpr uint32_t kParamBase = 0x005F8020u, kFbXClip = 0x005F8068u, kFbYClip = 0x005F806Cu, kIspBackgndD = 0x005F8088u,
                   kIspBackgndT = 0x005F808Cu, kTextControl = 0x005F80E4u, kIspFeedCfg = 0x005F8098u, kShadowScale = 0x005F8074u, kPalRamCtrl = 0x005F8108u, kFogTable = 0x005F8200u,
                   kFogColRam = 0x005F80B0u, kFogColVert = 0x005F80B4u, kFogDensity = 0x005F80B8u, kFogClampMax = 0x005F80BCu,
                   kFogClampMin = 0x005F80C0u;

float as_float(uint32_t w) {
    float f;
    std::memcpy(&f, &w, 4);
    return f;
}

// The background plane: ISP_BACKGND_T points at its instruction words and
// three vertices in the parameter memory (video memory's 32-bit view), which
// the game's library writes there itself. Drawn as the parallelogram they
// span, at ISP_BACKGND_D's depth.
void background(renderer::Source& src) {
    const uint32_t t = pvr_register(kIspBackgndT);
    const uint32_t at = (pvr_register(kParamBase) & 0x00F00000u) + ((t >> 3) & 0x1FFFFFu) * 4u;
    const uint32_t skip = (t >> 24) & 7u, vertex_words = 3u + skip, offset = t & 7u;
    if (t & (1u << 27)) throw rt::Stop{rt::Stop::Unsupported, 0, t};  // a background with two volumes
    if (at + (3u + (offset + 3u) * vertex_words) * 4u > (8u << 20)) throw rt::Stop{rt::Stop::Unsupported, 0, t};
    const auto word = [&](uint32_t k) {
        uint32_t w;
        std::memcpy(&w, vram() + at + k * 4u, 4);
        return w;
    };
    ta::Strip& s = src.background;
    s = {};
    s.list = ta::kOpaque;
    s.isp = word(0), s.tsp[0] = word(1), s.tcw[0] = word(2);
    s.textured = (s.isp >> 25) & 1u;
    const bool with_offset = (s.isp >> 24) & 1u, uv16 = (s.isp >> 22) & 1u;
    // The strip's PCW bits the renderer reads: texture, offset, Gouraud.
    s.pcw = (s.textured ? 0x08u : 0u) | (with_offset ? 0x04u : 0u) | ((s.isp >> 23) & 1u ? 0x02u : 0u);
    float depth = as_float(pvr_register(kIspBackgndD) & ~0xFu);
    ta::Vertex* v = src.background_vertices;
    for (uint32_t n = 0; n < 3; ++n) {
        uint32_t k = 3u + (offset + n) * vertex_words;
        ta::Vertex& o = v[n];
        o = {};
        o.x = as_float(word(k)), o.y = as_float(word(k + 1)), o.z = depth > 0.0f ? depth : as_float(word(k + 2));
        k += 3;
        if (s.textured) {
            if (uv16) {
                o.u[0] = as_float(word(k) & 0xFFFF0000u), o.v[0] = as_float(word(k) << 16);
                k += 1;
            } else {
                o.u[0] = as_float(word(k)), o.v[0] = as_float(word(k + 1));
                k += 2;
            }
        }
        const auto packed = [](uint32_t argb, float out[4]) {
            out[0] = float((argb >> 16) & 255u) / 255.0f, out[1] = float((argb >> 8) & 255u) / 255.0f;
            out[2] = float(argb & 255u) / 255.0f, out[3] = float(argb >> 24) / 255.0f;
        };
        packed(word(k), o.base[0]);
        if (with_offset) packed(word(k + 1), o.offset[0]);
        if (!std::isfinite(o.x) || !std::isfinite(o.y)) return;  // nothing set yet: no plane
    }
    // A strip A, B, C, D with D completing the parallelogram.
    v[3] = v[2];
    v[3].x = v[1].x + v[2].x - v[0].x, v[3].y = v[1].y + v[2].y - v[0].y;
    v[3].u[0] = v[1].u[0] + v[2].u[0] - v[0].u[0], v[3].v[0] = v[1].v[0] + v[2].v[0] - v[0].v[0];
    s.first = 0, s.count = 4;
}

void shot(const std::vector<uint8_t>& rgba, uint32_t w, uint32_t h, const char* name = "frame_") {
    const std::string path = g_shot_folder + "/" + name + std::to_string(g_pictures) + ".ppm";
    std::FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) rt::fatal("can't write %s", path.c_str());
    std::fprintf(f, "P6\n%u %u\n255\n", w, h);
    std::vector<uint8_t> rgb(rgba.size() / 4 * 3);
    for (size_t k = 0, o = 0; k + 3 < rgba.size(); k += 4, o += 3) rgb[o] = rgba[k], rgb[o + 1] = rgba[k + 1], rgb[o + 2] = rgba[k + 2];
    const bool written = std::fwrite(rgb.data(), 1, rgb.size(), f) == rgb.size();
    if (std::fclose(f) != 0 || !written) rt::fatal("can't write %s", path.c_str());
}

// The texture packs' folders, as the settings say: in the data folder.
// Called each vblank (the menu may have changed them): only a change, or a
// renderer it hasn't told yet, makes the paths.
void set_texture_packs() {
    static const void* told = nullptr;
    static unsigned last = 0;
    const unsigned now = (g_settings.texture_packs ? 1u : 0u) | (g_settings.dump_textures ? 2u : 0u);
    if (told == g_renderer.get() && last == now) return;
    told = g_renderer.get(), last = now;
    const std::filesystem::path folder = g_data / "textures";
    g_renderer->set_texture_packs(g_settings.texture_packs ? folder / "load" : std::filesystem::path{},
                                  g_settings.dump_textures ? folder / "dump" : std::filesystem::path{});
}

}  // namespace

void start() {
    g_data = qilin::host::user_folder();
    // A restore asked for from the menu: before anything reads the saves.
    if (std::string error; !apply_save_restore(g_data, error))
        rt::log("saves: the restore asked for wasn't done (%s); restore-save.txt is kept", error.c_str());
    g_settings = load_settings(g_data);
    game::set_console(g_settings.language, g_settings.stereo);
    sound::set_device(g_settings.sound_device);
    // The game's own sound option writes the console's setting: keep it.
    game::on_sound_mode([](bool stereo) {
        g_settings.stereo = stereo;
        if (!save_settings(g_data, g_settings)) rt::log("settings: couldn't save the sound mode");
    });
    qilin::host::Display::Options o;
    o.width = 1280, o.height = 960;
    const char* headless = std::getenv("QILIN_HEADLESS");
    o.headless = headless && *headless && *headless != '0';
    // QILIN_SCREEN=<width>x<height>: the headless target's size (the screen's
    // shape, which the picture is widened for), 1280x960 if not given.
    if (const char* screen = std::getenv("QILIN_SCREEN"); screen && o.headless) {
        const auto size = screen_size(screen);
        if (!size) rt::fatal("QILIN_SCREEN must be <width>x<height>, 64 to 8192 each");
        o.width = size->width;
        o.height = size->height;
    }
    o.fullscreen = g_settings.fullscreen;
    o.monitor = g_settings.monitor;
    o.picture = picture_of(g_settings);
    qilin::host::Gpu::prefer(g_settings.gpu);
    g_display = std::make_unique<qilin::host::Display>(o);
    g_thread = std::this_thread::get_id();
    g_scale = g_settings.scale;
    if (g_scale == 0) {  // auto: the smallest whole multiple whose 480 picture lines fill the screen's height
        int h = 0;
        if (auto* w = static_cast<SDL_Window*>(g_display->sdl_window()))
            if (const SDL_DisplayMode* m = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(w)))
                h = int(float(m->h) * (m->pixel_density > 0 ? m->pixel_density : 1.0f));
        g_scale = h > 0 ? static_cast<uint32_t>(std::clamp((h + 479) / 480, 1, 8)) : 2u;
    }
    if (const char* text = std::getenv("QILIN_SCALE")) {
        const auto scale = render_scale(text);
        if (!scale) rt::fatal("QILIN_SCALE must be 1 to 8");
        g_scale = *scale;
    }
    g_renderer = std::make_unique<renderer::Renderer>(g_display->gpu(), g_scale);
    g_renderer->set_anisotropy(g_settings.anisotropy);
    g_renderer->set_msaa(g_settings.msaa);
    if (const size_t kept = g_renderer->keep_pipelines(g_data / "pipelines.bin"))
        rt::log("renderer: %zu KB of pipelines from earlier runs", kept / 1024);
    set_texture_packs();
    if (!o.headless) {
        g_menu = std::make_unique<Menu>(*g_display, g_settings, g_data);
        g_menu->set_running_scale(g_scale);
        // F9's pictures: the frame buffer drawn last, as QILIN_SHOT writes it,
        // at the size it was shown (on the window's thread, as the menu runs).
        g_menu->set_frame_source([](std::vector<uint8_t>& rgba, uint32_t& width, uint32_t& height) {
            if (!g_renderer || !g_shown_width) return false;
            rgba = g_renderer->read_back();
            width = g_shown_width, height = g_shown_height;
            return !rgba.empty() && rgba.size() == size_t{width} * height * 4;
        });
    }
    if (const char* shots = std::getenv("QILIN_SHOT"); shots && *shots) {
        const auto options = capture_options(shots, false);
        if (!options) rt::fatal("QILIN_SHOT: <folder>[,<every>], every at least 1");
        g_shot_folder = options->folder;
        g_shot_every = options->every;
        const char* screen_too = std::getenv("QILIN_SHOT_SCREEN");
        g_shot_screen = o.headless && screen_too && *screen_too && *screen_too != '0';
        g_target_width = o.width, g_target_height = o.height;
    }
    measure_screen();
    std::fprintf(stderr, QILIN_APP ": drawing with %s\n", g_display->device_name().c_str());
}

float screen_widening() { return g_screen_widening.load(std::memory_order_relaxed); }

void render() {
    if (!g_renderer) return;
    renderer::Source src;
    src.scene = &ta::scene(pvr_register(kParamBase) & 0x00FFFFFCu);  // the buffer this render's lists are in
    src.frame_buffer = pvr_register(kFbWSof1) & 0x00FFFFFCu;
    // The rectangle written: the frame buffer clip (inclusive).
    const uint32_t xc = pvr_register(kFbXClip), yc = pvr_register(kFbYClip);
    src.clip_x0 = xc & 0x7FFu, src.clip_x1 = (xc >> 16) & 0x7FFu;
    src.clip_y0 = yc & 0x3FFu, src.clip_y1 = (yc >> 16) & 0x3FFu;
    // The frame buffer's size: what the display reads (FB_R_SIZE, in 32-bit
    // words a line at FB_R_CTRL's depth, and lines), at least the clip.
    const uint32_t size = pvr_register(kFbRSize), depth = (pvr_register(kFbRCtrl) >> 2) & 3u;
    const uint32_t bytes_per_pixel = depth < 2 ? 2u : depth == 2 ? 3u : 4u;
    const uint32_t interlaced = (pvr_register(kSpgControl) >> 4) & 1u;
    src.width = std::max(((size & 0x3FFu) + 1u) * 4u / bytes_per_pixel, src.clip_x1 + 1u);
    src.height = std::max((((size >> 10) & 0x3FFu) + 1u) << interlaced, src.clip_y1 + 1u);
    if (src.width > 2048 || src.height > 1024) throw rt::Stop{rt::Stop::Unsupported, 0, size};
    src.palette_format = pvr_register(kPalRamCtrl) & 3u;
    src.stride = pvr_register(kTextControl) & 31u;
    src.punch_alpha_ref = pvr_register(kPtAlphaRef);
    src.presort = pvr_register(kIspFeedCfg) & 1u;
    src.shadow_scale = pvr_register(kShadowScale);
    src.fog_colour = pvr_register(kFogColRam) & 0x00FFFFFFu, src.fog_density = pvr_register(kFogDensity) & 0xFFFFu;
    src.fog_vertex_colour = pvr_register(kFogColVert) & 0x00FFFFFFu;
    src.clamp_max = pvr_register(kFogClampMax), src.clamp_min = pvr_register(kFogClampMin);
    for (uint32_t k = 0; k < 128; ++k) src.fog_table[k] = pvr_register(kFogTable + 4 * k) & 0xFFFFu;
    src.palette = pvr_palette();
    src.read = vram64_read;
    src.generation = vram64_generation;
    background(src);
    // Game worlds follow the viewport. Main-menu models and widgets retain
    // their original projection and fit together with text; the preview HUD
    // and its border are then placed against the actual viewport's edges.
    const bool movie = game::movie_playing(), menu = !movie && game::menu_scene();
    const float target = screen_widening();
    game::widen_to(menu ? 1.0f : target);
    const bool main_pass = src.width == 640 && src.height >= 478 && src.height <= 480;
    src.widen = movie ? 1.0f : menu ? (main_pass ? target : 1.0f) : aspect::valid(game::widening());
    src.ui_scene = menu && main_pass;
    // The first split-screen passes can report 478/479 lines; the final
    // player's clip grows the same main frame buffer to 480. They all use
    // the same native 640x480 camera coordinates. Smaller RTTs are excluded.
    if (main_pass)
        src.hud_viewports = game::hud_viewports(*src.scene);
    // QILIN_TRACE_RENDERS: each render's frame buffer and format, the frame
    // buffer the display reads, and any texture read from where a render wrote.
    static const bool trace = std::getenv("QILIN_TRACE_RENDERS") != nullptr;
    if (trace) {
        static uint64_t renders = 0;
        std::fprintf(stderr,
                     "render %llu (picture %llu): FB_W_SOF1 %06X FB_W_CTRL %08X FB_W_LINESTRIDE %u, %ux%u, clip x %08X y %08X, SCALER_CTL %08X, "
                     "REGION_BASE %06X, GLOB_TILE_CLIP %08X; shown FB_R_SOF1 %06X SOF2 %06X FB_R_CTRL %08X FB_R_SIZE %08X VO_STARTY %08X\n",
                     static_cast<unsigned long long>(renders++), static_cast<unsigned long long>(g_pictures), src.frame_buffer,
                     pvr_register(0x005F8048u), pvr_register(0x005F804Cu), src.width, src.height, pvr_register(kFbXClip), pvr_register(kFbYClip),
                     pvr_register(0x005F80F4u), pvr_register(0x005F802Cu), pvr_register(0x005F813Cu), pvr_register(kFbRSof1),
                     pvr_register(0x005F8054u), pvr_register(kFbRCtrl), pvr_register(kFbRSize), pvr_register(0x005F80F0u));
        for (const ta::Strip& s : src.scene->strips)
            if (s.textured) {
                const uint32_t at = (s.tcw[0] & 0x1FFFFFu) << 3;
                if (at >= 0x100000u && at < 0x800000u && (at & 0xFFF00000u) != 0 && at % 0x1000u == 0)
                    std::fprintf(stderr, "  texture at %06X (TCW %08X)\n", at, s.tcw[0]);
            }
    }
    // QILIN_DUMP_SCENE=<picture>: the first render at or after that picture,
    // strip by strip (list, words, vertex count, x/y extent, 1/w range), to stderr.
    static const long dump_at = std::getenv("QILIN_DUMP_SCENE") ? std::atol(std::getenv("QILIN_DUMP_SCENE")) : -1;
    if (dump_at >= 0 && static_cast<long>(g_pictures) >= dump_at) {
        static bool dumped = false;
        if (!dumped) {
            dumped = true;
            std::fprintf(stderr, "scene source %ux%u clip %u,%u..%u,%u hud players %u\n", src.width,src.height,src.clip_x0,src.clip_y0,src.clip_x1,src.clip_y1,src.hud_viewports.count);
            for (const ta::Strip& s : src.scene->strips) {
                float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f, z0 = 1e9f, z1 = -1e9f;
                for (uint32_t k = s.first; k < s.first + s.count; ++k) {
                    const ta::Vertex& v = src.scene->vertices[k];
                    x0 = std::min(x0, v.x), x1 = std::max(x1, v.x), y0 = std::min(y0, v.y), y1 = std::max(y1, v.y);
                    z0 = std::min(z0, v.z), z1 = std::max(z1, v.z);
                }
                std::fprintf(stderr, "strip list %d pcw %08X isp %08X tsp %08X tcw %08X n %u x %.1f..%.1f y %.1f..%.1f z %g..%g\n",
                             int(s.list), s.pcw, s.isp, s.tsp[0], s.tcw[0], s.count, x0, x1, y0, y1, z0, z1);
            }
        }
    }
    g_renderer->draw(src);
    g_last_drawn = src.frame_buffer;
    g_drawn = true;
}

// The settings menu: once per vertical blank on the window's thread. While
// it's open the game parks here, its time stopped, and the last picture is
// shown again under the menu.
void run_menu() {
    if (!g_menu || std::this_thread::get_id() != g_thread) return;
    g_menu->tick();
    if (!g_menu->wants_pause()) return;
    pause_guest_time(true);
    g_menu->set_parked(true);
    while (g_menu->wants_pause()) {
        if (!g_display->poll()) {
            std::fflush(nullptr);
            std::_Exit(0);
        }
        park_in_background(true);
        g_menu->tick();
        if (g_menu->quit_requested()) {
            rt::log("quit from the settings menu");
            std::fflush(nullptr);
            std::_Exit(0);  // guest threads are parked on host threads: no static destructors
        }
        if (!g_menu->wants_pause()) break;
        g_display->present_again();
        if (!g_settings.vsync) SDL_Delay(8);  // without vsync the menu needn't spin
    }
    g_menu->set_parked(false);
    pause_guest_time(false);
}

void vblank() {
    if (!g_renderer) return;
    poll();
    measure_screen();
    run_menu();
    // The settings the menu may have changed: each is nothing to do while unchanged.
    g_renderer->set_anisotropy(g_settings.anisotropy);
    g_renderer->set_msaa(g_settings.msaa);
    set_texture_packs();
    if (g_menu && g_menu->take_reload_textures()) g_renderer->reload_texture_packs();
    sound::set_volume(g_settings.volume, g_settings.mute_unfocused && g_display->sdl_window() && !g_display->focused());
    const float strength = g_settings.rumble ? float(g_settings.rumble_strength) / 100.0f : 0.0f;
    for (unsigned port = 0; port < 4; ++port) g_display->rumble(port, strength * maple::vibration(port));
    if (!g_drawn) return;
    // The frame buffer the display reads, if the game has drawn it; else the
    // one drawn last.
    renderer::Picture p = g_renderer->picture(pvr_register(kFbRSof1) & 0x00FFFFFCu);
    if (!p.image) p = g_renderer->picture(g_last_drawn);
    if (!p.image) return;
    g_drawn = false;
    ++g_pictures;
    const bool shoot = !g_shot_folder.empty() && g_pictures % g_shot_every == 0;
    if (shoot) shot(g_renderer->read_back(), p.width, p.height);
    // 4:3, widened as it was drawn: never stretched (a movie is never widened).
    g_display->present_image(p.image, p.view, p.width, p.height, 4.0f / 3.0f * p.widen, p.height / g_scale);
    if (shoot && g_shot_screen) shot(g_display->read_back(), g_target_width, g_target_height, "screen_");
    g_shown_width = p.width, g_shown_height = p.height;
    if (g_menu) g_menu->frame_shown();  // (F9: a capture takes it)
}

namespace {
// QILIN_PRESS=<button>@<picture>[,...]: presses a button for ten pictures from
// the given one (button: a, b, x, y, start, up, down, left, right, lt, rt),
// for driving a run without a window; <button>@<first>-<last>/<every>
// presses it every so many pictures.
struct Press {
    uint16_t button;
    bool lt, rt;
    uint64_t from, duration;
};
std::vector<Press> scripted_presses(const char* s) {
    std::vector<Press> out;
    if (!s) return out;
    static constexpr struct {
        const char* name;
        uint16_t button;
    } kNames[] = {{"a", maple::kA},      {"b", maple::kB},      {"x", maple::kX},        {"y", maple::kY},
                  {"start", maple::kStart}, {"up", maple::kUp}, {"down", maple::kDown}, {"left", maple::kLeft},
                  {"right", maple::kRight}, {"lt", 0},          {"rt", 0}};
    std::string all = s;
    size_t at = 0;
    while (at < all.size()) {
        size_t end = all.find(',', at);
        if (end == std::string::npos) end = all.size();
        const std::string item = all.substr(at, end - at);
        const size_t sign = item.find('@');
        if (sign == std::string::npos) rt::fatal("QILIN_PRESS: %s has no @<picture>", item.c_str());
        const std::string name = item.substr(0, sign);
        bool found = false;
        for (const auto& n : kNames)
            if (name == n.name) {
            {
                // <picture>, or <first>-<last>/<every>: a press every so many pictures.
                char* rest = nullptr;
                const uint64_t first = std::strtoull(item.c_str() + sign + 1, &rest, 10);
                uint64_t last = first, every = 1;
                if (*rest == '-') {
                    last = std::strtoull(rest + 1, &rest, 10);
                    if (*rest != '/') rt::fatal("QILIN_PRESS: %s: <first>-<last>/<every>", item.c_str());
                    every = std::strtoull(rest + 1, &rest, 10);
                    if (every < 20) rt::fatal("QILIN_PRESS: %s: presses at least 20 pictures apart", item.c_str());
                }
                uint64_t duration = 10;
                if (*rest == '+') duration = std::strtoull(rest + 1, &rest, 10);
                if (*rest || duration == 0 || duration > 60000) rt::fatal("QILIN_PRESS: invalid press duration in %s", item.c_str());
                for (uint64_t at2 = first; at2 <= last; at2 += every) out.push_back({n.button, name == "lt", name == "rt", at2, duration});
            }
                found = true;
            }
        if (!found) rt::fatal("QILIN_PRESS: no button called %s", name.c_str());
        at = end + 1;
    }
    return out;
}
// A scripted port is connected even without a physical gamepad. This exercises
// the real Maple/multiplayer path in headless regression runs.
void apply_scripted(maple::Controls& c, unsigned port) {
    static const std::array<const char*, 4> env = {std::getenv("QILIN_PRESS"), std::getenv("QILIN_PRESS_2"),
                                                std::getenv("QILIN_PRESS_3"), std::getenv("QILIN_PRESS_4")};
    static const std::array<std::vector<Press>, 4> presses = {
        scripted_presses(env[0]), scripted_presses(env[1]), scripted_presses(env[2]), scripted_presses(env[3])};
    if (!env[port]) return;
    c.connected = true;
    for (const auto& p : presses[port])
        if (g_pictures >= p.from && g_pictures - p.from < p.duration) {
            c.buttons |= p.button;
            if (p.lt) c.lt = 255;
            if (p.rt) c.rt = 255;
        }
}

}  // namespace

namespace {
// The bindings (settings.hpp) with each key's code looked up once, again
// when the menu changes them.
struct Input {
    Binding::Kind kind;
    uint32_t pad;
    int key;
};
std::vector<Input> g_inputs[kControlCount];
bool g_inputs_ready = false;

void look_up_controls() {
    for (unsigned c = 0; c < kControlCount; ++c) {
        g_inputs[c].clear();
        for (const Binding& b : g_settings.controls[c])
            g_inputs[c].push_back({b.kind, b.pad, b.kind == Binding::kKey ? g_display->key_code(b.key.c_str()) : -1});
    }
    g_inputs_ready = true;
}
}  // namespace

// Ports B to D: the host's other pads, through the pad inputs the settings
// bind (the keyboard is port A's).
maple::Controls other_player(unsigned port) {
    maple::Controls c;
    const qilin::host::Display::PadState p = g_display->pad_state(port);
    if (!p.connected || (g_menu && g_menu->is_open())) return c;
    c.connected = true;
    if (!g_inputs_ready) look_up_controls();
    bool on[kControlCount] = {};
    for (unsigned k = 0; k < kControlCount; ++k)
        for (const Input& in : g_inputs[k]) on[k] = on[k] || (in.kind == Binding::kPad && (p.buttons & in.pad));
    static constexpr struct {
        Control control;
        uint16_t dc;
    } kButtons[] = {{kCtlA, maple::kA}, {kCtlB, maple::kB}, {kCtlX, maple::kX}, {kCtlY, maple::kY}, {kCtlStart, maple::kStart},
                    {kCtlUp, maple::kUp}, {kCtlDown, maple::kDown}, {kCtlLeft, maple::kLeft}, {kCtlRight, maple::kRight}};
    for (const auto& b : kButtons)
        if (on[b.control]) c.buttons |= b.dc;
    const auto byte = [](float v) { return static_cast<uint8_t>(std::lround(std::clamp(v, 0.0f, 1.0f) * 255.0f)); };
    c.lt = on[kCtlL] ? 255 : byte(p.lt), c.rt = on[kCtlR] ? 255 : byte(p.rt);
    float lx = p.lx, ly = p.ly;
    apply_stick_deadzone(lx, ly, g_settings.stick_deadzone);
    c.x = static_cast<uint8_t>(std::lround(std::clamp(lx, -1.0f, 1.0f) * 127.5f + 127.5f));
    c.y = static_cast<uint8_t>(std::lround(std::clamp(ly, -1.0f, 1.0f) * 127.5f + 127.5f));
    return c;
}

maple::Controls controls(unsigned port) {
    maple::Controls c;
    if (port > 3) return c;
    if (!g_display) {
        // Explicit virtual pads must be present during the guest driver's
        // initial discovery, which can precede graphics/window creation.
        apply_scripted(c, port);
        return c;
    }
    if (port != 0) {
        c = other_player(port);
        if (!(g_menu && g_menu->is_open())) apply_scripted(c, port);
        return c;
    }
    c.connected = true;  // port A always has a pad: the keyboard if nothing else
    if (g_menu && g_menu->is_open()) return c;  // the menu has the input
    if (!g_inputs_ready || (g_menu && g_menu->take_controls_changed())) look_up_controls();
    const qilin::host::Display::PadState p = g_display->pad_state();
    const uint32_t all = g_display->buttons();
    bool on[kControlCount] = {};
    for (unsigned k = 0; k < kControlCount; ++k)
        for (const Input& in : g_inputs[k])
            on[k] = on[k] || (in.kind == Binding::kPad && (p.buttons & in.pad)) || (in.kind == Binding::kKey && in.key >= 0 && g_display->key_down(in.key)) ||
                    (in.kind == Binding::kMouse && (all & qilin::host::kPadClick));
    static constexpr struct {
        Control control;
        uint16_t dc;
    } kButtons[] = {{kCtlA, maple::kA}, {kCtlB, maple::kB}, {kCtlX, maple::kX}, {kCtlY, maple::kY}, {kCtlStart, maple::kStart},
                    {kCtlUp, maple::kUp}, {kCtlDown, maple::kDown}, {kCtlLeft, maple::kLeft}, {kCtlRight, maple::kRight}};
    for (const auto& b : kButtons)
        if (on[b.control]) c.buttons |= b.dc;
    // The pad's stick and triggers in full; a bound input all the way.
    const auto byte = [](float v) { return static_cast<uint8_t>(std::lround(std::clamp(v, 0.0f, 1.0f) * 255.0f)); };
    c.lt = on[kCtlL] ? 255 : byte(p.lt), c.rt = on[kCtlR] ? 255 : byte(p.rt);
    float lx = p.lx, ly = p.ly;
    apply_stick_deadzone(lx, ly, g_settings.stick_deadzone);
    c.x = static_cast<uint8_t>(std::lround(std::clamp(lx, -1.0f, 1.0f) * 127.5f + 127.5f));
    c.y = static_cast<uint8_t>(std::lround(std::clamp(ly, -1.0f, 1.0f) * 127.5f + 127.5f));
    if (on[kCtlStickLeft] != on[kCtlStickRight]) c.x = on[kCtlStickLeft] ? 0 : 255;
    if (on[kCtlStickUp] != on[kCtlStickDown]) c.y = on[kCtlStickUp] ? 0 : 255;
    apply_scripted(c, 0);
    return c;
}

void poll() {
    if (!g_display || std::this_thread::get_id() != g_thread) return;
    if (!g_display->poll()) {
        if (g_renderer) g_renderer->save_pipelines();  // (nothing runs after _Exit)
        std::fflush(nullptr);
        std::_Exit(0);
    }
    // Full screen as last left (F11, Alt+Enter), kept for the next start.
    if (g_display->take_fullscreen_changed() && g_display->fullscreen() != g_settings.fullscreen) {
        g_settings.fullscreen = g_display->fullscreen();
        if (!save_settings(g_data, g_settings)) rt::log("settings: couldn't save the full-screen setting");
    }
    park_in_background(false);
}

}  // namespace dreamcast::video
