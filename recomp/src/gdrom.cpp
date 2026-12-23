#include "gdrom.hpp"
#include "disc_track_path.hpp"
#include "iso9660.hpp"
#include "path.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cctype>
#include <charconv>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <new>
#include <iterator>
#include <optional>
#include <set>
#include <span>
#include <sstream>

#include <libchdr/chd.h>

#include "bootfile.hpp"

namespace qilin::gdrom {

namespace {

std::unexpected<std::string> fail(std::string message) { return std::unexpected(std::move(message)); }

constexpr uint32_t kMaxTracks = 99;                 // a CD's, and so a GD-ROM's, track numbers
constexpr uintmax_t kMaxTrackSheet = 1024 * 1024;  // a .cue or .gdi: a few hundred bytes

std::string ascii_upper(std::string text) {
    for (char& c : text)
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    return text;
}

// Descriptive CUE fields carry no sector layout information.
bool cue_metadata(std::string_view keyword) {
    return keyword == "TITLE" || keyword == "PERFORMER" || keyword == "SONGWRITER" ||
           keyword == "CDTEXTFILE";
}

// A track sheet (.cue, .gdi) no larger than any real one, read whole.
std::expected<std::string, std::string> read_track_sheet(const std::filesystem::path& path) {
    std::error_code ec;
    const uintmax_t size = std::filesystem::file_size(path, ec);
    if (ec) return fail("cannot open " + qilin::utf8_path(path));
    if (size > kMaxTrackSheet) return fail(qilin::utf8_path(path.filename()) + ": too large for a track sheet");
    std::ifstream f(path, std::ios::binary);
    std::string text(static_cast<size_t>(size), '\0');
    if (!f || !f.read(text.data(), static_cast<std::streamsize>(text.size()))) return fail("cannot read " + qilin::utf8_path(path));
    if (text.find('\0') != std::string::npos) return fail(qilin::utf8_path(path.filename()) + ": not a text track sheet (a NUL in it)");
    // Lines that end in a CR alone (a sheet saved on a classic Mac) read as lines too; a CRLF is still one line end.
    for (size_t i = 0; i < text.size(); ++i)
        if (text[i] == '\r' && (i + 1 == text.size() || text[i + 1] != '\n')) text[i] = '\n';
    return text;
}

std::string trimmed(std::string_view s) {
    const size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string_view::npos) return {};
    return std::string(s.substr(a, s.find_last_not_of(" \t\r\n") - a + 1));
}

constexpr uint8_t kSync[12] = {0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0};

}  // namespace

