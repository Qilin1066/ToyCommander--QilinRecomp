// Where this port keeps what it writes (paths.hpp).
#include "qilin/host/paths.hpp"

#include <cstdio>
#include <cstdlib>
#include <string>
#include <system_error>

#include "qilin/host/vulkan.hpp"
#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
#if defined(QILIN_IOS)
#include "qilin/host/ios.hpp"
#endif

namespace qilin::host {

namespace {
#if defined(_WIN32)
std::filesystem::path portable_data_base() {
    std::wstring name(512, L'\0');
    for (;;) {
        const DWORD n = GetModuleFileNameW(nullptr, name.data(), static_cast<DWORD>(name.size()));
        if (!n) die("can't find the executable's folder for saves");
        if (n < name.size()) {
            name.resize(n);
            break;
        }
        name.resize(name.size() * 2);
    }
    auto folder = std::filesystem::path(name).parent_path();
    // The downloaded game lives in work/ (or work/<game>/ in a shared
    // kit). Starting it directly must use the launcher's data/ too.
    auto work = folder.filename() == QILIN_APP ? folder.parent_path() : folder;
    std::error_code ec;
    if (work.filename() == "work" && std::filesystem::is_regular_file(work.parent_path() / "kit" / "game.txt", ec))
        folder = work.parent_path();
    return folder / "data";
}
#else
std::filesystem::path user_data_base() {
#if defined(QILIN_IOS)
    // The app's Documents, which the Files app shows (UIFileSharingEnabled):
    // the player can copy saves and texture packs in and out.
    return ios::documents();
#elif defined(__APPLE__)
    if (const char* p = std::getenv("HOME"); p && *p) return std::filesystem::path(p) / "Library" / "Application Support";
#else
    if (const char* p = std::getenv("XDG_DATA_HOME"); p && *p) return p;
    if (const char* p = std::getenv("HOME"); p && *p) return std::filesystem::path(p) / ".local" / "share";
#endif
    return {};
}
#endif

// For messages: UTF-8 everywhere (path::string() is the ANSI code page on
// Windows, which can't spell every user name).
std::string utf8(const std::filesystem::path& p) {
    const std::u8string s = p.u8string();
    return std::string(reinterpret_cast<const char*>(s.data()), s.size());
}

}  // namespace

std::filesystem::path user_folder() {
    static const std::filesystem::path folder = [] {
        std::filesystem::path p;
        std::error_code ec;
#if defined(_WIN32)
        if (const wchar_t* env = _wgetenv(L"QILIN_SAVE_DIR"); env && *env) {
#else
        if (const char* env = std::getenv("QILIN_SAVE_DIR"); env && *env) {
#endif
            p = env;
        } else {
#if defined(_WIN32)
            p = portable_data_base() / QILIN_APP;
#else
            const std::filesystem::path base = user_data_base();
            // (Naming only what this system looks at.)
#if defined(_WIN32)
            constexpr const char* looked_at = "no LOCALAPPDATA";
#elif defined(QILIN_IOS)
            constexpr const char* looked_at = "the app has no Documents folder";
#elif defined(__APPLE__)
            constexpr const char* looked_at = "no HOME";
#else
            constexpr const char* looked_at = "no XDG_DATA_HOME or HOME";
#endif
            if (base.empty()) die("can't find a folder for saves: %s (or set QILIN_SAVE_DIR)", looked_at);
            p = base / "qilin" / QILIN_APP;
#endif
        }
        std::filesystem::create_directories(p, ec);
        if (ec) die("can't create %s: %s", utf8(p).c_str(), ec.message().c_str());
        return p;
    }();
    return folder;
}

}  // namespace qilin::host
