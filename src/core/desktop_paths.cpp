#include "dexorgan/desktop_paths.hpp"
#include <cstdlib>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <shlobj.h>
#include <objbase.h>
#endif

namespace dexorgan {
fs::path desktop_directory() {
#ifdef _WIN32
    PWSTR raw_path = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Desktop, KF_FLAG_DEFAULT, nullptr, &raw_path)) && raw_path) {
        fs::path result(raw_path);
        CoTaskMemFree(raw_path);
        return result;
    }
    if (raw_path) CoTaskMemFree(raw_path);
    const wchar_t* profile = _wgetenv(L"USERPROFILE");
    if (profile) return fs::path(profile) / L"Desktop";
#else
    if (const char* home = std::getenv("HOME")) return fs::path(home) / "Desktop";
#endif
    return {};
}

fs::path default_data_directory() {
#ifdef _WIN32
    if (const wchar_t* appdata = _wgetenv(L"LOCALAPPDATA")) return fs::path(appdata) / L"DexOrgan";
    if (const wchar_t* profile = _wgetenv(L"USERPROFILE")) return fs::path(profile) / L"AppData" / L"Local" / L"DexOrgan";
#else
    if (const char* xdg = std::getenv("XDG_DATA_HOME")) return fs::path(xdg) / "DexOrgan";
    if (const char* home = std::getenv("HOME")) return fs::path(home) / ".local" / "share" / "DexOrgan";
#endif
    return fs::current_path() / "DexOrganData";
}
}
