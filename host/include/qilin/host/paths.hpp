// Where this port keeps what it writes (saves, settings, the pipeline cache).
//
// Runtime code: no std::format (macOS 10.15).
#pragma once

#include <filesystem>

namespace qilin::host {

// The game's data folder: data/<game> beside the launcher on Windows (or
// beside a standalone executable). On other systems, qilin/<game> in the
// platform's per-user application data: macOS's ~/Library/Application
// Support, iOS's Documents, or $XDG_DATA_HOME / ~/.local/share elsewhere.
// QILIN_SAVE_DIR overrides the location. Created if missing.
std::filesystem::path user_folder();

}  // namespace qilin::host
