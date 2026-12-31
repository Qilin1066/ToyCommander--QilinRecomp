// The game's program (toycommander, toyracer: each game's library builds this
// with its own build.hpp; docs/naming.md). It was qilin_run in the bring-up.
//
//   qilin_run <the game's .cue>
//
// Reads the boot file from the player's own disc dump, checks that it is the
// build the program was lifted from, maps guest RAM and runs the start-up.
// Anything the port doesn't handle yet stops it with a report naming what was
// reached and from where (exit code 3).
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <filesystem>
#include <functional>
#include <initializer_list>
#include <map>
#include <memory>
#include <string>
#include <system_error>
#include <thread>
#include <vector>

#include "aica.hpp"
#include "boot.hpp"
#include "cd_audio.hpp"
#include "bootfile.hpp"
#include "chain.hpp"
#include "gdrom.hpp"
#include "gdrom_bios.hpp"
#include "interrupts.hpp"
#include "library.hpp"
#include "memory.hpp"
#include "build.hpp"
#include "path.hpp"
#include "qilin/host/paths.hpp"
#include "qilin/host/vulkan.hpp"
#include "program.hpp"
#include "pvr.hpp"
#include "rtc.hpp"
#include "sh4.hpp"
#include "sha256.hpp"
#include "sound.hpp"
#include "system.hpp"
#include "ta.hpp"
#include "threads.hpp"
#include "save_history.hpp"
#include "command_line.hpp"
#include "video.hpp"

#if defined(__ANDROID__)
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_messagebox.h>
#endif

#if defined(QILIN_IOS)
// iPadOS and iOS: SDL's own main starts UIKit and calls this file's main
// (renamed SDL_main) on the main thread.
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <exception>
#include <filesystem>
#include "path.hpp"
#include "qilin/host/ios.hpp"
#endif

namespace rt = qilin::rt;

namespace {

// The disc's CD audio for the sound chip (dreamcast/src/cd_audio.hpp): its
// tracks as this disc reader has them, and its AudioReader.
class DiscAudio final : public dreamcast::CdAudio {
public:
    explicit DiscAudio(const qilin::gdrom::Disc& disc) : disc_(disc) {}
    std::vector<dreamcast::CdTrack> tracks() const override {
        std::vector<dreamcast::CdTrack> out;
        for (const auto& t : disc_.tracks()) out.push_back({t.number, t.audio, t.start, t.end_with_postgap()});
        return out;
    }
    std::unique_ptr<dreamcast::CdAudioReader> reader() const override { return std::make_unique<Reader>(disc_); }

private:
    struct Reader final : dreamcast::CdAudioReader {
        explicit Reader(const qilin::gdrom::Disc& disc) : audio(disc) {}
        std::expected<void, std::string> read(uint32_t sector, uint32_t count, std::vector<int16_t>& out) override {
            return audio.read(sector, count, out);
        }
        qilin::gdrom::AudioReader audio;
    };
    const qilin::gdrom::Disc& disc_;
};

// The dumps a stop asks for, wherever the stack was (a guest thread's stop, a wild r15): only
// the backtrace and QILIN_STACK need r15 on the main stack. They were made only then, so in
// just the stops that needed them they did nothing.
void stop_dumps() {
    // QILIN_RAM_DUMP=<file>: all 16 MB of RAM at the stop, to compare
    // with the console's (tools/dcref's --game mode).
    if (const std::string path = qilin::env_utf8("QILIN_RAM_DUMP"); !path.empty()) {
        std::FILE* f = qilin::open_utf8(path, "wb");
        const bool written = f && std::fwrite(rt::g_mem + qilin::kRamBase, 1, qilin::kRamSize, f) == qilin::kRamSize;
        if ((f && std::fclose(f) != 0) || !written) std::fprintf(stderr, "QILIN_RAM_DUMP: %s couldn't be written\n", path.c_str());
    }
    // QILIN_STOP_DUMP=<hex address>,<bytes>: guest memory at the stop. (QILIN_DUMP until the
    // Dreamcast ports shared QILIN_DUMP, RAM at given pictures: dreamcast/src/video.cpp.)
    if (const char* d = std::getenv("QILIN_STOP_DUMP")) {
        char* end = nullptr;
        const unsigned long long from_value = std::strtoull(d, &end, 16);
        unsigned long long count_value = 64;
        bool valid = end != d && (*end == '\0' || *end == ',');
        if (valid && *end == ',') {
            const char* const count_text = end + 1;
            count_value = std::strtoull(count_text, &end, 10);  // (decimal, as documented: base 0 read "0100" as octal)
            valid = end != count_text && *end == '\0';
        }
        // RAM's view only (anything else may be a device whose reads stop the dump, or
        // run it round the top of the address space).
        const uint32_t from = static_cast<uint32_t>(from_value), count = static_cast<uint32_t>(count_value);
        if (!valid || from_value > 0xFFFFFFFFull || count_value > qilin::kRamSize || !rt::in_ram(from & ~3u, (count + (from & 3u) + 15u) & ~15u)) {
            std::fprintf(stderr, "QILIN_STOP_DUMP=%s: give <hex address>[,<bytes>] inside RAM (8C000000 to 8CFFFFFF)\n", d);
            d = nullptr;
        }
        for (uint32_t a = from & ~3u; d && a < from + count; a += 16) {
            std::fprintf(stderr, "    %08X:", a);
            for (uint32_t k = 0; k < 16; k += 4) std::fprintf(stderr, " %08X", rt::ld32(a + k));
            std::fprintf(stderr, "\n");
        }
    }
}

// The end of a run that stopped, once the report is written. Where nobody sees stderr (an
// iPad), the stop is also said on screen: without it the app vanished with no word, as it did
// for a stop in a guest thread.
#if defined(__ANDROID__)
// Android has no console either: a fatal error or a stop closed the game's screen with no word,
// back to the app's, the reason only in the log. Said in a dialog first, as on the iPad.
void show_on_android(const char* message) {
    std::string text = message;
    text += "\n\nThe app's \"Save troubleshooting log\" saves the log, to send with a report.";
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, QILIN_APP_TITLE, text.c_str(), nullptr);
}
#endif

