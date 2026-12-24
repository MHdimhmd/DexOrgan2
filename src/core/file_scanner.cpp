#include "dexorgan/file_scanner.hpp"
#include <algorithm>
#include <cctype>
#include <system_error>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

namespace dexorgan {
namespace {
std::string lower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return value;
}

bool hidden_file(const fs::path& path) {
#ifdef _WIN32
    const auto attributes = GetFileAttributesW(path.c_str());
    return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_HIDDEN) != 0;
#else
    const auto name = path.filename().string();
    return !name.empty() && name.front() == '.';
#endif
}
}

ScanReport FileScanner::scan(const fs::path& directory) const {
    return scan(directory, Options{});
}

ScanReport FileScanner::scan(const fs::path& directory, const Options& options) const {
    ScanReport report;
    std::error_code ec;
    if (!fs::exists(directory, ec) || ec) {
        report.warnings.emplace_back("Desktop path does not exist or cannot be accessed: " + path_to_utf8(directory));
        return report;
    }
    if (!fs::is_directory(directory, ec) || ec) {
        report.warnings.emplace_back("The selected path is not a directory: " + path_to_utf8(directory));
        return report;
    }

    fs::directory_iterator it(directory, fs::directory_options::skip_permission_denied, ec);
    const fs::directory_iterator end;
    if (ec) {
        report.warnings.emplace_back("Cannot enumerate directory: " + ec.message());
        return report;
    }

    for (; it != end; it.increment(ec)) {
        if (ec) {
            report.warnings.emplace_back("An entry could not be read: " + ec.message());
            ec.clear();
            continue;
        }
        const fs::path path = it->path();
        const auto status = it->symlink_status(ec);
        if (ec) { ec.clear(); continue; }
        const bool symlink = fs::is_symlink(status);
        if (symlink && !options.include_symlinks) continue;
        if (fs::is_directory(status)) continue;
        if (!fs::is_regular_file(status) && !(symlink && options.include_symlinks)) continue;

#ifdef _WIN32
        const auto attributes = GetFileAttributesW(path.c_str());
        if (attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_SYSTEM) != 0) continue;
#endif
        const bool hidden = hidden_file(path);
        if (hidden && !options.include_hidden) continue;

        FileEntry entry;
        entry.path = path;
        entry.filename = path_to_utf8(path.filename());
        entry.extension = lower(path.extension().string());
        if (!entry.extension.empty() && entry.extension.front() == '.') entry.extension.erase(0, 1);
        entry.is_shortcut = entry.extension == "lnk" || entry.extension == "url";
        entry.is_symlink = symlink;
        entry.is_hidden = hidden;
        if (!symlink) {
            entry.size_bytes = it->file_size(ec);
            if (ec) { entry.size_bytes = 0; ec.clear(); }
            entry.modified = it->last_write_time(ec);
            if (ec) ec.clear();
        }
        report.files.push_back(std::move(entry));
    }
    std::sort(report.files.begin(), report.files.end(), [](const FileEntry& a, const FileEntry& b) {
        return a.filename < b.filename;
    });
    return report;
}

} // namespace dexorgan