std::expected<Disc, std::string> Disc::open_cue(const std::filesystem::path& cue) {
    const auto text = read_track_sheet(cue);
    if (!text) return std::unexpected(text.error());
    std::istringstream f(*text);
    Disc disc;
    bool high = false, area_marked = false;
    std::filesystem::path file;
    bool file_used = true;
    Track* track = nullptr;
    uint32_t index1 = 0, first_sector = 0;
    bool have_index1 = false, shares_file = false;
    std::optional<CueIndex> last_index;
    std::optional<uint32_t> pregap, postgap;
    struct CueTrack { uint32_t first_sector, index1, pregap, postgap; bool shares_file; };
    std::vector<CueTrack> cue_tracks;
    std::string raw;
    unsigned line_no = 0;
    const auto where = [&] { return qilin::utf8_path(cue.filename()) + " line " + std::to_string(line_no) + ": "; };
    const auto finish_track = [&]() -> std::expected<void, std::string> {
        if (!track) return {};
        if (!have_index1) return fail(qilin::utf8_path(cue.filename()) + ": track " + std::to_string(track->number) + " has no INDEX 01");
        cue_tracks.push_back({first_sector, index1, pregap.value_or(0), postgap.value_or(0), shares_file});
        return {};
    };
    while (std::getline(f, raw)) {
        ++line_no;
        if (line_no == 1 && raw.starts_with("\xEF\xBB\xBF")) raw.erase(0, 3);
        const std::string line = trimmed(raw);
        if (line.empty()) continue;
        std::istringstream words(line);
        std::string key;
        words >> key;
        key = ascii_upper(std::move(key));
        if (cue_metadata(key)) continue;
        if (key == "REM") {
            const auto remark = ascii_upper(trimmed(std::string_view(line).substr(3)));
            if (remark == "HIGH-DENSITY AREA") high = area_marked = true;
            if (remark == "SINGLE-DENSITY AREA") {
                area_marked = true;
                if (high && !disc.tracks_.empty() && disc.tracks_.back().high_density)
                    return fail(where() + "single-density track area follows the high-density area");
                high = false;
            }
        } else if (key == "FILE") {
            const auto fields = parse_cue_file(std::string_view(line).substr(4));
            if (!fields) return fail(where() + fields.error());
            if (ascii_upper(std::string(fields->type)) != "BINARY") return fail(where() + "only BINARY files are supported");
            if (!file_used) return fail(where() + "a FILE with no TRACK");
            auto track_file = resolve_disc_track_reference(cue.parent_path(), fields->name);
            if (!track_file) return fail(where() + track_file.error());
            file = std::move(*track_file);
            file_used = false;
        } else if (key == "TRACK") {
            unsigned number = 0;
            std::string mode, extra;
            if (!(words >> number >> mode) || (words >> extra)) return fail(where() + "a malformed TRACK line");
            if (auto r = finish_track(); !r) return std::unexpected(r.error());
            if (file.empty()) return fail(where() + "TRACK before FILE");
            shares_file = file_used;
            first_sector = 0;
            if (number != disc.tracks_.size() + 1 || number > kMaxTracks) return fail(where() + "tracks are not numbered in order");
            mode = ascii_upper(std::move(mode));
            if (mode != "AUDIO" && mode != "MODE1/2352") return fail(where() + "track mode '" + mode + "' is not supported");
            Track t;
            t.number = number;
            t.audio = mode == "AUDIO";
            t.high_density = high;
            t.file = file;
            file_used = true;
            disc.tracks_.push_back(t);
            track = &disc.tracks_.back();
            have_index1 = false;
            last_index.reset();
            pregap.reset();
            postgap.reset();
        } else if (key == "PREGAP") {
            if (!track || !file_used || last_index || pregap)
                return fail(where() + "PREGAP must appear once per track before INDEX");
            pregap = parse_cue_time(std::string_view(line).substr(6));
            if (!pregap || *pregap > 600000) return fail(where() + "invalid CUE PREGAP time (expected MM:SS:FF)");
        } else if (key == "POSTGAP") {
            if (!track || !file_used || !have_index1 || postgap)
                return fail(where() + "POSTGAP must appear once per track after INDEX");
            postgap = parse_cue_time(std::string_view(line).substr(7));
            if (!postgap) return fail(where() + "invalid CUE POSTGAP time (expected MM:SS:FF)");
        } else if (key == "INDEX") {
            if (!track || !file_used) return fail(where() + "INDEX before its TRACK");
            if (postgap) return fail(where() + "INDEX after POSTGAP");
            const auto entry = parse_cue_index(std::string_view(line).substr(5));
            if (!entry) return fail(where() + entry.error());
            if ((!last_index && entry->number > 1) ||
                (last_index && entry->number != last_index->number + 1))
                return fail(where() + "INDEX numbers are out of order");
            if (last_index && entry->sector < last_index->sector)
                return fail(where() + "INDEX positions go backwards");
            if (!shares_file && entry->number == 0 && entry->sector != 0)
                return fail(where() + "INDEX 00 must be at the start of the file");
            if (!last_index && shares_file) first_sector = entry->sector;
            last_index = *entry;
            if (entry->number == 1) {
                index1 = entry->sector;
                have_index1 = true;
            } else if (entry->number > 1) {
                track->sub_indexes.push_back(entry->sector);
            }
        } else {
            return fail(where() + "'" + key + "' is not supported");
        }
    }
    if (auto r = finish_track(); !r) return std::unexpected(r.error());
    if (!file_used) return fail(qilin::utf8_path(cue.filename()) + ": a FILE with no TRACK");
    // A sheet without the area remarks (written by a tool other than Redump's, or by hand from a
    // .gdi) is a GD-ROM laid out as every one is: tracks 1 and 2 in the single-density area, 3 on
    // in the high-density one, as a .gdi is read. It was refused as "not a GD-ROM dump".
    if (!area_marked)
        for (size_t i = 2; i < disc.tracks_.size(); ++i) disc.tracks_[i].high_density = true;
    if (disc.tracks_.size() < 3 || !disc.tracks_[2].high_density || disc.tracks_[1].high_density)
        return fail(qilin::utf8_path(cue.filename()) + ": not a GD-ROM dump (the high-density area must start at track 3)");

    // Tracks follow one another within an area; the high-density area starts
    // at sector 45000.
    uint64_t next = 0;
    for (size_t i = 0; i < disc.tracks_.size(); ++i) {
        Track& t = disc.tracks_[i];
        const auto& cue_track = cue_tracks[i];
        if (t.high_density && (i == 0 || !disc.tracks_[i - 1].high_density)) {
            if (next + cue_track.pregap > kHighDensityStart)
                return fail(qilin::utf8_path(cue.filename()) + ": high-density pregap overlaps the single-density area");
            next = kHighDensityStart;
        } else if (i != 0) {
            next += cue_track.pregap;
            if (t.audio) t.silent_pregap = cue_track.pregap;
        }
        std::error_code ec;
        const uintmax_t bytes = std::filesystem::file_size(t.file, ec);
        if (ec) return fail("cannot open " + qilin::utf8_path(t.file));
        if (bytes == 0 || bytes % kRawSector) return fail(qilin::utf8_path(t.file.filename()) + ": its size is not a whole number of 2352-byte sectors");
        if (bytes / kRawSector > 600000) return fail(qilin::utf8_path(t.file.filename()) + ": larger than a GD-ROM");
        const uint32_t first = cue_track.first_sector;
        uint32_t end = static_cast<uint32_t>(bytes / kRawSector);
        if (i + 1 < cue_tracks.size() && cue_tracks[i + 1].shares_file) {
            const uint32_t next_file_sector = cue_tracks[i + 1].first_sector;
            if (next_file_sector > end)
                return fail(qilin::utf8_path(t.file.filename()) + ": the next track starts beyond the file");
            end = next_file_sector;
        }
        if (end <= first || cue_track.index1 >= end || (!t.sub_indexes.empty() && t.sub_indexes.back() >= end))
            return fail(qilin::utf8_path(t.file.filename()) + ": INDEX lies outside its track");
        t.file_offset = uint64_t{first} * kRawSector;
        t.sectors = end - first;
        for (auto& index : t.sub_indexes) index -= first;
        if (next + t.sectors + cue_track.postgap > 600000)
            return fail(qilin::utf8_path(t.file.filename()) + ": track runs past the disc's end");
        t.file_start = static_cast<uint32_t>(next);
        t.start = t.file_start + (cue_track.index1 - first);
        t.postgap = cue_track.postgap;
        next = t.end_with_postgap();
    }
    if (auto layout = disc.check_layout(qilin::utf8_path(cue.filename())); !layout)
        return std::unexpected(layout.error());
    return disc;
}

// ---- .gdi and .chd, and where their data tracks lie ----

