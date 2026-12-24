#pragma once

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace dexorgan {

namespace fs = std::filesystem;

[[nodiscard]] inline std::string path_to_utf8(const fs::path& path) {
    const auto encoded = path.u8string();
    return std::string(reinterpret_cast<const char*>(encoded.data()), encoded.size());
}
[[nodiscard]] inline fs::path path_from_utf8(const std::string& value) {
    std::u8string encoded;
    encoded.reserve(value.size());
    for (const unsigned char ch : value) encoded.push_back(static_cast<char8_t>(ch));
    return fs::path(encoded);
}

enum class Category {
    Media, Photos, Videos, Music,
    Documents, Pdf, Text, Office,
    Programming, University, Applications, Archives, Other, Unknown
};

[[nodiscard]] std::string to_string(Category category);
[[nodiscard]] Category category_from_string(const std::string& value);

struct FileEntry {
    fs::path path;
    std::string filename;
    std::string extension;
    std::uintmax_t size_bytes{0};
    fs::file_time_type modified{};
    bool is_shortcut{false};
    bool is_symlink{false};
    bool is_hidden{false};
};

struct ScanReport {
    std::vector<FileEntry> files;
    std::vector<std::string> warnings;
};

struct Rule {
    std::string id;
    Category category{Category::Unknown};
    std::vector<std::string> extensions;
    std::vector<std::string> keywords;
    int priority{0};
    bool enabled{true};
};

struct Classification {
    Category category{Category::Unknown};
    std::string reason;
    bool matched{false};
    bool user_rule{false};
};

struct MoveProposal {
    std::uint64_t id{0};
    fs::path source;
    fs::path destination;
    Category category{Category::Unknown};
    std::string reason;
    std::uintmax_t size_bytes{0};
    bool selected{true};
    bool safe{false};
    std::string status;
};

struct OperationRecord {
    std::int64_t id{0};
    std::string transaction_id;
    fs::path source;
    fs::path destination;
    std::string operation;
    std::string status;
    std::chrono::system_clock::time_point created_at;
};

} // namespace dexorgan
