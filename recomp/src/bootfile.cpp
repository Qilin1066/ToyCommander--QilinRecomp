#include "bootfile.hpp"
#include "path.hpp"

#include <fstream>
#include <system_error>

#include "sha256.hpp"

namespace qilin {

namespace {

// Where a player reports a release of either game that isn't one of these (built unchecked).
constexpr std::string_view kIssues = "https://github.com/Qilin1066/ToyCommander--QilinRecomp/issues";

constexpr KnownBuild kKnownBuilds[] = {
    // USA (En,Fr,De,Es). Product number, version and date as the disc's
    // bootstrap sector gives them; docs/disc-analysis.md has what was checked.
    {"ee68a326da964fec5892b7226311f2293fd3a0bbf5bac496ec82991964d49bbd", "MK-57020", "V1.022",
     "Toy Commander (USA)", "TOY COMMANDER", kIssues},
    // Toy Racer, Europe (En,Fr,De,Es): `1TOYRACE.BIN`.
    {"da29a065f9db779f0c95d778de36c019848b211ad93a667244bf58e9a10ee5d4", "MK-5114950", "V1.050",
     "Toy Racer (Europe)", "TOY RACER", kIssues},
};

std::string hex32(uint32_t v) {
    static constexpr char kHex[] = "0123456789ABCDEF";
    std::string s = "0x";
    for (int shift = 28; shift >= 0; shift -= 4) s += kHex[(v >> shift) & 15];
    return s;
}

std::unexpected<std::string> fail(std::string message) { return std::unexpected(std::move(message)); }

}  // namespace

std::span<const KnownBuild> known_builds() { return kKnownBuilds; }

const KnownBuild* known_build(std::string_view sha256_hex) {
    for (const KnownBuild& b : kKnownBuilds)
        if (b.sha256 == sha256_hex) return &b;
    return nullptr;
}

std::expected<BootFile, std::string> BootFile::load(const std::filesystem::path& path) {
    const std::string shown = utf8_path(path);
    std::error_code ec;
    if (!std::filesystem::is_regular_file(path, ec) || ec) return fail("not a regular boot file: " + shown);
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    if (!f) return fail("cannot open " + shown);
    const std::streamoff size = f.tellg();
    if (size < 0) return fail("cannot measure " + shown);
    if (size == 0) return fail("not a boot file: empty");
    constexpr uint64_t room = uint64_t(kRamBase) + kRamSize - kBootFileBase;
    if (static_cast<uint64_t>(size) > room) return fail("not a boot file: larger than the available Dreamcast RAM");
    std::vector<uint8_t> bytes(static_cast<size_t>(size));
    f.seekg(0);
    f.read(reinterpret_cast<char*>(bytes.data()), size);
    if (!f) return fail("cannot read the complete boot file: " + shown);
    if (f.peek() != std::char_traits<char>::eof() || f.bad()) return fail("boot file changed while being read: " + shown);
    return parse(bytes);
}

std::expected<BootFile, std::string> BootFile::parse(std::span<const uint8_t> file) {
    if (file.empty()) return fail("not a boot file: it is empty");
    if (file.size() % 2) return fail("not a boot file: an odd number of bytes (SH-4 instructions are 16-bit words)");
    const uint64_t room = uint64_t(kRamBase) + kRamSize - kBootFileBase;
    if (file.size() > room)
        return fail("not a boot file: " + std::to_string(file.size()) + " bytes don't fit in the Dreamcast's RAM above " +
                    hex32(kBootFileBase));
    BootFile boot;
    boot.image_.assign(file.begin(), file.end());
    boot.sha256 = sha256_hex(file);
    return boot;
}

uint8_t BootFile::u8(uint32_t a) const {
    if (!mapped(a)) throw BootFileError("read outside the boot file at " + hex32(a));
    return image_[a - kBootFileBase];
}

uint16_t BootFile::u16(uint32_t a) const {
    if (!mapped(a, 2)) throw BootFileError("read outside the boot file at " + hex32(a));
    return read_le16(image_.data() + (a - kBootFileBase));
}

uint32_t BootFile::u32(uint32_t a) const {
    if (!mapped(a, 4)) throw BootFileError("read outside the boot file at " + hex32(a));
    return read_le32(image_.data() + (a - kBootFileBase));
}

}  // namespace qilin