namespace {

std::string lower_extension(const std::filesystem::path& p) {
    std::string ext = qilin::utf8_path(p.extension());
    for (char& ch : ext) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return ext;
}

std::FILE* open_for_reading(const std::filesystem::path& p) {
#if defined(_WIN32)
    return _wfopen(p.c_str(), L"rb");
#else
    return std::fopen(p.c_str(), "rb");
#endif
}

// A .chd open for reading, with the hunks last read: a few, least recently
// used out first, within 4 MB (one, if a hunk is larger), so a read that goes
// back and forth across a hunk's edge doesn't decompress it again.
struct ChdFile {
    std::FILE* stdio = nullptr;
    chd_file* chd = nullptr;
    uint32_t hunk_bytes = 0, unit_bytes = 0, hunks = 0, frames_per_hunk = 0;
    uint64_t frame_count = 0;  // the frames the image holds (its logical size)
    struct Hunk {
        std::vector<uint8_t> bytes;
        uint32_t number = UINT32_MAX;
        uint64_t last_use = 0;
    };
    static constexpr uint32_t kMaxHunks = 4, kCacheBytes = 4u << 20;
    std::array<Hunk, kMaxHunks> cache;
    uint32_t cache_slots = 1;
    uint64_t uses = 0;

    ChdFile() = default;
    ChdFile(const ChdFile&) = delete;
    ChdFile& operator=(const ChdFile&) = delete;
    ~ChdFile() {
        if (chd) chd_close(chd);
        if (stdio) std::fclose(stdio);  // chd_open_file never closes it
    }

    std::expected<void, std::string> open(const std::filesystem::path& path) {
        const std::string name = qilin::utf8_path(path.filename());
        stdio = open_for_reading(path);
        if (!stdio) return fail("cannot open " + qilin::utf8_path(path));
        if (const chd_error e = chd_open_file(stdio, CHD_OPEN_READ, nullptr, &chd); e != CHDERR_NONE)
            return fail(name + ": not a CHD libchdr can read (" + chd_error_string(e) + ")");
        const chd_header* h = chd_get_header(chd);
        hunk_bytes = h->hunkbytes, unit_bytes = h->unitbytes, hunks = h->totalhunks;
        // A CD's units are frames: a sector's 2352 bytes and 96 of subcode.
        if (unit_bytes != kRawSector + 96 || hunk_bytes == 0 || hunk_bytes % unit_bytes)
            return fail(name + ": not a CD or GD-ROM image (its units are " + std::to_string(unit_bytes) + " bytes, not 2448)");
        if (!h->logicalbytes || h->logicalbytes % unit_bytes || (h->logicalbytes - 1) / hunk_bytes >= hunks)
            return fail(name + ": invalid CHD logical size for its frame and hunk counts");
        frames_per_hunk = hunk_bytes / unit_bytes;
        frame_count = h->logicalbytes / unit_bytes;
        cache_slots = std::clamp(kCacheBytes / hunk_bytes, 1u, kMaxHunks);
        return {};
    }

    // View of contiguous stored frames in one hunk, valid until the next read.
    std::expected<std::span<const uint8_t>, std::string> frames(uint64_t frame, uint32_t limit) {
        const uint64_t h = frame / frames_per_hunk;
        if (frame >= frame_count || h >= hunks) return fail("frame " + std::to_string(frame) + " lies beyond the CHD's end");
        Hunk* entry = &cache[0];
        for (uint32_t i = 0; i < cache_slots; ++i) {
            if (cache[i].number == h) {
                entry = &cache[i];
                break;
            }
            if (cache[i].last_use < entry->last_use) entry = &cache[i];
        }
        if (entry->number != h) {
            entry->number = UINT32_MAX;
            entry->bytes.resize(hunk_bytes);
            if (const chd_error e = chd_read(chd, static_cast<uint32_t>(h), entry->bytes.data()); e != CHDERR_NONE)
                return fail("cannot read hunk " + std::to_string(h) + " of the CHD: " + chd_error_string(e));
            entry->number = static_cast<uint32_t>(h);
        }
        entry->last_use = ++uses;
        const auto first = static_cast<uint32_t>(frame % frames_per_hunk);
        const auto count = static_cast<uint32_t>(std::min<uint64_t>({limit, frames_per_hunk - first, frame_count - frame}));
        return std::span<const uint8_t>{entry->bytes.data() + size_t{first} * unit_bytes, size_t{count} * unit_bytes};
    }
};

// A whole number, all of `s`.
template <typename UInt = uint32_t>
std::optional<UInt> whole_number(std::string_view s) {
    UInt v = 0;
    const auto r = std::from_chars(s.data(), s.data() + s.size(), v);
    if (r.ec != std::errc() || r.ptr != s.data() + s.size() || s.empty()) return std::nullopt;
    return v;
}

// A raw data sector's header address (BCD minutes, seconds, frames from the
// disc's start, 150 sectors before sector 0), if it holds a decodable one.
std::optional<uint32_t> header_address(const uint8_t* raw) {
    if (!std::equal(std::begin(kSync), std::end(kSync), raw) || (raw[15] != 1 && raw[15] != 2)) return std::nullopt;
    const auto bcd = [](uint8_t b, uint32_t tens) -> std::optional<uint32_t> {
        if (uint32_t{b} >> 4 > tens || (b & 15) > 9) return std::nullopt;
        return (b >> 4) * 10u + (b & 15);
    };
    // A GD-ROM's high-density area runs to about 122 minutes: past 99 the
    // minute's tens digit goes on as a hex nibble (0xA0 is 100, 0xC1 is 121),
    // as a full disc's last sectors show (18 Wheeler's, from sector 445,350).
    // Seconds and frames are plain BCD.
    const auto m = bcd(raw[12], 15), s = bcd(raw[13], 9), f = bcd(raw[14], 9);
    if (!m || !s || !f || *s >= 60 || *f >= 75) return std::nullopt;
    const uint32_t msf = (*m * 60 + *s) * 75 + *f;
    if (msf < 150) return std::nullopt;
    return msf - 150;
}

}  // namespace

bool Disc::is_image(const std::filesystem::path& path) {
    const std::string ext = lower_extension(path);
    return ext == ".cue" || ext == ".gdi" || ext == ".chd";
}