[[noreturn]] void stopped() {
#if defined(QILIN_IOS)
    qilin::host::ios::show_fatal("The game reached something this port doesn't do yet.");
#elif defined(__ANDROID__)
    show_on_android("The game reached something this port doesn't do yet.");
#else
    dreamcast::program::tell_stop("The game reached something this port doesn't do yet.");
#endif
    rt::end(3);  // the sound mixer and the display's threads still run: no static destructors
}

int run(int argc, char** argv) {
    const qilin::CommandLine command_line(argc, argv);
    argc = command_line.count(); argv = command_line.values();
    if (argc != 2) {
        std::fprintf(stderr, "%s\nusage: " QILIN_APP " <the game's disc image: .cue, .gdi or .chd>\n", dreamcast::program::build_line());
        return 2;
    }
    dreamcast::program::open_log();
#if defined(__ANDROID__)
    rt::on_fatal(show_on_android);
#endif
    dreamcast::program::report_crashes();
    dreamcast::program::run_above_background();
    // A stop or a fatal error right after the game saved: the save is written before the end.
    rt::on_end([] { (void)dreamcast::finish_saves(); });
    // The host layer's fatal errors (Vulkan, SDL, the sound device) end the game as its own do.
    qilin::host::set_fatal_handler([](const char* message) { rt::fatal("%s", message); });
    dreamcast::set_command_line(argc, argv);  // for the menu's "Restore and restart"
    // Each failure says which file it was and what to do: the reader's own message alone ("not
    // a regular boot file: ...") didn't say that it was the disc image given that was the trouble.
    const char* const image = argv[1];
    auto disc = qilin::gdrom::Disc::open(qilin::native_path(image));
    if (!disc) rt::fatal("can't open the disc image %s: %s. Give the game's .cue, .gdi or .chd, with its track files beside it.", image, disc.error().c_str());
    const auto ip = disc->bootstrap();
    if (!ip) rt::fatal("%s isn't a Dreamcast disc image this port can read: %s", image, ip.error().c_str());
    const auto files = disc->files();
    if (!files) rt::fatal("can't read the files on the disc image %s: %s", image, files.error().c_str());
    const auto* boot_entry = qilin::gdrom::boot_entry(*files, ip->boot_file);
    if (!boot_entry) rt::fatal("the disc image %s has no %s, its boot file", image, ip->boot_file.c_str());
    const auto bytes = disc->read_file(*boot_entry);
    if (!bytes) rt::fatal("can't read %s from the disc image %s: %s", ip->boot_file.c_str(), image, bytes.error().c_str());
    const auto boot_file = qilin::BootFile::parse(*bytes);
    if (!boot_file) rt::fatal("%s on the disc image %s: %s", ip->boot_file.c_str(), image, boot_file.error().c_str());
    if (boot_file->sha256 != rt::g_lifted_sha256)
        rt::fatal("%s (\"%s\") isn't the disc this program was built from: its %s has SHA-256 %s, the program was built from %s. "
                  "Start the game with the disc it was built from, or build it again from this one (the launcher's \"Choose your disc\").",
                  image, ip->title.c_str(), ip->boot_file.c_str(), boot_file->sha256.c_str(), rt::g_lifted_sha256);
    // Another build of the game than the port's (qilin lift --unchecked made it): every stop says
    // what it is and what to report. Shinobi's replacements are this build's (build.hpp), at
    // addresses another build has other code at, so they aren't registered for it.
    const bool unchecked = qilin::known_build(boot_file->sha256) == nullptr;
    if (unchecked) {
        // IP.BIN: the first 16 sectors of the high-density area (sector 45000).
        const auto ip_bin = disc->read(45000, 16 * 2048);
        static const std::string ip_sha256 = ip_bin ? qilin::sha256_hex(*ip_bin) : std::string("(unreadable)");
        dreamcast::program::set_unchecked({.game = QILIN_APP_TITLE, .title = ip->title, .product = ip->product, .version = ip->version,
                                           .boot_file = ip->boot_file, .boot_sha256 = boot_file->sha256, .ip_sha256 = ip_sha256,
                                           .issues = "https://github.com/Qilin1066/ToyCommander--QilinRecomp/issues"});
    }

    // 4 GB of address space, RAM (16 MB) at its sixteen addresses; the game is linked to use the
    // cached view, 0x8C000000, and reaches the others through the bus (bus.cpp).
    rt::GuestMemory memory;
    if (!memory.ok()) rt::fatal("can't map the guest's memory: %s", memory.error());
    rt::g_mem = memory.base();
#ifdef QILIN_CHECKED_MEMORY
    rt::g_regions[0] = {qilin::kRamBase, qilin::kRamBase + qilin::kRamSize};
    rt::g_region_count = 1;
#endif
    rt::host_fp_setup();
    if (!unchecked) {
        shinobi::provide_game_natives();
        shinobi::provide_library();
        shinobi::provide_gdrom_bios();
        shinobi::provide_chain();
        shinobi::provide_rtc();
        shinobi::provide_threads();
    }
    shinobi::insert_disc(*disc, boot_entry);
    dreamcast::map_pvr();
    dreamcast::ta::map();
    const DiscAudio disc_audio(*disc);
    dreamcast::map_aica(&disc_audio);
    dreamcast::map_sh4_peripherals();
    shinobi::map_interrupt_controller();
    shinobi::map_boot_rom();
    if (!dreamcast::program::unchecked()) dreamcast::video::offer_draw_distance();
    dreamcast::video::start();
    dreamcast::sound::start();
    dreamcast::start_interrupts();

    rt::Context c;
    // QILIN_TIMEOUT=<seconds>: a run that hasn't stopped by then is stuck in
    // a wait (on hardware the port doesn't provide yet, as a rule): report
    // where the guest is and end with exit code 4. Diagnostic only: it reads
    // the running guest's state without stopping it.
    if (const char* t = std::getenv("QILIN_TIMEOUT")) {
        // A whole number of seconds, 1 or more: anything else (atoi's 0 for "20s", or a negative)
        // would report at once, as if the game were stuck from its first instruction.
        char* end = nullptr;
        const long parsed = std::strtol(t, &end, 10);
        if (end == t || *end != '\0' || parsed < 1 || parsed > 1'000'000)
            rt::fatal("QILIN_TIMEOUT=%s: give a whole number of seconds from 1 to 1000000", t);
        const int seconds = static_cast<int>(parsed);
        std::thread([&c, seconds] {
            std::this_thread::sleep_for(std::chrono::seconds(seconds));
#ifdef QILIN_CHECKED_MEMORY
            const uint32_t pc = rt::g_pc;
            // Where the time goes: the functions the guest is in, sampled
            // every 100 microseconds for a second (lifted code's own pc).
            std::map<uint32_t, unsigned> where;
            for (int k = 0; k < 10000; ++k) {
                ++where[rt::function_containing(rt::g_pc)];
                std::this_thread::sleep_for(std::chrono::microseconds(100));
            }
            std::vector<std::pair<unsigned, uint32_t>> top;
            for (const auto& [fn, n] : where) top.emplace_back(n, fn);
            std::ranges::sort(top, std::greater{});
            std::fprintf(stderr, "qilin_run: the guest's time over a second, by function:\n");
            for (size_t k = 0; k < top.size() && k < 12; ++k) std::fprintf(stderr, "  %5.1f%%  fn_%08X\n", top[k].first / 100.0, top[k].second);
#else
            const uint32_t pc = 0;
#endif
            std::fprintf(stderr, "qilin_run: still running after %d s, at %08X (in fn_%08X)\n", seconds, pc, rt::function_containing(pc));
            if (c.r[15] >= 0x8C00C000u && c.r[15] < 0x8C00F400u) rt::backtrace(stderr, c, 0x8C00F400u);
            std::fflush(stderr);
            std::_Exit(4);
        }).detach();
    }
    try {
        shinobi::boot(c, boot_file->image(), unchecked);
    } catch (const rt::Stop& s) {
        if (const rt::Context* t = shinobi::thread_stop_context()) {
            for (std::FILE* out : {stderr, rt::log_file()}) {  // (and into the log file)
                if (!out) continue;
                std::fprintf(out, "(in a guest thread of bu's thread library)\n");
                rt::report(out, s, t);
            }
            stop_dumps();
            stopped();
        }
        if (std::FILE* log = rt::log_file()) {
            rt::report(log, s, &c);
            if (c.r[15] >= 0x8C00C000u && c.r[15] < 0x8C00F400u) rt::backtrace(log, c, 0x8C00F400u);
        }
        rt::report(stderr, s, &c);
        stop_dumps();
        if (c.r[15] >= 0x8C00C000u && c.r[15] < 0x8C00F400u) {
            rt::backtrace(stderr, c, 0x8C00F400u);
            // The stack from r15 to the main stack's top, when r15 is a word on it: a guest
            // thread's stack is elsewhere, and a wild r15 read outside RAM stopped again (inside
            // this report) or walked gigabytes.
            if (const char* stack = std::getenv("QILIN_STACK"); stack && *stack && *stack != '0') {  // (QILIN_STACK=0: off)
                constexpr uint32_t kTop = 0x8C00F400u;
                const uint32_t sp = c.r[15];
                if ((sp & 3u) || sp >= kTop || !rt::in_ram(sp, kTop - sp))
                    std::fprintf(stderr, "QILIN_STACK: r15 = %08X isn't on the main stack (below %08X): not shown\n", sp, kTop);
                else
                    for (uint32_t a = sp; a < kTop; a += 4) std::fprintf(stderr, "    %08X: %08X\n", a, rt::ld32(a));
            }
        }
        stopped();
    }
    rt::log("qilin_run: the game returned from main");
    rt::end(0);
}

}  // namespace

