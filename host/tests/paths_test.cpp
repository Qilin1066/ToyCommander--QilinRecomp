// The data folder (paths.cpp) when its name is outside the system's ANSI code
// page, as a Japanese or Cyrillic user name on an English Windows makes it:
// QILIN_SAVE_DIR is read as Unicode, and a save and a settings file written
// there read back.
#include "qilin/host/file_store.hpp"
#include "qilin/host/paths.hpp"
#include "path.hpp"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <string>

namespace fs = std::filesystem;

int main(int argc, char**) {
    int failures = 0;
    const auto check = [&](bool ok, const char* label) {
        if (!ok) ++failures, std::fprintf(stderr, "FAIL: %s\n", label);
    };
    const bool portable = argc > 1;
    fs::path dir = fs::temp_directory_path() / fs::path(u8"qilin_data_保存_Ж_é") / "qilin" / "toycommander";
    std::error_code ec;
    if (!portable) fs::remove_all(dir.parent_path().parent_path(), ec);
#if defined(_WIN32)
    if (portable) {
        const wchar_t* expected = _wgetenv(L"QILIN_EXPECT_DATA_DIR");
        if (!expected || !*expected) return 2;
        dir = expected;
    }
    check(_wputenv_s(L"QILIN_SAVE_DIR", portable ? L"" : dir.c_str()) == 0, "set or clear QILIN_SAVE_DIR");
#else
    if (portable) return 2;
    check(setenv("QILIN_SAVE_DIR", dir.c_str(), 1) == 0, "set QILIN_SAVE_DIR");
#endif
    const fs::path folder = qilin::host::user_folder();
    check(folder == dir, "the data folder is the expected location, every character kept");
    check(fs::is_directory(dir, ec), "the data folder is made");
    check(portable || qilin::utf8_path(folder).ends_with(reinterpret_cast<const char*>(u8"qilin_data_保存_Ж_é/qilin/toycommander")) ||
              qilin::utf8_path(folder).ends_with(reinterpret_cast<const char*>(u8"qilin_data_保存_Ж_é\\qilin\\toycommander")),
          "the data folder's name in messages is UTF-8");

    std::string bytes;
    check(qilin::host::atomic_write(folder / "memory_card_a1.bin", std::string(128, '\x5A')), "write a memory card there");
    check(qilin::host::read_file(folder / "memory_card_a1.bin", bytes) && bytes == std::string(128, '\x5A'), "read it back");
    check(qilin::host::atomic_write(folder / "toycommander.ini", "msaa = 4\n"), "write a settings file there");
    check(qilin::host::read_file(folder / "toycommander.ini", bytes) && bytes == "msaa = 4\n", "read it back");

    if (!portable) fs::remove_all(dir.parent_path().parent_path(), ec);
    if (failures) return 1;
    std::puts("paths: ok");
    return 0;
}