std::expected<Disc, std::string> Disc::open(const std::filesystem::path& image) try {
    const std::string ext = lower_extension(image);
    if (ext == ".cue") return open_cue(image);
    if (ext == ".gdi") return open_gdi(image);
    if (ext == ".chd") return open_chd(image);
    return fail(qilin::utf8_path(image.filename()) + " isn't a disc image: choose the dump's .cue, .gdi or .chd");
} catch (const std::bad_alloc&) {
    return fail("out of memory");
}

std::expected<Disc, std::string> Disc::open_gdi(const std::filesystem::path& gdi) {
    const std::string name = qilin::utf8_path(gdi.filename());
    const auto text = read_track_sheet(gdi);
    if (!text) return std::unexpected(text.error());
    std::istringstream f(*text);
    std::string raw;
    unsigned line_no = 0;
    std::optional<uint32_t> count;
    Disc disc;
    while (std::getline(f, raw)) {
        ++line_no;
        if (line_no == 1 && raw.starts_with("\xEF\xBB\xBF")) raw.erase(0, 3);
        const std::string line = trimmed(raw);
        if (line.empty()) continue;
        const std::string where = name + " line " + std::to_string(line_no) + ": ";
        if (!count) {
            count = whole_number(line);
            if (!count || *count < 3 || *count > kMaxTracks) return fail(where + "the first line must be the number of tracks");
            continue;
        }
        if (disc.tracks_.size() == *count)
            return fail(where + "more track records than the declared count");
        const auto fields = parse_gdi_track(line);
        if (!fields) return fail(where + fields.error());
        const auto n = whole_number(fields->number), lba = whole_number(fields->start);
        const auto type = whole_number(fields->type), size = whole_number(fields->sector_size);
        const auto offset = whole_number<uint64_t>(fields->offset);
        if (!n || !lba || !type || !size || !offset) return fail(where + "a field that should be a number isn't");
        if (*n != disc.tracks_.size() + 1) return fail(where + "tracks are not numbered in order");
        if (*type != 0 && *type != 4) return fail(where + "track type " + std::string(fields->type) + " is not supported (0 is audio, 4 data)");
        if (*size != kRawSector && !(*type == 4 && *size == kSectorData))
            return fail(where + "sectors of " + std::string(fields->sector_size) + " bytes are not supported (2352, or 2048 for data)");
        Track t;
        t.number = *n;
        t.audio = *type == 0;
        t.high_density = *n >= 3;
        auto track_file = resolve_disc_track_reference(gdi.parent_path(), fields->name);
        if (!track_file) return fail(where + track_file.error());
        t.file = std::move(*track_file);
        t.sector_bytes = *size;
        t.file_offset = *offset;
        t.file_start = t.start = *lba;
        disc.tracks_.push_back(t);
    }
    if (!count) return fail(name + ": empty");
    if (disc.tracks_.size() != *count)
        return fail(name + ": says " + std::to_string(*count) + " tracks but lists " + std::to_string(disc.tracks_.size()));
    // Each track's sectors: from its offset to the next track's in the same file, or the file's
    // end (Metropolis Street Racer's reader's rule: tracks may share a file).
    for (Track& t : disc.tracks_) {
        std::error_code ec;
        uintmax_t end = std::filesystem::file_size(t.file, ec);
        if (ec) return fail("cannot open " + qilin::utf8_path(t.file));
        for (const Track& other : disc.tracks_) {
            if (&other == &t || other.file != t.file) continue;
            if (other.file_offset == t.file_offset)
                return fail(name + ": tracks " + std::to_string(t.number) + " and " + std::to_string(other.number) +
                            " start at the same file offset");
            if (other.file_offset > t.file_offset) end = std::min<uintmax_t>(end, other.file_offset);
        }
        const std::string file = qilin::utf8_path(t.file.filename());
        if (end <= t.file_offset || (end - t.file_offset) % t.sector_bytes)
            return fail(file + ": track " + std::to_string(t.number) + "'s part of it is not a whole number of " + std::to_string(t.sector_bytes) +
                        "-byte sectors");
        if ((end - t.file_offset) / t.sector_bytes > 600000) return fail(file + ": larger than a GD-ROM");
        t.sectors = static_cast<uint32_t>((end - t.file_offset) / t.sector_bytes);
    }
    if (auto r = disc.place_data_tracks(name, true); !r) return std::unexpected(r.error());
    if (auto r = disc.check_layout(name); !r) return std::unexpected(r.error());
    return disc;
}

