// `qilin identify` (identify.hpp).
#include "identify.hpp"

#include <algorithm>
#include <fstream>
#include <system_error>
#include <utility>
#include <vector>

#include "disc_track_path.hpp"
#include "gdrom.hpp"
#include "iso9660.hpp"
#include "path.hpp"
#include "sha256.hpp"

namespace qilin {

namespace fs = std::filesystem;

namespace {

// "V1.022" as "1.022".
std::string plain_version(std::string_view v) {
    if (!v.empty() && (v.front() == 'V' || v.front() == 'v')) v.remove_prefix(1);
    return std::string(v);
}

// "Toy Commander (USA), MK-57020 version 1.022"
std::string describe(const KnownBuild& b) {
    return std::string(b.title) + ", " + std::string(b.product) + " version " + plain_version(b.version);
}

// Every build, as " This download is for A or B.": what a player needs.
std::string for_any(std::span<const KnownBuild> builds) {
    if (builds.empty()) return {};
    std::string out = " This download is for ";
    for (size_t i = 0; i < builds.size(); ++i) out += (i ? i + 1 < builds.size() ? "; " : " or " : "") + describe(builds[i]);
    return out + ".";
}

// The bootstrap's area symbols (J, U, E) as ", region USA" or ", regions
// Japan, USA and Europe"; empty when it names none.
std::string regions(std::string_view areas) {
    std::vector<std::string_view> names;
    if (areas.find('J') != std::string_view::npos) names.push_back("Japan");
    if (areas.find('U') != std::string_view::npos) names.push_back("USA");
    if (areas.find('E') != std::string_view::npos) names.push_back("Europe");
    if (names.empty()) return {};
    std::string out = names.size() == 1 ? ", region " : ", regions ";
    for (size_t i = 0; i < names.size(); ++i) out += std::string(i ? i + 1 < names.size() ? ", " : " and " : "") + std::string(names[i]);
    return out;
}

// "a .gdi image": the kind of file chosen, by its extension.
std::string image_kind(const fs::path& input) {
    std::string ext = utf8_path(input.extension());
    for (char& c : ext)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return "a " + ext + " image";
}

// Letters and digits only, in capitals: "Toy Commander" and "TOYCOMMANDER" are one name.
std::string plain_name(std::string_view s) {
    std::string out;
    for (const char c : s) {
        if (c >= 'a' && c <= 'z') out += static_cast<char>(c - 'a' + 'A');
        else if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) out += c;
    }
    return out;
}

// A product number's family: Sega's European number is the American one with
// "50" after it ("MK-5106450", "MK-51064"), so "MK-" and five digits name the
// game; any other number stands for itself. Spaces around it don't count.
std::string product_family(std::string_view p) {
    while (!p.empty() && p.front() == ' ') p.remove_prefix(1);
    while (!p.empty() && p.back() == ' ') p.remove_suffix(1);
    const bool sega = p.size() >= 8 && p.starts_with("MK-") &&
                      std::all_of(p.begin() + 3, p.begin() + 8, [](char c) { return c >= '0' && c <= '9'; });
    return std::string(sega ? p.substr(0, 8) : p);
}

// Whether the bootstrap names `b`'s game (another release of it, perhaps): the
// same title, or a product number of the same family.
bool same_game(const gdrom::Bootstrap& ip, const KnownBuild& b) {
    if (!b.ip_title.empty() && !plain_name(b.ip_title).empty() && plain_name(ip.title) == plain_name(b.ip_title)) return true;
    const std::string family = product_family(ip.product);
    return !family.empty() && family == product_family(b.product);
}

// "Toy Commander (USA)" as "Toy Commander": the game's name without its region.
std::string_view game_name(std::string_view title) {
    const size_t bracket = title.rfind(" (");
    return bracket == std::string_view::npos ? title : title.substr(0, bracket);
}

// "Europe", "Japan, USA and Europe": the regions the bootstrap's area symbols name.
std::string region_names(std::string_view areas) {
    const std::string listed = regions(areas);  // ", region Europe" or ", regions ..."
    const size_t space = listed.find(' ', 2);
    return space == std::string::npos ? std::string() : listed.substr(space + 1);
}

Identity answer(int code, std::string message) {
    Identity i;
    i.code = code;
    i.ok = code == 0;
    i.message = std::move(message);
    return i;
}

// A demo of one of these games on a disc that starts another program (a magazine's demo disc): its boot file, in
// a folder of its own. It is its own version of the game's program, which nothing here describes.
struct Demo {
    std::string_view game;
    const gdrom::File* file = nullptr;
};
Demo demo_on(std::span<const gdrom::File> files) {
    constexpr std::pair<std::string_view, std::string_view> kBootFiles[] = {{"1GUTH.BIN", "Toy Commander"}, {"1TOYRACE.BIN", "Toy Racer"}};
    for (const auto& [name, game] : kBootFiles)
        for (const gdrom::File& f : files) {
            const size_t slash = f.path.rfind('/');
            if (slash != std::string::npos && iso9660::same_path(std::string_view(f.path).substr(slash + 1), name)) return {game, &f};
        }
    return {};
}

// The length of the well-formed UTF-8 sequence at the start of `s` (overlong forms, surrogates
// and code points past U+10FFFF refused, as the launcher's JSON reader refuses them), 0 if none.
std::size_t utf8_sequence(std::string_view s) {
    const auto lead = static_cast<unsigned char>(s[0]);
    const std::size_t length = lead >= 0xC2 && lead <= 0xDF ? 2 : lead >= 0xE0 && lead <= 0xEF ? 3 : lead >= 0xF0 && lead <= 0xF4 ? 4 : 0;
    if (!length || length > s.size()) return 0;
    uint32_t cp = lead & (0x7Fu >> length);
    for (std::size_t i = 1; i < length; ++i) {
        const auto next = static_cast<unsigned char>(s[i]);
        if ((next & 0xC0) != 0x80) return 0;
        cp = cp << 6 | (next & 0x3Fu);
    }
    if ((length == 3 && cp < 0x800) || (length == 4 && cp < 0x10000) || (cp >= 0xD800 && cp <= 0xDFFF) || cp > 0x10FFFF) return 0;
    return length;
}

std::string json_string(std::string_view s) {
    std::string out = "\"";
    for (std::size_t at = 0; at < s.size(); ++at) {
        const char c = s[at];
        const auto u = static_cast<unsigned char>(c);
        if (u >= 0x80) {
            // A disc's bootstrap is bytes, not always UTF-8 (a Japanese disc's Shift-JIS title, a
            // damaged IP.BIN), and so is a Linux file name: a byte that isn't UTF-8 is U+FFFD, so
            // the answer stays JSON the launcher reads (it refused the whole answer).
            if (const std::size_t length = utf8_sequence(s.substr(at))) {
                out.append(s.substr(at, length));
                at += length - 1;
            } else {
                out += "\\ufffd";
            }
            continue;
        }
        if (c == '"' || c == '\\') {
            out += '\\';
            out += c;
        } else if (c == '\n') {
            out += "\\n";
        } else if (c == '\r') {
            out += "\\r";
        } else if (c == '\t') {
            out += "\\t";
        } else if (u < 0x20) {
            static constexpr char kHex[] = "0123456789abcdef";
            out += "\\u00";
            out += kHex[u >> 4];
            out += kHex[u & 15];
        } else {
            out += c;  // UTF-8 as it is
        }
    }
    return out + "\"";
}

}  // namespace

