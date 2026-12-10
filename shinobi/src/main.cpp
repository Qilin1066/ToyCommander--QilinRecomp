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
#include <string>
#include <system_error>
#include <thread>
#include <vector>

#include "aica.hpp"
#include "boot.hpp"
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
#include "pvr.hpp"
#include "rtc.hpp"
#include "sh4.hpp"
#include "sound.hpp"
#include "system.hpp"
#include "ta.hpp"
#include "threads.hpp"
#include "save_history.hpp"
#include "command_line.hpp"
#include "video.hpp"

#if !defined(_WIN32) && !defined(QILIN_IOS)
#include <signal.h>
#include <unistd.h>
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

#if !defined(QILIN_IOS)
// A crash in native code has no stop report: say what it was and where (and,
// in a checked build, the game's last noted instruction) before the system
// ends the program, so the launcher's run log has a line to send. The Windows
// filter is Metropolis Street Racer's; the signals are the same for Linux
// and macOS. (iPadOS has its own report, host/src/ios.cpp.)
#if defined(_WIN32)
// The C runtime's own filter, which this one takes the place of: it is what turns an exception
// nobody caught into std::terminate (and so into `terminated`'s line), so it is called on
// (APB's crash.cpp found the filter without it ended the program before std::terminate ran).
LPTOP_LEVEL_EXCEPTION_FILTER g_runtime_filter = nullptr;

LONG WINAPI crashed(EXCEPTION_POINTERS* e) {
    for (std::FILE* out : {stderr, rt::log_file()}) {  // (and into the log file)
        if (!out) continue;
#ifdef QILIN_CHECKED_MEMORY
        std::fprintf(out, QILIN_APP ": crashed: exception %08lX at host %p; the game was at %08X\n",
                     static_cast<unsigned long>(e->ExceptionRecord->ExceptionCode), e->ExceptionRecord->ExceptionAddress, rt::g_pc);
#else
        std::fprintf(out, QILIN_APP ": crashed: exception %08lX at host %p\n", static_cast<unsigned long>(e->ExceptionRecord->ExceptionCode),
                     e->ExceptionRecord->ExceptionAddress);
#endif
        std::fflush(out);
    }
    return g_runtime_filter ? g_runtime_filter(e) : EXCEPTION_CONTINUE_SEARCH;
}
#else
// The log file's descriptor, for the signal handler (open_log).
int g_log_fd = -1;

// Only what a signal handler may call: the line is put together by hand and
// written with write(). The handler is taken off as it's entered
// (SA_RESETHAND), so returning runs the instruction again and the system
// ends the program as it would have (with its core dump or crash report).
void crashed(int sig, siginfo_t* info, void*) {
    char line[160];
    size_t n = 0;
    const auto text = [&](const char* t) {
        while (*t && n < sizeof line - 1) line[n++] = *t++;
    };
    const auto hex = [&](unsigned long long v, int digits) {
        for (int k = digits - 1; k >= 0 && n < sizeof line - 1; --k) line[n++] = "0123456789ABCDEF"[(v >> (4 * k)) & 15u];
    };
    text(QILIN_APP ": crashed: signal ");
    hex(static_cast<unsigned>(sig), 2);
    text(" (hex) at host address ");
    hex(reinterpret_cast<unsigned long long>(info ? info->si_addr : nullptr), 16);
#ifdef QILIN_CHECKED_MEMORY
    text("; the game was at ");
    hex(rt::g_pc, 8);
#endif
    text("\n");
    (void)!write(2, line, n);
    if (g_log_fd >= 0) (void)!write(g_log_fd, line, n);  // (the log file is unbuffered: nothing of it is waiting)
}
#endif

// An exception nobody caught (a std::filesystem error, no memory, a stop
// thrown on a thread that has no report of its own): what it says, before
// the program ends as it would have.
[[noreturn]] void terminated() {
    if (const std::exception_ptr e = std::current_exception()) {
        try {
            std::rethrow_exception(e);
        } catch (const rt::Stop& s) {
            rt::log(QILIN_APP ": stopped outside the game's own thread: stop %u at %08X (value %08X)", static_cast<unsigned>(s.kind), s.pc, s.value);
        } catch (const std::exception& x) {
            rt::log(QILIN_APP ": stopped by an exception nobody caught: %s", x.what());
        } catch (...) {
            rt::log(QILIN_APP ": stopped by an exception nobody caught");
        }
    } else {
        rt::log(QILIN_APP ": std::terminate was called");
    }
    std::fflush(nullptr);
    std::abort();
}