std::expected<Disc, std::string> Disc::open_chd(const std::filesystem::path& path) {
    const std::string name = qilin::utf8_path(path.filename());
    ChdFile chd;
    if (auto r = chd.open(path); !r) return std::unexpected(r.error());
    Disc disc;
    disc.chd_ = path;
    // A GD-ROM CHD's (CHGD) FRAMES includes PAD, the unused sectors between
    // tracks; the file rounds each track up to a multiple of four frames on
    // its own (18 Wheeler--QilinRecomp's fix, checked there on chdman's
    // images of a real disc; MAME's util/cdrom.cpp lays them out so).
    uint64_t frame = 0;   // in the CHD
    uint64_t next = 0;    // on the disc
    for (uint32_t i = 0;; ++i) {
        char meta[512] = {};
        uint32_t length = 0;
        const auto status = chd_get_metadata(chd.chd, GDROM_TRACK_METADATA_TAG, i, meta, sizeof meta - 1, &length, nullptr, nullptr);
        if (status == CHDERR_METADATA_NOT_FOUND) {
            if (i == 0) {
                const bool cd = chd_get_metadata(chd.chd, CDROM_TRACK_METADATA2_TAG, 0, meta, sizeof meta - 1, &length, nullptr, nullptr) == CHDERR_NONE ||
                                chd_get_metadata(chd.chd, CDROM_TRACK_METADATA_TAG, 0, meta, sizeof meta - 1, &length, nullptr, nullptr) == CHDERR_NONE;
                return fail(name + (cd ? ": a CD's image, not a GD-ROM's (make it from the .gdi or .cue with chdman createcd)"
                                       : ": no GD-ROM track list (not a disc image?)"));
            }
            break;
        }
        if (status != CHDERR_NONE)
            return fail(name + ": cannot read GD-ROM track metadata for track " + std::to_string(i + 1) + ": " + chd_error_string(status));
        if (i >= kMaxTracks || length >= sizeof meta) return fail(name + ": too many tracks, or a track description too long");
        const auto fields = parse_chd_gd_track(std::string_view(meta, length));
        if (!fields) return fail(name + ": track " + std::to_string(i + 1) + "'s description is malformed");
        const uint32_t n = fields->number, frames = fields->frames, pad = fields->pad;
        const uint32_t pregap = fields->pregap, postgap = fields->postgap;
        if (n != i + 1) return fail(name + ": tracks are not numbered in order");
        Track t;
        t.number = n;
        const auto kind = fields->type;
        if (kind == "AUDIO") t.audio = true, t.swapped = true;  // CD audio is kept big-endian in a CHD
        else if (kind == "MODE1") t.sector_bytes = kSectorData;
        else if (kind != "MODE1_RAW") return fail(name + ": track " + std::to_string(n) + " is " + std::string(kind) + ", which is not supported");
        if (frames == 0 || frames > 600000) return fail(name + ": track " + std::to_string(n) + " has " + std::to_string(frames) + " frames");
        if (pad >= frames) return fail(name + ": track " + std::to_string(n) + "'s padding leaves no sectors");
        t.high_density = n >= 3;
        if (n == 3) next = kHighDensityStart;
        // A pregap is either in the track's frames ('V' types) or not stored.
        const bool stored = fields->pregap_type.starts_with('V');
        if (stored && pregap >= frames - pad) return fail(name + ": track " + std::to_string(n) + "'s pregap is longer than it");
        const uint64_t file_start = next + (stored ? 0 : pregap);
        if (file_start + frames + postgap > 600000) return fail(name + ": track " + std::to_string(n) + " runs past a GD-ROM's end");
        t.file_start = static_cast<uint32_t>(file_start);
        t.start = t.file_start + (stored ? pregap : 0);
        if (!stored && t.audio) t.silent_pregap = pregap;
        t.sectors = frames - pad;
        t.postgap = postgap;
        t.postgap_padding = postgap ? pad : 0;
        t.chd_frame = static_cast<uint32_t>(frame);
        frame += (uint64_t{frames} + 3) & ~uint64_t{3};
        if (frame > chd.frame_count) return fail(name + ": its tracks run beyond its data");
        next = file_start + frames + postgap;
        disc.tracks_.push_back(t);
    }
    if (auto r = disc.place_data_tracks(name, true); !r) return std::unexpected(r.error());
    if (auto r = disc.check_layout(name); !r) return std::unexpected(r.error());
    return disc;
}

// Each raw data track as its sectors' headers place it: the first sector with
// a readable header (within the first 1,000: after any blank pregap) says
// where the file starts. With `move`, the track is moved there (a .gdi, a
// .chd); without, a difference is an error. A track with no readable header
// (cooked sectors, or an address past 99 minutes) stays where it was put.
std::expected<void, std::string> Disc::place_data_tracks(const std::string& image, bool move) {
    for (Track& t : tracks_) {
        if (t.audio || t.sector_bytes != kRawSector) continue;
        SectorStream stream;
        uint8_t raw[kRawSector];
        const uint32_t scan = std::min<uint32_t>(t.sectors, 1000);
        for (uint32_t k = 0; k < scan; ++k) {
            if (auto r = stream.read(*this, t, t.file_start + k, 1, raw); !r) return std::unexpected(r.error());
            const auto address = header_address(raw);
            if (!address) continue;
            if (*address < k) return fail(image + ": track " + std::to_string(t.number) + "'s sector headers are malformed");
            const uint32_t file_start = *address - k;
            if (file_start != t.file_start) {
                if (!move)
                    return fail(image + ": track " + std::to_string(t.number) + " should start at sector " + std::to_string(t.file_start) +
                                ", but its sectors say " + std::to_string(file_start));
                t.start = t.start - t.file_start + file_start;
                t.file_start = file_start;
            }
            break;
        }
    }
    return {};
}

// The tracks in order within each area, none overlapping, the high-density
// area starting with a data track at sector 45000.
std::expected<void, std::string> Disc::check_layout(const std::string& image) const {
    if (tracks_.size() < 3 || !tracks_[2].high_density || tracks_[1].high_density)
        return fail(image + ": not a GD-ROM dump (the high-density area must start at track 3)");
    for (size_t i = 1; i < tracks_.size(); ++i) {
        const Track& a = tracks_[i - 1];
        const Track& b = tracks_[i];
        if (a.high_density == b.high_density && b.file_start < a.end_with_postgap())
            return fail(image + ": tracks " + std::to_string(a.number) + " and " + std::to_string(b.number) + " overlap");
    }
    for (const Track& t : tracks_)  // (in 64 bits: a track placed near the top of the address space mustn't wrap)
        if (uint64_t{t.file_start} + t.sectors + t.postgap_padding + t.postgap > 600000) return fail(image + ": track " + std::to_string(t.number) + " runs past a GD-ROM's end");
    if (!tracks_[0].high_density && tracks_[1].end_with_postgap() > kHighDensityStart) return fail(image + ": the single-density area runs into the high-density one");
    if (tracks_[2].audio || tracks_[2].start != kHighDensityStart || tracks_[2].file_start != kHighDensityStart)
        return fail(image + ": track 3 must be a data track starting at sector 45000");
    return {};
}

// ---- Reading sectors ----

struct SectorStream::Chd : ChdFile {};

SectorStream::SectorStream() = default;
SectorStream::~SectorStream() = default;
SectorStream::SectorStream(SectorStream&&) noexcept = default;
SectorStream& SectorStream::operator=(SectorStream&&) noexcept = default;