Identity identify(const fs::path& input, std::string_view want, std::span<const KnownBuild> builds) {
    const KnownBuild* wanted = nullptr;
    if (!want.empty()) {
        for (const KnownBuild& b : builds)
            if (b.title == want) wanted = &b;
        if (!wanted) return answer(2, "This recompiler knows no build called " + std::string(want) + ".");
    }
    const std::string for_text = wanted ? " This download is for " + describe(*wanted) + "." : std::string();
    // What a player needs, for a disc that isn't it: the wanted build, or any.
    const std::string needed = wanted ? for_text : for_any(builds);
    const std::string shown = utf8_path(input);
    std::error_code ec;
    if (!fs::exists(input, ec)) return answer(2, "Can't find " + shown + ".");
    if (fs::is_directory(input, ec)) return answer(2, shown + " is a folder, not a disc image." + for_text);

    // The boot file's bytes: from the disc (the file its bootstrap names), or
    // the boot file itself.
    std::vector<uint8_t> bytes;
    Identity held_demo;  // the answer for a disc that only holds a demo of a game (demo.title set)
    std::string says;  // what the bootstrap says the disc is
    gdrom::Bootstrap ip;
    std::string ip_sha256;  // IP.BIN's: the high-density area's first 16 sectors, as the game hashes it
    if (gdrom::Disc::is_image(input)) {
        auto disc = gdrom::Disc::open(input);
        if (!disc) return answer(2, "Can't read this disc image: " + disc.error() + ".");
        auto boot = disc->bootstrap();
        if (!boot) return answer(3, "This disc image has no Dreamcast bootstrap (" + boot.error() + ")." + for_text);
        ip = std::move(*boot);
        says = (ip.title.empty() ? std::string("a Dreamcast disc") : ip.title) + (ip.product.empty() ? "" : ", product " + ip.product) +
               (ip.version.empty() ? "" : ", version " + plain_version(ip.version)) + regions(ip.areas);
        const auto files = disc->files();
        // DREAMON boots its own menu. Its nested executable needs its own runtime
        // setup and must never be treated as the retail game's boot file.
        if (plain_name(ip.product) == "832005150" && plain_version(ip.version) == "1.000") {
            constexpr std::string_view path = "TOY_COMMANDER/1GUTH.BIN";
            constexpr std::string_view expected = "b49895268e3eff348ec064f6110567110e67add444412a8657c63ed510db695b";
            std::string detail;
            if (!files) {
                detail = " Can't read this disc's files: " + files.error() + ".";
            } else {
                const auto demo = std::ranges::find_if(*files, [path](const gdrom::File& entry) {
                    return iso9660::same_path(entry.path, path);
                });
                if (demo == files->end()) detail = " The disc does not contain " + std::string(path) + ".";
                else if (demo->size == 0) detail = " The demo executable is empty.";
                else if (demo->size > kRamSize - (kBootFileBase - kRamBase)) detail = " The demo executable is too large for Dreamcast RAM.";
                else if (const auto payload = disc->read_file(*demo)) {
                    const std::string hash = sha256_hex(*payload);
                    detail = hash == expected ? " The reported Toy Commander demo executable was found."
                                              : " The demo executable differs from the reported build (SHA-256 " + hash + ").";
                } else detail = " Can't read " + std::string(path) + ": " + payload.error() + ".";
            }
            Identity i = answer(3, "This is DREAMON 16. The Christmas and Summer demo missions are unsupported." + detail + needed);
            // The combined launcher keeps a rejection's details when the title names one of its games.
            i.title = "Toy Commander (DREAMON 16 demo)";
            i.id = ip.product;
            i.version = plain_version(ip.version);
            return i;
        }
        if (!files) return answer(2, "Can't read this disc's files: " + files.error() + ".");
        if (const Demo found = demo_on(*files); found.file) {
            std::string hash;
            if (found.file->size == 0 || found.file->size > kRamSize - (kBootFileBase - kRamBase)) hash = "not a program's size";
            else if (const auto program = disc->read_file(*found.file)) hash = "SHA-256 " + sha256_hex(*program);
            else hash = "can't be read: " + program.error();
            const std::string game(found.game);
            held_demo = answer(3, "This disc (" + says + ") holds a demo of " + game + ", " + found.file->path + " (" + hash +
                                 "). A demo is its own version of the game's program, which this download can't play yet: if you "
                                 "would like it added, please report this message." + needed);
            // (The combined launcher keeps a rejection's details when the title names one of its games.)
            held_demo.title = game + " (demo)";
            held_demo.id = ip.product;
            held_demo.version = plain_version(ip.version);
        }
        const auto* file = gdrom::boot_entry(*files, ip.boot_file);
        if (!file) {
            if (!held_demo.title.empty()) return held_demo;
            Identity i = answer(3, "This disc (" + says + ") has no " + ip.boot_file + ", the file it starts." + needed);
            i.title = ip.title;
            i.id = ip.product;
            i.version = plain_version(ip.version);
            return i;
        }
        auto read = disc->read_file(*file);
        if (!read) return answer(2, "Can't read " + ip.boot_file + " from this disc: " + read.error() + ".");
        bytes = std::move(*read);
        if (auto system_area = disc->read(45000, 16 * 2048)) ip_sha256 = sha256_hex(*system_area);
    } else {
        auto boot = BootFile::load(input);
        if (!boot) return answer(2, "Can't read " + shown + " as a disc image (.cue, .gdi or .chd) or a boot file: " + boot.error() + ".");
        bytes.assign(boot->image().begin(), boot->image().end());
    }

    const std::string sha = sha256_hex(bytes);
    const KnownBuild* build = nullptr;
    for (const KnownBuild& b : builds)
        if (b.sha256 == sha) build = &b;
    // Another release of a known game: its bootstrap names the game, and its boot file is none of
    // the known builds. It is built unchecked (qilin lift --unchecked): the player is told so, and
    // what to report.
    const KnownBuild* game = nullptr;
    if (!build && !says.empty())
        for (const KnownBuild& b : builds)
            if (!game && same_game(ip, b)) game = &b;
    if (game) {
        const std::string where = region_names(ip.areas);
        const std::string name = std::string(game_name(game->title)) + (where.empty() ? "" : " (" + where + ")");
        const std::string release =
            (ip.product.empty() ? std::string() : ", " + ip.product) + (ip.version.empty() ? "" : " version " + plain_version(ip.version));
        Identity i = answer(0, "");
        i.title = name;
        i.id = ip.product;
        i.version = plain_version(ip.version);
        i.checked = false;
        i.report = ip.boot_file + " SHA-256 " + sha + ", IP.BIN SHA-256 " + (ip_sha256.empty() ? std::string("(unreadable)") : ip_sha256);
        if (wanted && game_name(wanted->title) != game_name(game->title)) {
            i.code = 3;
            i.ok = false;
            i.message = "This is " + name + release + ", a release this port has no description of." + for_text;
            return i;
        }
        i.message = "This is " + name + release + " (" + ip.boot_file +
                    "): a release of the game this port has no description of, so it is built as an experimental build. It plays only as far as the "
                    "recompiler's own analysis reaches, without widescreen and the port's other additions, and may stop early. If it "
                    "does, please report it" +
                    (game->issues.empty() ? std::string() : " at " + std::string(game->issues)) +
                    ", with the game's message or with these: " + i.report + ".";
        return i;
    }
    if (!build) {
        if (!held_demo.title.empty()) return held_demo;
        // What it is (its region and the kind of file too), and what's needed.
        Identity i = answer(3, says.empty() ? "This boot file isn't a version this download knows (SHA-256 " + sha + ")." + needed
                                            : "This disc isn't a version this download knows. It is " + image_kind(input) +
                                                  " whose bootstrap says it is " + says + "." + needed);
        i.title = ip.title;
        i.id = ip.product;
        i.version = plain_version(ip.version);
        return i;
    }
    Identity i = answer(0, "");
    i.title = std::string(build->title);
    i.id = std::string(build->product);
    i.version = plain_version(build->version);
    if (wanted && wanted != build) {
        i.code = 3;
        i.ok = false;
        i.message = "This is " + std::string(build->title) + "." + for_text;
        return i;
    }
    i.message = "This is " + describe(*build) + ": the right disc.";
    return i;
}

