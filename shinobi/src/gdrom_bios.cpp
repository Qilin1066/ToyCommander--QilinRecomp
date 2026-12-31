#include "gdrom_bios.hpp"

#include "build.hpp"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <exception>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "chain.hpp"
#include "gd_requests.hpp"
#include "gdrom.hpp"
#include "guest.hpp"
#include "read_ahead.hpp"
#include "sha256.hpp"
#include "sound.hpp"
#include "system.hpp"
#include "threads.hpp"
#include "video.hpp"

namespace shinobi {

using namespace dreamcast;

namespace rt = qilin::rt;

namespace {

const qilin::gdrom::Disc* g_disc = nullptr;

// The commands (call 0's r4) gdd sends.
enum Command : uint32_t {
    kPioRead = 16,  // {frame address, sectors, buffer, 0}: 2048-byte sectors to the buffer
    kDmaRead = 17,  // the same, through the system bus's GD-ROM DMA, which ends with event 0xA40
    kInit = 24,     // the drive's initialisation: no parameters
    kVersion = 40,  // the drive's version string, to the address in the first parameter
    kPlay = 20,     // CD audio: {first track, last track, repeats, 0}
    kPlay2 = 21,    // CD audio: the same, in minutes:seconds:frames
    kPause = 22,    // CD audio: pause
    kRelease = 23,  // CD audio: go on from the pause (the engine's 0x8C049B4C, through gdFs's 0x8C0B250E: {0, 0})
    kSubcode = 34,  // {format, bytes, buffer, 0}: the sub-channel's data
    kToc = 19,      // {area (0: the single-density area, 1: the high-density one), buffer}: the area's table of contents
};

// A request: the drive does each command as it is sent, so every request is
// complete when gdd first asks after it. `bytes` is what it transferred.
using Request = GdRequest;
GdRequests g_requests;

// CD audio is the sound chip's to play (sound.cpp): its external inputs
// are the drive's audio. Its state is read from there.
uint32_t g_next_id = 1;

// The GD-ROM DMA's end (the system bus's event 0xA40), raised by a DMA read
// and delivered at the next system call that can take it: on the console it
// comes a moment after the read is sent, once the caller has recorded what it
// is waiting for, never inside the call that sent it.
bool g_dma_end_pending = false;
void deliver_pending(rt::Context& c) {
    if (!g_dma_end_pending || ((c.sr >> 4) & 15u) >= 4) return;  // level 4 masked: later
    g_dma_end_pending = false;
    raise_bus_event(c, 0xA40u);
}

// Frame addresses count from the disc's start, 150 before the first data
// sector (the 2-second lead-in): the disc reader's sectors are the ISO's.
constexpr uint32_t kFrameOffset = 150;

// The data track's file stays open between reads (a file read in order
// isn't opened or sought again). A request into RAM is read straight into
// it; anywhere else it is read whole, then copied a word at a time through
// the bus. (Read into a buffer and copied, every byte loaded was copied
// twice, and the buffer kept the largest request's size, megabytes, for the
// rest of the run.)
std::optional<qilin::gdrom::DataReader> g_reader;
std::unique_ptr<ReadAhead> g_ahead;  // null before the first read, or where it can't start
bool g_ahead_tried = false;

qilin::gdrom::File g_boot;  // the disc's boot file (size 0: not known)

// Whether the image that can be read again is the disc the game began with.
bool same_disc() {
    if (!g_boot.size) return true;
    const auto bytes = g_disc->read_file(g_boot);
    return bytes && qilin::sha256_hex(*bytes) == rt::g_lifted_sha256;
}

// Whether the disc has these sectors, in data tracks.
bool on_disc(uint32_t sector, uint32_t count) {
    for (const uint64_t end = uint64_t{sector} + count; sector < end;) {
        const auto& tracks = g_disc->tracks();
        const auto t = std::ranges::find_if(tracks, [&](const auto& each) { return !each.audio && sector >= each.file_start && sector < each.end(); });
        if (t == tracks.end()) return false;
        if (t->end() >= end) return true;
        sector = t->end();
    }
    return true;
}

// A disc image that can't be read mid-game (a track file moved, deleted or damaged since the
// start, a drive unplugged), with nobody there to ask: what went wrong, and what the player can do about it.
[[noreturn]] void unreadable(const std::string& error) {
    rt::fatal("the disc image can't be read (%s). Check that its files are all still there and "
              "readable (a .cue's or .gdi's track files beside it), then start the game again.",
              error.c_str());
}

// A read that hangs is waited for with the game paused; one that fails is tried again, then the player is asked to
// connect the drive (video.hpp). One past the disc's end never can work: the game asked for what the dump doesn't hold.
void read_now(uint32_t sector, uint32_t count, std::span<uint8_t> out) {
    std::string error;
    if (video::read_disc([&] {
            const auto read = g_reader->read(sector, count, out);
            if (!read) error = read.error();
            return read.has_value();
        }, on_main_thread)) return;
    if (!on_disc(sector, count))
        rt::fatal("the disc image doesn't hold what the game asks for (%s): is it complete? Dump the disc again, or choose another image.",
                  error.c_str());
    rt::log("gdrom: a read failed (%s): tried again", error.c_str());
    bool ok = false;
    on_main_thread([&] {
        ok = video::help_disc([&] {
            qilin::gdrom::DataReader anew(*g_disc);
            return anew.read(sector, count, out).has_value() && same_disc();
        });
    });
    if (!ok) unreadable(error);
    g_reader.emplace(*g_disc);
    rt::log("gdrom: the disc image can be read again");
}

// `count` sectors to `out`: what was read ahead is copied, the rest read now, and what follows asked
// for ahead of the game's next request.
void read_disc(uint32_t sector, uint32_t count, std::span<uint8_t> out) {
    const uint32_t had = g_ahead ? g_ahead->copy(sector, count, out.data()) : 0;
    if (had < count)
        read_now(sector + had, count - had, out.subspan(size_t{had} * ReadAhead::kSector));
    if (!std::exchange(g_ahead_tried, true)) {
        try {
            // (A disc and a reader of its own: files, and a .chd's decompression.)
            struct Own {
                explicit Own(const qilin::gdrom::Disc& of) : disc(of), reader(disc) {}
                qilin::gdrom::Disc disc;
                qilin::gdrom::DataReader reader;
            };
            g_ahead = std::make_unique<ReadAhead>([own = std::make_shared<Own>(*g_disc)](uint32_t from, uint32_t sectors, uint8_t* to) {
                return own->reader.read(from, sectors, {to, size_t{sectors} * ReadAhead::kSector}).has_value();
            });
        } catch (const std::exception& e) {
            rt::log("gdrom: the disc's read-ahead can't start (%s): it is read as the game asks", e.what());
        }
    }
    // (At least 128 KB: the games read a file's head, then the rest.)
    if (g_ahead) g_ahead->request(sector + count, std::max(count, 64u));
}

uint32_t read_sectors(uint32_t frame, uint32_t count, uint32_t to) {
    if (!g_disc) rt::fatal("gdrom: no disc");
    if (frame < kFrameOffset || count == 0 || count > 0x10000u) throw rt::Stop{rt::Stop::Unsupported, kBuild.natives.gd_send_command, frame};
    const uint32_t bytes = count * 2048;
    // Outside RAM the sectors go a word at a time through the bus, as the drive's DMA moves
    // words: an odd address (or a range past the top of the address space) stops, naming it,
    // before anything is read.
    if (!rt::in_ram(to, bytes) && ((to & 3u) || uint64_t{to} + bytes > (uint64_t{1} << 32)))
        throw rt::Stop{rt::Stop::Unsupported, kBuild.natives.gd_send_command, to};
    if (!g_reader) g_reader.emplace(*g_disc);
    if (rt::in_ram(to, bytes)) {
        rt::check(to, bytes);
        read_disc(frame - kFrameOffset, count, std::span(rt::g_mem + to, bytes));
        return bytes;
    }
    std::vector<uint8_t> sectors(bytes);
    read_disc(frame - kFrameOffset, count, sectors);
    for (uint32_t i = 0; i < bytes; i += 4) {
        uint32_t w;
        std::memcpy(&w, sectors.data() + i, 4);
        rt::st32(to + i, w);
    }
    return bytes;
}

// The table of contents of one area, as the drive gives it: 99 words for
// tracks 1-99 (control << 28 | 1 << 24 | the frame address of index 1; 4 is
// a data track's control, 0 an audio track's; 0xFFFFFFFF for a track not in
// the area), then the first and last tracks (control << 28 | 1 << 24 |
// number << 16) and the lead-out (the last track's control | the frame
// address after it).
void write_toc(uint32_t area, uint32_t to) {
    if (!g_disc || area > 1) throw rt::Stop{rt::Stop::Unsupported, kBuild.natives.gd_send_command, area};
    uint32_t words[102];
    for (uint32_t& w : words) w = 0xFFFFFFFFu;
    const qilin::gdrom::Track* first = nullptr;
    const qilin::gdrom::Track* last = nullptr;
    const auto control = [](const qilin::gdrom::Track& t) { return (t.audio ? 0u : 4u) << 28 | 1u << 24; };
    for (const auto& t : g_disc->tracks()) {
        if (t.high_density != (area == 1) || t.number < 1 || t.number > 99) continue;
        words[t.number - 1] = control(t) | (t.start + kFrameOffset);
        if (!first) first = &t;
        last = &t;
    }
    if (!first) throw rt::Stop{rt::Stop::Unsupported, kBuild.natives.gd_send_command, area};
    words[99] = control(*first) | first->number << 16;
    words[100] = control(*last) | last->number << 16;
    words[101] = control(*last) | (last->end_with_postgap() + kFrameOffset);
    for (uint32_t k = 0; k < 102; ++k) rt::st32(to + 4 * k, words[k]);
}

// The sub-channel's data in format 1, the Q channel's current position: 14
// bytes, as the drive's command set lays them out. Byte 1 is the audio
// status (0x11 playing, 0x12 paused, 0x13 played to its end, 0x15 nothing
// to report); bytes 2-3 the
// length, 14; byte 4 the track's control and address nibbles (as in the
// table of contents: 0x01 for an audio track), 5 its number, 6 the index;
// 7-9 the frame within the track and 11-13 the frame address on the disc,
// high byte first: where the drive is, as it plays (sound.cpp). Toy
// Racer's audio layer asks every frame (ToyRacer--QilinRecomp wrote this;
// nothing here has sent it yet). Other formats and lengths stop.
uint32_t write_subcode(uint32_t format, uint32_t bytes, uint32_t to) {
    if (!g_disc) rt::fatal("gdrom: no disc");
    if (format != 1 || bytes != 14) throw rt::Stop{rt::Stop::Unsupported, kBuild.natives.gd_send_command, format << 16 | (bytes & 0xFFFFu)};
    const sound::CdState cd = [] {
        auto held = sound::lock();
        return sound::cd_state();
    }();
    uint8_t q[14] = {};
    if (cd.playing) q[1] = 0x11;
    else if (cd.completed) q[1] = 0x13;
    else if (cd.at != 0) q[1] = 0x12;
    else q[1] = 0x15;
    q[3] = 14;
    if (cd.at != 0) {
        const uint32_t sector = cd.at - kFrameOffset;
        for (const auto& t : g_disc->tracks()) {
            if (sector >= t.end_with_postgap() ||
                (sector < t.file_start && t.file_start - sector > t.silent_pregap)) continue;
            const uint32_t index1 = t.start;
            const bool in_pregap = sector < index1;
            const uint32_t in_track = in_pregap ? index1 - sector : sector - index1;
            q[4] = t.audio ? 0x01 : 0x41;
            q[5] = static_cast<uint8_t>(t.number);
            q[6] = static_cast<uint8_t>(t.index_at(sector));
            q[7] = static_cast<uint8_t>(in_track >> 16), q[8] = static_cast<uint8_t>(in_track >> 8), q[9] = static_cast<uint8_t>(in_track);
            break;
        }
        q[11] = static_cast<uint8_t>(cd.at >> 16), q[12] = static_cast<uint8_t>(cd.at >> 8), q[13] = static_cast<uint8_t>(cd.at);
    }
    for (uint32_t k = 0; k < 14; ++k) rt::st8(to + k, q[k]);
    return 14;
}

// 0x8C0C1520, call 0: sends command r4 with the parameter block at r5 and
// returns the request's id, never 0 (0 is gdd's "not accepted").
void gd_send_command(rt::Context& c) {
    const uint32_t command = c.r[4];
    Request r{g_next_id++, 0};
    switch (command) {
    case kInit: break;
    case kPlay: {
        auto held = sound::lock();
        sound::cd_play(rt::ld32(c.r[5]), rt::ld32(c.r[5] + 4), rt::ld32(c.r[5] + 8));
        break;
    }
    case kToc: write_toc(rt::ld32(c.r[5]), rt::ld32(c.r[5] + 4)); break;
    case kPlay2: throw rt::Stop{rt::Stop::Unsupported, kBuild.natives.gd_send_command, command};
    case kPause: {
        auto held = sound::lock();
        sound::cd_pause();
        break;
    }
    case kRelease:
        // Only after a play, and with the parameter the game sends (0).
        if (rt::ld32(c.r[5]) != 0) throw rt::Stop{rt::Stop::Unsupported, kBuild.natives.gd_send_command, command};
        {
            auto held = sound::lock();
            sound::cd_resume();
        }
        break;
    case kSubcode: r.bytes = write_subcode(rt::ld32(c.r[5]), rt::ld32(c.r[5] + 4), rt::ld32(c.r[5] + 8)); break;
    case kPioRead:
    case kDmaRead:
        r.bytes = read_sectors(rt::ld32(c.r[5]), rt::ld32(c.r[5] + 4), rt::ld32(c.r[5] + 8));
        if (command == kDmaRead) g_dma_end_pending = true;
        break;
    case kVersion: {
        // gdFs reads the digits at 12, 14 and 15 of "GDC Version x.yz" into
        // its handle's word 11 as x << 16 | y << 8 | z. Above 0x10001 its CD
        // audio calls (play by track 0x8C0B21A4, by frame 0x8C0B22B0, go on
        // 0x8C0B250E) take a second path: command 36, the drive's state,
        // after a play, and a new play rather than command 23 after a pause.
        // 1.00 keeps them on the first, through the commands this file
        // answers. Both are drives the library was written for.
        static constexpr char kText[] = "GDC Version 1.00";
        const uint32_t to = rt::ld32(c.r[5]);
        for (uint32_t k = 0; k + 1 < sizeof kText; ++k) rt::st8(to + k, static_cast<uint8_t>(kText[k]));
        break;
    }
    default: throw rt::Stop{rt::Stop::Unsupported, kBuild.natives.gd_send_command, command};
    }
    if (g_next_id == 0) g_next_id = 1;
    g_requests.add(r);
    c.r[0] = r.id;
}

// 0x8C0C1534, call 1: the state of request r4, with four words at r5: the
// error (sense key), its detail, the bytes transferred, and a fourth gdd
// copies with the bytes. Returns 2, complete: the drive did it when it was
// sent. One never sent, or long done with, is the boot ROM's 0: no such request.
void gd_check_command(rt::Context& c) {
    deliver_pending(c);
    const uint32_t id = c.r[4], status = c.r[5];
    const Request* const request = g_requests.find(id);
    if (static bool said = false; !request && !std::exchange(said, true)) rt::log("gdrom: the state of request %u, which isn't known, is asked for", id);
    rt::st32(status, 0), rt::st32(status + 4, 0), rt::st32(status + 8, request ? request->bytes : 0), rt::st32(status + 12, 0);
    c.r[0] = request ? 2 : 0;
}

// 0x8C0C1548, call 2: the boot ROM's turn to process commands, which gdd
// gives it while it waits. Commands are done as they are sent: nothing to do.
void gd_main_loop(rt::Context& c) { deliver_pending(c); }

// 0x8C0C155C, call 3: the drive's initialisation. gdd ignores the result.
// Nothing is queued after it.
void gd_init(rt::Context&) {}

// 0x8C0C1570, call 4: the drive's state into r4's two words: the drive
// (1, paused: a disc in, the drive idle) and the disc (0x80, a GD-ROM, which
// gdFs requires; 6, the lid open, is what it would wait on). Returns 0, the
// state read (gdd takes 1 as "busy, ask again").
void gd_check_drive(rt::Context& c) {
    bool playing;
    {
        auto held = sound::lock();
        playing = sound::cd_state().playing;
    }
    rt::st32(c.r[4], playing ? 3 : 1), rt::st32(c.r[4] + 4, 0x80);
    c.r[0] = 0;
}

// 0x8C0C1584, call 5: the GD-ROM DMA's end, which the system's handler for
// event 0xA40 reports to the boot ROM (gdd calls it from Shinobi's chain).
// The drive's transfers are done when sent: nothing to do.
void gd_dma_end(rt::Context& c) { c.r[0] = 0; }

// 0x8C0C1598 and 0x8C0C15AC, calls 6 and 7: a DMA transfer of a stream
// command's data into r5's buffer, and its progress (gdd, 0x8C0BD30E and
// 0x8C0BD494). Only a stream command has one, and gd_send_command takes
// none: reaching either means one was sent, which has already stopped.
void gd_dma_transfer(rt::Context& c) { throw rt::Stop{rt::Stop::Unsupported, kBuild.natives.gd_dma_transfer, c.r[4]}; }
void gd_dma_progress(rt::Context& c) { throw rt::Stop{rt::Stop::Unsupported, kBuild.natives.gd_dma_progress, c.r[4]}; }

// 0x8C0C15C0, call 8: abandons request r4 (gdd, 0x8C0BD420). The drive does
// each request as it is sent, so there is none in progress to abandon: the
// call returns 0 and the request stays as it finished.
void gd_abort(rt::Context& c) {
    deliver_pending(c);
    c.r[0] = 0;
}

// 0x8C0C15D4, call 9: resets the drive (gdd, 0x8C0BD560). Nothing is in
// progress; CD audio stops, as a reset stops the drive.
void gd_reset(rt::Context& c) {
    deliver_pending(c);
    {
        auto held = sound::lock();
        sound::cd_pause();
    }
    c.r[0] = 0;
}

constexpr rt::Provided kCalls[] = {
    {kBuild.natives.gd_dma_transfer, "gd_dma_transfer", gd_dma_transfer},
    {kBuild.natives.gd_dma_progress, "gd_dma_progress", gd_dma_progress},
    {kBuild.natives.gd_abort, "gd_abort", gd_abort},
    {kBuild.natives.gd_reset, "gd_reset", gd_reset},
    {kBuild.natives.gd_send_command, "gd_send_command", gd_send_command},
    {kBuild.natives.gd_check_command, "gd_check_command", gd_check_command},
    {kBuild.natives.gd_main_loop, "gd_main_loop", gd_main_loop},
    {kBuild.natives.gd_init, "gd_init", gd_init},
    {kBuild.natives.gd_check_drive, "gd_check_drive", gd_check_drive},
    {kBuild.natives.gd_dma_end, "gd_dma_end", gd_dma_end},
};

}  // namespace

void insert_disc(const qilin::gdrom::Disc& disc, const qilin::gdrom::File* boot) {
    g_ahead.reset(), g_ahead_tried = false, g_disc = &disc, g_reader.reset();
    g_boot = boot ? *boot : qilin::gdrom::File{};
}

void provide_gdrom_bios() { rt::provide(kCalls); }

}  // namespace shinobi