void SectorStream::close() {
    track_ = nullptr;
    file_ = std::ifstream();
    chd_.reset();
}

std::expected<uint32_t, std::string> SectorStream::read(
    const Disc& disc, const Track& t, uint32_t sector, uint32_t count, uint8_t* out) {
    const uint32_t at = sector - t.file_start;  // the caller keeps it within the track
    if (!disc.chd().empty()) {
        if (!chd_) {
            auto chd = std::make_unique<Chd>();
            if (auto r = chd->open(disc.chd()); !r) return std::unexpected(r.error());
            chd_ = std::move(chd);
        }
        const auto frames = chd_->frames(uint64_t{t.chd_frame} + at, count);
        if (!frames) {
            chd_.reset(); // Reopen the image if the caller retries the failed read.
            return fail("sector " + std::to_string(sector) + ": " + frames.error());
        }
        const uint32_t run = static_cast<uint32_t>(frames->size() / chd_->unit_bytes);
        for (uint32_t i = 0; i < run; ++i)
            std::memcpy(out + size_t{i} * t.sector_bytes, frames->data() + size_t{i} * chd_->unit_bytes, t.sector_bytes);
        return run;
    }
    if (track_ != &t) {
        track_ = nullptr;
        file_ = std::ifstream();
        file_.open(t.file, std::ios::binary);
        if (!file_) return fail("cannot open " + qilin::utf8_path(t.file));
        track_ = &t, next_ = t.file_offset ? UINT32_MAX : t.file_start;  // (a track inside its file: seek to it)
    }
    if (sector != next_) file_.seekg(static_cast<std::streamoff>(t.file_offset + uint64_t{at} * t.sector_bytes)), next_ = sector;
    file_.read(reinterpret_cast<char*>(out), static_cast<std::streamsize>(uint64_t{count} * t.sector_bytes));
    if (!file_) {
        const std::string why = "cannot read sectors starting at " + std::to_string(sector) + " from " + qilin::utf8_path(t.file.filename());
        track_ = nullptr;  // opened again next time
        file_ = std::ifstream();
        return fail(why);
    }
    next_ += count;
    return count;
}

namespace {

// The track whose stored sectors hold `sector`, if any.
const Track* track_at(const Disc& disc, uint32_t sector, bool audio_gaps = false) {
    const auto& tracks = disc.tracks();
    const auto after = std::upper_bound(tracks.begin(), tracks.end(), sector,
        [](uint64_t s, const Track& track) { return s < track.file_start; });
    if (after != tracks.begin()) {
        const auto& track = *std::prev(after);
        // An audio track's unstored sectors after its file (a CHD's padding
        // before its postgap, then the postgap) are on the disc: silence.
        const uint64_t end = audio_gaps && track.audio ? uint64_t{track.end_with_postgap()}
                                                       : uint64_t{track.file_start} + track.sectors;
        if (track.high_density == (sector >= kHighDensityStart) && sector < end) return &track;
    }
    // An unstored pregap is silence belonging to the next audio track.
    if (audio_gaps && after != tracks.end() &&
        after->high_density == (sector >= kHighDensityStart) && after->file_start - sector <= after->silent_pregap)
        return &*after;
    return nullptr;
}

uint64_t sector_count(uint64_t bytes) {
    return bytes / kSectorData + (bytes % kSectorData != 0);
}

std::expected<void, std::string> check_range(const Disc& disc, uint32_t sector, uint64_t count, bool audio) {
    const uint64_t end = uint64_t(sector) + count;
    if (end > (uint64_t{1} << 32)) return fail("read crosses the sector address space");
    for (uint64_t at = sector; at < end;) {
        const Track* track = track_at(disc, static_cast<uint32_t>(at), audio);
        if (!track) return fail("sector " + std::to_string(at) + " is not on the disc");
        if (track->audio != audio)
            return fail("sector " + std::to_string(at) + " is in " + (track->audio ? "audio" : "data") +
                        " track " + std::to_string(track->number));
        at = std::min(end, audio ? uint64_t{track->end_with_postgap()} : uint64_t{track->file_start} + track->sectors);
    }
    return {};
}

}  // namespace

std::expected<std::vector<uint8_t>, std::string> Disc::read_sector(uint32_t sector) const { return read(sector, kSectorData); }

std::expected<std::vector<int16_t>, std::string> Disc::read_audio(uint32_t sector, uint32_t count) const {
    std::vector<int16_t> out;
    AudioReader reader(*this);
    if (auto r = reader.read(sector, count, out); !r) return std::unexpected(r.error());
    return out;
}

std::expected<void, std::string> AudioReader::read(uint32_t sector, uint32_t count, std::vector<int16_t>& out) try {
    // Validate the whole request before resizing samples: guest counts can be malformed.
    if (auto range = check_range(*disc_, sector, count, true); !range) return range;
    constexpr uint32_t kSamples = kRawSector / sizeof(int16_t);
    out.resize(size_t{count} * kSamples);
    for (uint32_t n = 0; n < count;) {
        const uint32_t at = sector + n;
        const auto* gap = track_at(*disc_, at, true);
        if (gap && (at < gap->file_start || at >= gap->end())) {
            const uint32_t boundary = at < gap->file_start ? gap->file_start : gap->end_with_postgap();
            const uint32_t run = std::min(count - n, boundary - at);
            std::fill_n(out.data() + size_t{n} * kSamples, size_t{run} * kSamples, int16_t{0});
            n += run;
            continue;
        }
        if (!track_ || at < track_->file_start || at >= track_->end()) track_ = track_at(*disc_, at);
        if (!track_ || !track_->audio) return fail("sector " + std::to_string(at) + " is not in an audio track");
        const uint32_t limit = std::min(count - n, track_->end() - at);
        int16_t* to = out.data() + size_t{n} * kSamples;
        const auto run = stream_.read(*disc_, *track_, at, limit, reinterpret_cast<uint8_t*>(to));
        if (!run) {
            track_ = nullptr;
            return std::unexpected(run.error());
        }
        if (track_->swapped != (std::endian::native == std::endian::big))
            for (size_t i = 0; i < size_t{*run} * kSamples; ++i) to[i] = std::byteswap(to[i]);
        n += *run;
    }
    return {};
} catch (const std::bad_alloc&) {
    track_ = nullptr;
    stream_.close();
    return fail("out of memory");
}