#if !defined(QILIN_IOS)
int main(int argc, char** argv) { return run(argc, argv); }
#else
namespace {

// The disc: on iPadOS there's no command line, so it's the one disc image
// (.chd, .cue or .gdi, by its name) in the app's Documents, where the Mac
// app's "Play on iPad" copies it and the Files app shows it (On My iPad, the
// game's name). None, or more than one: a message saying what to do, and
// "Check again". Empty in the self test.
std::string disc_in_documents() {
    const std::filesystem::path folder = qilin::host::ios::documents();
    for (;;) {
        std::vector<std::filesystem::path> found;
        std::error_code ec;
        for (std::filesystem::directory_iterator it(folder, ec), end; !ec && it != end; it.increment(ec)) {
            const std::string name = qilin::utf8_path(it->path().filename());
            // (Not "._" files: the Mac's resource forks, made by some copies.)
            if (!name.empty() && name[0] != '.' && it->is_regular_file(ec) && qilin::gdrom::Disc::is_image(it->path())) found.push_back(it->path());
        }
        std::sort(found.begin(), found.end());
        if (found.size() == 1) return qilin::utf8_path(found[0]);
        std::string text;
        if (found.empty()) {
            text = "No disc image here yet. " QILIN_APP_TITLE " is built from your own disc: put its image in this app's folder, "
                   "as a .chd, or a .cue with its .bin tracks, or a .gdi with its tracks. The Mac app's \"Play on iPad\" copies it "
                   "there; or use the Files app (On My iPad, " QILIN_APP_TITLE "). Then press Check again.";
        } else {
            text = "There's more than one disc image in this app's folder:";
            for (const auto& f : found) text += " " + qilin::utf8_path(f.filename()) + ",";
            text.back() = '.';
            text += " Leave only one there (the Files app: On My iPad, " QILIN_APP_TITLE "), then press Check again.";
        }
        if (qilin::host::ios::self_test()) {
            std::fprintf(stderr, "QILIN_IOS_SELFTEST: no disc: %s\n", text.c_str());
            return {};
        }
        if (!qilin::host::ios::ask(found.empty() ? "No disc" : "More than one disc", text.c_str(), "Check again", "Quit")) rt::end(0);
    }
}

// The self test's look at the guest's address space, which the game makes
// first thing: 4 GB reserved, main RAM at its sixteen addresses (the Mach
// remaps memory.cpp makes on iOS), a byte written at one seen at the others
// (Metropolis Street Racer's).
void self_test_memory() {
    rt::GuestMemory memory;
    if (!memory.ok()) rt::fatal("QILIN_IOS_SELFTEST: guest memory: %s", memory.error());
    uint8_t* const base = memory.base();
    base[rt::GuestMemory::ram_view(4) + 0x1234u] = 0x5Au;
    for (unsigned i = 0; i < rt::GuestMemory::kRamViews; ++i)
        if (base[rt::GuestMemory::ram_view(i) + 0x1234u] != 0x5Au)
            rt::fatal("QILIN_IOS_SELFTEST: guest memory: RAM's view at %08X doesn't show a write at %08X", rt::GuestMemory::ram_view(i),
                      rt::GuestMemory::ram_view(4));
    std::fprintf(stderr, "QILIN_IOS_SELFTEST: guest memory: 4 GB reserved, RAM at %u addresses\n", rt::GuestMemory::kRamViews);
}

std::string g_program, g_disc;
char* g_args[3];

}  // namespace

int main(int argc, char** argv) {
    qilin::host::ios::start();
    dreamcast::program::open_log();  // the build line first, even where no disc is found (run's call then does nothing)
    rt::on_fatal(qilin::host::ios::show_fatal);
    g_disc = disc_in_documents();
    if (qilin::host::ios::self_test()) {
        self_test_memory();
        return qilin::host::ios::self_test_display();
    }
    g_program = argc > 0 && argv[0] ? argv[0] : QILIN_APP;
    g_args[0] = g_program.data(), g_args[1] = g_disc.data(), g_args[2] = nullptr;
    // On a stack as large as Windows gives the desktop game (iOS gives the
    // main thread 1 MB).
    return qilin::host::ios::run_on_big_stack([](void*) {
        try {
            return run(2, g_args);
        } catch (const std::exception& e) {  // nothing may be thrown past the stack's switch
            rt::fatal("%s", e.what());
        } catch (...) {
            rt::fatal("an exception nobody caught");
        }
    }, nullptr, 16u << 20);
}
#endif
