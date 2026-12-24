#include "dexorgan/rule_engine.hpp"
#include <algorithm>
#include <cctype>
#include <string_view>

namespace dexorgan {
namespace {
std::string lower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return value;
}

bool contains_any(const std::string& value, const std::vector<std::string>& words) {
    return std::any_of(words.begin(), words.end(), [&](const std::string& word) {
        return !word.empty() && value.find(lower(word)) != std::string::npos;
    });
}
}

std::string to_string(Category category) {
    switch (category) {
    case Category::Media: return "Media";
    case Category::Photos: return "Photos";
    case Category::Videos: return "Videos";
    case Category::Music: return "Music";
    case Category::Documents: return "Documents";
    case Category::Pdf: return "PDF";
    case Category::Text: return "Text";
    case Category::Office: return "Office";
    case Category::Programming: return "Programming";
    case Category::University: return "University";
    case Category::Applications: return "Applications";
    case Category::Archives: return "Archives";
    case Category::Other: return "Other";
    case Category::Unknown: default: return "Unknown";
    }
}

Category category_from_string(const std::string& value) {
    const auto v = lower(value);
    if (v == "media") return Category::Media;
    if (v == "photos") return Category::Photos;
    if (v == "videos") return Category::Videos;
    if (v == "music") return Category::Music;
    if (v == "documents") return Category::Documents;
    if (v == "pdf") return Category::Pdf;
    if (v == "text") return Category::Text;
    if (v == "office") return Category::Office;
    if (v == "programming") return Category::Programming;
    if (v == "university") return Category::University;
    if (v == "applications") return Category::Applications;
    if (v == "archives") return Category::Archives;
    if (v == "other") return Category::Other;
    return Category::Unknown;
}

RuleEngine::RuleEngine() = default;
RuleEngine::RuleEngine(std::vector<Rule> user_rules) { set_user_rules(std::move(user_rules)); }

void RuleEngine::set_user_rules(std::vector<Rule> rules) {
    for (auto& rule : rules) {
        for (auto& extension : rule.extensions) {
            extension = lower(std::move(extension));
            if (!extension.empty() && extension.front() == '.') extension.erase(extension.begin());
        }
        for (auto& keyword : rule.keywords) keyword = lower(std::move(keyword));
    }
    user_rules_ = std::move(rules);
    std::stable_sort(user_rules_.begin(), user_rules_.end(), [](const Rule& a, const Rule& b) {
        return a.priority > b.priority;
    });
}

std::vector<Rule> RuleEngine::default_rules() {
    return {
        {"photo", Category::Photos, {"jpg", "jpeg", "png", "gif", "bmp", "webp", "heic", "tif", "tiff", "svg"}, {}, 90, true},
        {"video", Category::Videos, {"mp4", "mkv", "mov", "avi", "webm", "wmv"}, {}, 90, true},
        {"music", Category::Music, {"mp3", "wav", "flac", "aac", "ogg", "m4a"}, {}, 90, true},
        {"pdf", Category::Pdf, {"pdf"}, {}, 85, true},
        {"office", Category::Office, {"doc", "docx", "xls", "xlsx", "ppt", "pptx", "odt", "ods"}, {}, 85, true},
        {"archives", Category::Archives, {"zip", "rar", "7z", "tar", "gz"}, {}, 85, true},
        {"programming", Category::Programming, {"cpp", "c", "h", "hpp", "py", "js", "ts", "html", "css", "json", "xml", "java", "rs", "go"}, {}, 85, true},
        {"text", Category::Text, {"txt", "md", "rtf", "log"}, {}, 80, true},
        {"shortcuts", Category::Applications, {"lnk", "url"}, {}, 75, true},
        {"university-keywords", Category::University, {}, {"assignment", "lecture", "research", "thesis", "university", "course", "notes"}, 20, true}
    };
}

Classification RuleEngine::classify(const FileEntry& file) const {
    const auto filename = lower(file.filename);
    const auto extension = lower(file.extension);
    for (const auto& rule : user_rules_) {
        if (!rule.enabled) continue;
        const bool extension_match = std::find(rule.extensions.begin(), rule.extensions.end(), extension) != rule.extensions.end();
        const bool keyword_match = contains_any(filename, rule.keywords);
        if (extension_match || keyword_match) {
            return {rule.category, "User rule: " + rule.id, true, true};
        }
    }
    static const std::vector<Rule> defaults = default_rules();
    // Filename keywords are evaluated before extension mappings so names such as
    // "lecture-notes.txt" can be routed to University instead of generic Text.
    for (const auto& rule : defaults) {
        if (!rule.keywords.empty() && contains_any(filename, rule.keywords))
            return {rule.category, "Default keyword rule: " + rule.id, true, false};
    }
    for (const auto& rule : defaults) {
        if (!rule.extensions.empty() && std::find(rule.extensions.begin(), rule.extensions.end(), extension) != rule.extensions.end())
            return {rule.category, "Default extension rule: " + rule.id, true, false};
    }
    return {Category::Unknown, "No matching rule", false, false};
}

} // namespace dexorgan