// The log, beside the settings in the data folder: <game>.log for this run
// (stderr's lines from rt::log, fatal errors, stop reports and crashes, which
// F9's capture takes), and <game>.old.log the run before, so that starting the
// game again after a crash doesn't lose what the crash said (from Punch-Out's
// and Ridge Racer 7's). Unbuffered: a crash loses none of it.
void open_log() {
    const std::filesystem::path dir = qilin::host::user_folder(), log = dir / QILIN_APP ".log";
    std::error_code ec;
    std::filesystem::rename(log, dir / QILIN_APP ".old.log", ec);
#if defined(_WIN32)
    std::FILE* f = _wfopen(log.c_str(), L"w");  // (by its wide name: a user's folder may be outside the code page)
#else
    std::FILE* f = std::fopen(log.c_str(), "w");
#endif
    if (!f) {
        std::fprintf(stderr, QILIN_APP ": the log %s can't be written: only here\n", qilin::utf8_path(log).c_str());
        return;
    }
    std::setvbuf(f, nullptr, _IONBF, 0);
#if !defined(_WIN32)
    g_log_fd = fileno(f);
#endif
    rt::set_log_file(f);  // open until the process ends
}

void report_crashes() {
    std::set_terminate(terminated);
#if defined(_WIN32)
    if (const LPTOP_LEVEL_EXCEPTION_FILTER before = SetUnhandledExceptionFilter(crashed); before != crashed) g_runtime_filter = before;
#else
    struct sigaction action {};
    action.sa_sigaction = crashed;
    action.sa_flags = SA_SIGINFO | SA_RESETHAND;
    sigemptyset(&action.sa_mask);
    for (const int sig : {SIGSEGV, SIGBUS, SIGILL, SIGFPE}) sigaction(sig, &action, nullptr);
#endif
}
#endif

// Windows: the process at above-normal priority (QILIN_PRIORITY=normal
// leaves it normal), so a busy machine's other programs (a build, say) don't
// take the processor from the game's threads (the guest's, the interrupt
// clock's, the sound's) for frames at a time: Grabbed by the Ghoulies' worst
// frame under a build went from 1.6 s to about 150 ms with it. Nothing
// elsewhere: raising a priority there needs privileges.
void run_above_background() {
#if defined(_WIN32)
    const char* e = std::getenv("QILIN_PRIORITY");
    if (e && std::strcmp(e, "normal") == 0) return;
    if (!SetPriorityClass(GetCurrentProcess(), ABOVE_NORMAL_PRIORITY_CLASS))
        rt::log("the process's priority stays normal (error %lu)", static_cast<unsigned long>(GetLastError()));
#endif
}