std::string to_json(const Identity& i) {
    return std::string("{\"ok\": ") + (i.ok ? "true" : "false") + ", \"title\": " + json_string(i.title) + ", \"id\": " + json_string(i.id) +
           ", \"version\": " + json_string(i.version) + ", \"message\": " + json_string(i.message) +
           ", \"checked\": " + (i.checked ? "true" : "false") + "}\n";
}

SheetAnswer identify_sheet(const fs::path& path) {
    const auto refused = [](const std::string& message) {
        return SheetAnswer{2, "{\"ok\": false, \"format\": \"\", \"files\": [], \"area_marked\": false, \"tracks\": [], \"message\": " +
                                  json_string(message) + "}\n"};
    };
    const std::string name = utf8_path(path.filename());
    const auto kind = disc_sheet::kind_of(name);
    if (!kind) return refused(name + " isn't a track sheet: choose the disc's .cue or .gdi");
    std::error_code ec;
    const auto size = fs::file_size(path, ec);
    if (ec) return refused("Can't find " + utf8_path(path) + ".");
    if (size > disc_sheet::kMaxSheetBytes) return refused(name + ": too large for a track sheet");
    std::string text(static_cast<std::size_t>(size), '\0');
    std::ifstream in(path, std::ios::binary);
    if (!in || !in.read(text.data(), static_cast<std::streamsize>(text.size()))) return refused("Can't read " + utf8_path(path) + ".");
    const auto sheet = disc_sheet::parse(text, *kind);
    if (!sheet) return refused(name + (sheet.error().starts_with("line ") ? " " : ": ") + sheet.error());
    const auto flag = [](bool b) { return std::string(b ? "true" : "false"); };
    std::string out = std::string("{\"ok\": true, \"format\": \"") + (*kind == disc_sheet::Kind::cue ? "cue" : "gdi") + "\", \"files\": [";
    for (std::size_t i = 0; i < sheet->files.size(); ++i) out += (i ? ", " : "") + json_string(sheet->files[i]);
    out += "], \"area_marked\": " + flag(sheet->area_marked) + ", \"tracks\": [";
    for (std::size_t i = 0; i < sheet->tracks.size(); ++i) {
        const disc_sheet::Track& t = sheet->tracks[i];
        out += std::string(i ? ", " : "") + "{\"number\": " + std::to_string(t.number) + ", \"line\": " + std::to_string(t.line) +
               ", \"file\": " + json_string(t.file) + ", \"type\": " + json_string(t.file_type) + ", \"mode\": " + json_string(t.mode) +
               ", \"audio\": " + flag(t.audio) + ", \"sector_bytes\": " + std::to_string(t.sector_bytes) +
               ", \"shares_file\": " + flag(t.shares_file) + ", \"high_density\": " + flag(t.high_density) +
               ", \"pregap\": " + std::to_string(t.pregap.value_or(0)) + ", \"postgap\": " + std::to_string(t.postgap.value_or(0)) +
               ", \"indexes\": [";
        for (std::size_t k = 0; k < t.indexes.size(); ++k)
            out += std::string(k ? ", " : "") + "[" + std::to_string(t.indexes[k].number) + ", " + std::to_string(t.indexes[k].sector) + "]";
        out += "], \"start\": " + std::to_string(t.start) + ", \"offset\": " + std::to_string(t.offset) + "}";
    }
    return SheetAnswer{0, out + "], \"message\": \"\"}\n"};
}

}  // namespace qilin