std::expected<std::vector<uint8_t>, std::string> Disc::read(uint32_t sector, uint64_t bytes) const try {
    const uint64_t sectors = sector_count(bytes);
    if (auto range = check_range(*this, sector, sectors, false); !range) return std::unexpected(range.error());
    std::vector<uint8_t> out(sectors * kSectorData);
    DataReader reader(*this);
    if (auto r = reader.read(sector, static_cast<uint32_t>(sectors), out); !r) return std::unexpected(r.error());
    out.resize(bytes);
    return out;
} catch (const std::bad_alloc&) {
    return fail("out of memory");
}

std::expected<void, std::string> DataReader::read(uint32_t sector, uint32_t count, std::span<uint8_t> out) try {
    if (out.size() != uint64_t{count} * kSectorData)
        return fail("DataReader::read: buffer size doesn't match the count");
    if (count > 1)
        if (auto range = check_range(*disc_, sector, count, false); !range) return range;
    constexpr uint32_t kRawBatch = 16;
    uint8_t raw[kRawBatch * kRawSector];
    for (uint32_t n = 0; n < count;) {
        const uint32_t at = sector + n;
        if (!track_ || at < track_->file_start || at >= track_->end()) {
            track_ = track_at(*disc_, at);
            if (!track_) return fail("sector " + std::to_string(at) + " is not on the disc");
            if (track_->audio) {
                const unsigned number = track_->number;
                track_ = nullptr;
                return fail("sector " + std::to_string(at) + " is in audio track " + std::to_string(number));
            }
        }
        uint8_t* to = out.data() + size_t{n} * kSectorData;
        const bool cooked = track_->sector_bytes == kSectorData;
        const uint32_t available = std::min(count - n, track_->end() - at);
        const uint32_t limit = cooked ? available : std::min(available, kRawBatch);
        const auto run = stream_.read(*disc_, *track_, at, limit, cooked ? to : raw);
        if (!run) {
            track_ = nullptr;
            return std::unexpected(run.error());
        }
        if (!cooked) {
            for (uint32_t k = 0; k < *run; ++k) {
                const uint8_t* block = raw + size_t{k} * kRawSector;
                const auto address = header_address(block);
                const auto name = [&] { return "sector " + std::to_string(at + k); };
                if (!address || block[15] != 1) {
                    if (!std::equal(std::begin(kSync), std::end(kSync), block))
                        return fail(name() + " has no sync pattern: not a raw data sector");
                    if (block[15] != 1) return fail(name() + " is mode " + std::to_string(block[15]) + ", not Mode 1");
                    return fail(name() + " has an invalid Mode 1 address");
                }
                if (*address != at + k) return fail(name() + " carries the address of sector " + std::to_string(*address));
                std::memcpy(to + size_t{k} * kSectorData, block + 16, kSectorData);
            }
        }
        n += *run;
    }
    return {};
} catch (const std::bad_alloc&) {
    track_ = nullptr;
    stream_.close();
    return fail("out of memory");
}

std::expected<Bootstrap, std::string> parse_bootstrap(const std::vector<uint8_t>& ip) {
    if (ip.size() < 256) return fail("the bootstrap is shorter than its 256-byte header");
    // Space-padded on Sega's discs; a homebrew or modified bootstrap pads with NULs, which
    // stayed in the boot file's name, so no file on the disc matched it.
    const auto field = [&](size_t at, size_t n) {
        constexpr std::string_view pad(" \t\r\n\0", 5);
        const std::string_view text(reinterpret_cast<const char*>(ip.data()) + at, n);
        const size_t a = text.find_first_not_of(pad);
        return a == std::string_view::npos ? std::string() : std::string(text.substr(a, text.find_last_not_of(pad) - a + 1));
    };
    Bootstrap b;
    b.hardware = field(0, 16);
    if (b.hardware != "SEGA SEGAKATANA") return fail("not a Dreamcast bootstrap: it doesn't start with 'SEGA SEGAKATANA'");
    b.maker = field(16, 16);
    b.device = field(32, 16);
    b.areas = field(48, 8);
    b.peripherals = field(56, 8);
    b.product = field(64, 10);
    b.version = field(74, 6);
    b.date = field(80, 16);
    b.boot_file = field(96, 16);
    b.company = field(112, 16);
    b.title = field(128, 128);
    if (b.boot_file.empty()) return fail("the bootstrap names no boot file");
    return b;
}

std::expected<Bootstrap, std::string> Disc::bootstrap() const {
    const auto ip = read_sector(kHighDensityStart);
    if (!ip) return std::unexpected(ip.error());
    return parse_bootstrap(*ip);
}

const File* boot_entry(std::span<const File> files, std::string_view name) {
    name = iso9660::boot_name(name);
    if (name.empty()) return nullptr;
    const auto file = std::ranges::find_if(files, [&](const File& entry) { return iso9660::same_path(entry.path, name); });
    return file == files.end() ? nullptr : &*file;
}

