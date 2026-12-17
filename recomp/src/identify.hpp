// `qilin identify <disc image or boot file> --json [--build <title>]`: what
// the player's disc is, for the launcher (tools/player-kit/launcher), as the
// contract every project's recompiler keeps (ADOPTING.md there). One JSON
// object on standard output:
//
//   {"ok": true|false, "title": "...", "id": "...", "version": "...", "message": "...", "checked": true|false}
//
// and the exit code: 0 when it is the supported build (`--build`'s, or any
// this port knows without it), 3 when it can be read but isn't (the message
// names what it is and what's needed), 2 when it can't be read at all. The
// message is a plain sentence for the player. Here: the bootstrap names the
// boot file, whose SHA-256 names the build (bootfile.cpp's known builds).
//
// Another release of a known game (its bootstrap names the game: the same
// title, or the same product number, or the American one with "50" after it
// as Sega's European numbers are) whose boot file none of the known builds
// is: exit 0 with "checked": false, a message that says it is built unchecked
// (`qilin lift --unchecked`) and where to report it, and its hashes, which
// cmd_identify also prints on standard error.
#pragma once

#include <filesystem>
#include <span>
#include <string>
#include <string_view>

#include "bootfile.hpp"

namespace qilin {

struct Identity {
    int code = 2;  // 0, 3 or 2, as above
    bool ok = false;
    bool checked = true;  // false: another release of the game, built unchecked
    std::string title, id, version, message;
    std::string report;  // an unchecked release: what to report (boot file and hashes), for standard error
};

// `want` is a known build's title ("Toy Commander (USA)"), or empty for any;
// `builds` the builds this port knows (the tests give their own).
Identity identify(const std::filesystem::path& input, std::string_view want, std::span<const KnownBuild> builds);
inline Identity identify(const std::filesystem::path& input, std::string_view want) { return identify(input, want, known_builds()); }

std::string to_json(const Identity& identity);

}  // namespace qilin