int run(int argc, char** argv) {
    const qilin::CommandLine command_line(argc, argv);
    argc = command_line.count(); argv = command_line.values();
    if (argc != 2) {
        std::fprintf(stderr, "usage: " QILIN_APP " <the game's disc image: .cue, .gdi or .chd>\n");
        return 2;
    }
#if !defined(QILIN_IOS)
    open_log();
    report_crashes();
#endif
    run_above_background();
    // The host layer's fatal errors (Vulkan, SDL, the sound device) end the game as its own do.
    qilin::host::set_fatal_handler([](const char* message) { rt::fatal("%s", message); });
    dreamcast::set_command_line(argc, argv);  // for the menu's "Restore and restart"
    auto disc = qilin::gdrom::Disc::open(qilin::native_path(argv[1]));
    if (!disc) rt::fatal("%s", disc.error().c_str());
    const auto ip = disc->bootstrap();
    if (!ip) rt::fatal("%s", ip.error().c_str());
    const auto files = disc->files();
    if (!files) rt::fatal("%s", files.error().c_str());
    const qilin::gdrom::File* boot_entry = nullptr;
    for (const auto& f : *files)
        if (f.path == ip->boot_file) boot_entry = &f;
    if (!boot_entry) rt::fatal("the disc has no %s, its boot file", ip->boot_file.c_str());
    const auto bytes = disc->read_file(*boot_entry);
    if (!bytes) rt::fatal("%s", bytes.error().c_str());
    const auto boot_file = qilin::BootFile::parse(*bytes);
    if (!boot_file) rt::fatal("%s", boot_file.error().c_str());
    if (boot_file->sha256 != rt::g_lifted_sha256)
        rt::fatal("%s isn't the boot file this program was built from (SHA-256 %s, built from %s)", ip->boot_file.c_str(), boot_file->sha256.c_str(),
                  rt::g_lifted_sha256);

    rt::GuestMemory memory;
    if (!memory.reserve()) rt::fatal("cannot reserve 4 GB of address space for the guest");
    // RAM, 16 MB, where the game is linked to use it (the cached view, 0x8C000000).
    if (!memory.commit(qilin::kRamBase, qilin::kRamSize)) rt::fatal("cannot commit the guest's RAM");
    rt::g_mem = memory.base();
#ifdef QILIN_CHECKED_MEMORY
    rt::g_regions[0] = {qilin::kRamBase, qilin::kRamBase + qilin::kRamSize};
    rt::g_region_count = 1;
#endif
    rt::host_fp_setup();
    shinobi::provide_game_natives();
    shinobi::provide_library();
    shinobi::provide_gdrom_bios();
    shinobi::provide_chain();
    shinobi::provide_rtc();
    shinobi::provide_threads();
    shinobi::insert_disc(*disc);
    dreamcast::map_pvr();
    dreamcast::ta::map();
    dreamcast::map_aica(&*disc);
    dreamcast::map_sh4_peripherals();
    shinobi::map_interrupt_controller();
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
        shinobi::boot(c, boot_file->image());
    } catch (const rt::Stop& s) {
        if (const rt::Context* t = shinobi::thread_stop_context()) {
            for (std::FILE* out : {stderr, rt::log_file()}) {  // (and into the log file)
                if (!out) continue;
                std::fprintf(out, "(in a guest thread of bu's thread library)\n");
                rt::report(out, s, t);
            }
            rt::end(3);
        }
        if (std::FILE* log = rt::log_file()) {
            rt::report(log, s, &c);
            if (c.r[15] >= 0x8C00C000u && c.r[15] < 0x8C00F400u) rt::backtrace(log, c, 0x8C00F400u);
        }
        rt::report(stderr, s, &c);
        if (c.r[15] >= 0x8C00C000u && c.r[15] < 0x8C00F400u) {
            rt::backtrace(stderr, c, 0x8C00F400u);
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
                    count_value = std::strtoull(count_text, &end, 0);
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
            // The stack from r15 to the main stack's top, when r15 is a word on it: a guest
            // thread's stack is elsewhere, and a wild r15 read outside RAM stopped again (inside
            // this report) or walked gigabytes.
            if (std::getenv("QILIN_STACK")) {
                constexpr uint32_t kTop = 0x8C00F400u;
                const uint32_t sp = c.r[15];
                if ((sp & 3u) || sp >= kTop || !rt::in_ram(sp, kTop - sp))
                    std::fprintf(stderr, "QILIN_STACK: r15 = %08X isn't on the main stack (below %08X): not shown\n", sp, kTop);
                else
                    for (uint32_t a = sp; a < kTop; a += 4) std::fprintf(stderr, "    %08X: %08X\n", a, rt::ld32(a));
            }
        }
#if defined(QILIN_IOS)
        qilin::host::ios::show_fatal("The game reached something this port doesn't do yet.");
#endif
        rt::end(3);  // the sound mixer and the display's threads still run: no static destructors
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

std::string g_program, g_disc;
char* g_args[3];

}  // namespace

int main(int argc, char** argv) {
    qilin::host::ios::start();
    rt::on_fatal(qilin::host::ios::show_fatal);
    g_disc = disc_in_documents();
    if (qilin::host::ios::self_test()) return qilin::host::ios::self_test_display();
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