namespace {
struct FileExtent {
    uint32_t sector, size;
};

std::expected<FileExtent, std::string> file_extent(const uint8_t* record) {
    const uint32_t start = read_le32(record + 2), size = read_le32(record + 10);
    if (start != std::byteswap(read_le32(record + 6)) || size != std::byteswap(read_le32(record + 14)))
        return fail("ISO 9660: directory record has inconsistent endian copies of its extent");
    const uint64_t sector = uint64_t{start} + record[1];
    if (sector > UINT32_MAX) return fail("ISO 9660: extended attributes run past the sector address space");
    return FileExtent{static_cast<uint32_t>(sector), size};
}

std::expected<std::vector<uint8_t>, std::string> primary_descriptor(const Disc& disc) {
    // The primary volume descriptor can follow other ISO 9660 descriptors.
    for (uint32_t sector = kHighDensityStart + 16;; ++sector) {
        auto descriptor = disc.read_sector(sector);
        if (!descriptor) return descriptor;
        const auto& bytes = *descriptor;
        if (std::string_view(reinterpret_cast<const char*>(bytes.data()) + 1, 5) != "CD001")
            return fail("ISO 9660: invalid volume descriptor at sector " + std::to_string(sector));
        if (bytes[0] == 1) {
            if (bytes[6] != 1) return fail("ISO 9660: unsupported primary volume descriptor version");
            return descriptor;
        }
        if (bytes[0] == 255) return fail("ISO 9660: the volume descriptor set has no primary descriptor");
    }
}

// A name from the disc becomes a host path when the disc is extracted. Besides
// separators, Windows changes some names on its own: it drops trailing spaces
// and dots ("A " and "A." are "A"), reads ':' as a stream name, refuses
// <>"|?* and control characters, and opens a device for CON, PRN, AUX, NUL,
// COM1-9 and LPT1-9, with or without an extension. Two disc names would then
// write one host file, or a file would vanish into a device: refuse them.
bool usable_name(const std::string& name) {
    if (name.empty() || name == "." || name == "..") return false;
    if (name.front() == ' ' || name.back() == ' ' || name.back() == '.') return false;
    for (const char ch : name)
        if (static_cast<unsigned char>(ch) < 0x20 || std::string_view("/\\:<>\"|?*").find(ch) != std::string_view::npos) return false;
    std::string base = name.substr(0, name.find('.'));
    for (char& ch : base) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    while (!base.empty() && base.back() == ' ') base.pop_back();
    if (base == "CON" || base == "PRN" || base == "AUX" || base == "NUL") return false;
    return !(base.size() == 4 && (base.starts_with("COM") || base.starts_with("LPT")) && base[3] >= '1' && base[3] <= '9');
}
}  // namespace

std::expected<std::vector<File>, std::string> Disc::files() const try {
    const auto pvd = primary_descriptor(*this);
    if (!pvd) return std::unexpected(pvd.error());
    if (read_le16(pvd->data() + 128) != kSectorData || std::byteswap(read_le16(pvd->data() + 130)) != kSectorData)
        return fail("ISO 9660: logical block size must be 2048 in both endian copies");
    const auto* root = pvd->data() + 156;
    if (!iso9660::valid_root_record(root)) return fail("ISO 9660: malformed root directory record");
    const auto root_extent = file_extent(root);
    if (!root_extent) return std::unexpected(root_extent.error());

    struct Dir {
        std::string path;
        uint32_t sector, size;
    };
    std::vector<Dir> todo{{"", root_extent->sector, root_extent->size}};
    std::vector<File> out;
    size_t visited = 0;
    std::set<uint32_t> seen;  // directories by sector: one reached twice is a loop
    while (!todo.empty()) {
        const Dir dir = todo.back();
        todo.pop_back();
        if (++visited > 10000 || dir.size == 0 || dir.size % kSectorData || dir.size > (16u << 20))
            return fail("the file system's directories are malformed");
        if (!seen.insert(dir.sector).second) return fail("directory '" + dir.path + "' is reached twice (a loop)");
        const auto data = read(dir.sector, dir.size);
        if (!data) return fail("directory '" + dir.path + "': " + data.error());
        const std::vector<uint8_t>& d = *data;
        // Names differing only in case would be one file where they're
        // extracted to on Windows and macOS: refuse them.
        std::set<std::string, std::less<>> names;
        for (size_t o = 0; o < d.size();) {
            const size_t len = d[o];
            if (len == 0) {  // records don't cross sectors: the rest of this one is padding
                o = (o / kSectorData + 1) * kSectorData;
                continue;
            }
            if (!iso9660::valid_directory_record(d.data() + o, kSectorData - o % kSectorData))
                return fail("directory '" + dir.path + "' has a malformed record");
            const auto extent = file_extent(&d[o]);
            if (!extent) return std::unexpected(extent.error());
            const bool is_dir = d[o + 25] & 2;
            if (d[o + 25] & 0x80) return fail("directory '" + dir.path + "': multi-extent files are not supported");
            const bool interleaved = d[o + 26] || d[o + 27];
            std::string name(reinterpret_cast<const char*>(&d[o + 33]), d[o + 32]);
            o += len;
            if (name == std::string(1, '\0') || name == "\1") continue;  // this directory, its parent
            if (const size_t semi = name.find(';'); semi != std::string::npos) name.resize(semi);
            if (!is_dir && name.ends_with('.')) name.pop_back();  // "README.;1": a file with no extension
            if (!usable_name(name)) return fail("directory '" + dir.path + "' has an unusable file name");
            std::string folded = name;
            for (char& ch : folded) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
            if (!names.insert(std::move(folded)).second) return fail("directory '" + dir.path + "' names '" + name + "' twice");
            const std::string path = dir.path.empty() ? name : dir.path + "/" + name;
            if (interleaved) return fail("'" + path + "' is interleaved: not supported");
            if (is_dir) todo.push_back({path, extent->sector, extent->size});
            else out.push_back({path, extent->sector, extent->size});
        }
    }
    for (const auto& file : out) {
        if (auto range = check_range(*this, file.sector, sector_count(file.size), false); !range)
            return fail(range.error() + " (" + file.path + ")");
    }
    std::ranges::sort(out, {}, &File::path);
    return out;
} catch (const std::bad_alloc&) {
    return fail("out of memory");
}

}  // namespace qilin::gdrom
