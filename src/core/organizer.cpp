#include "dexorgan/organizer.hpp"
#include <algorithm>
#include <chrono>
#include <iomanip>
#include <fstream>
#include <array>
#include <cerrno>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#elif defined(__linux__)
#include <fcntl.h>
#include <sys/syscall.h>
#include <unistd.h>
#endif
#include <sstream>
#include <system_error>

namespace dexorgan {
namespace {
std::string make_transaction_id() {
    const auto now = std::chrono::system_clock::now().time_since_epoch().count();
    std::ostringstream stream;
    stream << std::hex << now;
    return stream.str();
}

bool is_regular_non_symlink(const fs::path& path) {
    std::error_code ec;
    const auto status = fs::symlink_status(path, ec);
    return !ec && fs::is_regular_file(status) && !fs::is_symlink(status);
}

bool rename_no_replace(const fs::path& source, const fs::path& destination, std::error_code& ec) {
#ifdef _WIN32
    if (MoveFileW(source.c_str(), destination.c_str())) { ec.clear(); return true; }
    ec = std::error_code(static_cast<int>(GetLastError()), std::system_category());
    return false;
#elif defined(__linux__) && defined(SYS_renameat2)
    if (::syscall(SYS_renameat2, AT_FDCWD, source.c_str(), AT_FDCWD, destination.c_str(), RENAME_NOREPLACE) == 0) {
        ec.clear(); return true;
    }
    ec = std::error_code(errno, std::generic_category());
    return false;
#else
    if (fs::exists(destination, ec)) {
        if (!ec) ec = std::make_error_code(std::errc::file_exists);
        return false;
    }
    fs::rename(source, destination, ec);
    return !ec;
#endif
}

bool files_equal(const fs::path& left, const fs::path& right) {
    std::ifstream a(left, std::ios::binary);
    std::ifstream b(right, std::ios::binary);
    if (!a || !b) return false;
    std::array<char, 64 * 1024> first{};
    std::array<char, 64 * 1024> second{};
    while (true) {
        a.read(first.data(), static_cast<std::streamsize>(first.size()));
        b.read(second.data(), static_cast<std::streamsize>(second.size()));
        const auto count_a = a.gcount();
        const auto count_b = b.gcount();
        if (count_a != count_b) return false;
        if (!std::equal(first.begin(), first.begin() + count_a, second.begin())) return false;
        if (a.eof() || b.eof()) return a.eof() && b.eof();
        if (!a || !b) return false;
    }
}

std::string filename_lower(const fs::path& path) {
    auto name = path_to_utf8(path.filename());
    std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return name;
}
}

Organizer::Organizer(HistoryStore* history) : history_(history) {}

std::vector<MoveProposal> Organizer::preview(const std::vector<FileEntry>& files,
    const fs::path& destination_root, const RuleEngine& rules) const {
    std::vector<MoveProposal> proposals;
    proposals.reserve(files.size());
    std::uint64_t id = 1;
    for (const auto& file : files) {
        const auto classification = rules.classify(file);
        MoveProposal proposal;
        proposal.id = id++;
        proposal.source = file.path;
        proposal.category = classification.category;
        proposal.reason = classification.reason;
        proposal.size_bytes = file.size_bytes;
        if (!classification.matched || classification.category == Category::Unknown) {
            proposal.status = "Unclassified — left in place";
            proposal.safe = false;
            proposal.selected = false;
            proposals.push_back(std::move(proposal));
            continue;
        }
        proposal.destination = destination_root / to_string(classification.category) / file.path.filename();
        if (is_protected_path(file.path) || file.is_symlink) {
            proposal.status = "Protected item — excluded";
            proposal.safe = false;
            proposal.selected = false;
        } else if (!is_regular_non_symlink(file.path)) {
            proposal.status = "Source is not a regular file";
            proposal.safe = false;
            proposal.selected = false;
        } else {
            std::error_code destination_error;
            const bool destination_exists = fs::exists(proposal.destination, destination_error);
            if (destination_error) {
                proposal.status = "Destination cannot be validated: " + destination_error.message();
                proposal.safe = false;
                proposal.selected = false;
            } else if (destination_exists) {
                proposal.destination = unique_destination(proposal.destination);
                proposal.status = "Ready — conflict-safe name proposed";
                proposal.safe = true;
            } else {
                proposal.status = "Ready";
                proposal.safe = true;
            }
        }
        proposals.push_back(std::move(proposal));
    }
    return proposals;
}

std::vector<MoveProposal> Organizer::execute(std::vector<MoveProposal> proposals, const std::atomic_bool* cancel) const {
    for (auto& proposal : proposals) {
        if (cancel && cancel->load()) {
            if (proposal.status == "Ready" || proposal.status.starts_with("Ready")) proposal.status = "Cancelled";
            continue;
        }
        if (!proposal.selected || !proposal.safe) continue;
        if (is_protected_path(proposal.source) || !is_regular_non_symlink(proposal.source)) {
            proposal.status = "Skipped — source changed or is protected";
            proposal.safe = false;
            continue;
        }

        std::error_code ec;
        fs::create_directories(proposal.destination.parent_path(), ec);
        if (ec) { proposal.status = "Failed — cannot create destination: " + ec.message(); continue; }
        const bool destination_exists = fs::exists(proposal.destination, ec);
        if (ec) { proposal.status = "Failed — cannot validate destination: " + ec.message(); continue; }
        if (destination_exists) proposal.destination = unique_destination(proposal.destination);

        const auto transaction = make_transaction_id();
        const auto history_id = history_ ? history_->begin_operation(transaction, proposal.source, proposal.destination, "move") : -1;
        if (history_ && history_id < 0) {
            proposal.status = "Failed — operation was not started because history could not be recorded";
            continue;
        }
        // rename is atomic on the same volume and does not replace an existing target on Windows.
        (void)rename_no_replace(proposal.source, proposal.destination, ec);
        if (!ec) {
            proposal.status = "Moved";
            proposal.selected = false;
            proposal.safe = false;
            if (history_) history_->finish_operation(history_id, "completed");
            continue;
        }

        // Cross-volume fallback: copy to a temporary file, verify, publish, then remove source.
        ec.clear();
        std::string transfer_error;
        if (copy_verify_remove(proposal.source, proposal.destination, transfer_error)) {
            proposal.status = "Moved (verified copy)";
            proposal.selected = false;
            proposal.safe = false;
            if (history_) history_->finish_operation(history_id, "completed", "Cross-volume verified transfer");
        } else {
            proposal.status = "Failed — " + transfer_error;
            if (history_) history_->finish_operation(history_id, "failed", transfer_error);
        }
    }
    return proposals;
}

bool Organizer::undo(const OperationRecord& operation, std::string& error) const {
    if (operation.operation != "move" || operation.status != "completed") {
        error = "This history item is not a completed move operation.";
        return false;
    }
    if (!is_regular_non_symlink(operation.destination)) {
        error = "The moved file is no longer available at its recorded destination.";
        return false;
    }
    std::error_code exists_error;
    if (fs::exists(operation.source, exists_error)) {
        error = "The original path is occupied. Undo will not overwrite the existing item.";
        return false;
    }
    if (exists_error) {
        error = "The original path cannot be checked: " + exists_error.message();
        return false;
    }
    std::error_code ec;
    fs::create_directories(operation.source.parent_path(), ec);
    if (ec) { error = "Cannot recreate the original directory: " + ec.message(); return false; }
    (void)rename_no_replace(operation.destination, operation.source, ec);
    if (!ec) {
        if (history_) history_->mark_undone(operation.id);
        return true;
    }
    if (!copy_verify_remove(operation.destination, operation.source, error)) return false;
    if (history_) history_->mark_undone(operation.id);
    return true;
}

bool Organizer::is_protected_path(const fs::path& path) {
    const auto name = filename_lower(path);
    if (name == "desktop.ini" || name == "thumbs.db" || name == "ehthumbs.db" || name == "ntuser.dat") return true;
    if (name == "$recycle.bin" || name == "recycler" || name == "system volume information") return true;
    return false;
}

fs::path Organizer::unique_destination(const fs::path& desired) {
    std::error_code check_error;
    if (!fs::exists(desired, check_error) && !check_error) return desired;
    const auto parent = desired.parent_path();
    const auto stem = desired.stem();
    const auto extension = desired.extension();
    for (unsigned index = 1; index < 100000; ++index) {
        fs::path candidate_name = stem;
        candidate_name += fs::path(" (" + std::to_string(index) + ")");
        candidate_name += extension;
        const auto candidate = parent / candidate_name;
        check_error.clear();
        if (!fs::exists(candidate, check_error) && !check_error) return candidate;
    }
    fs::path fallback_name = stem;
    fallback_name += fs::path(" - " + make_transaction_id());
    fallback_name += extension;
    return parent / fallback_name;
}

bool Organizer::copy_verify_remove(const fs::path& source, const fs::path& destination, std::string& error) {
    std::error_code exists_error;
    if (fs::exists(destination, exists_error)) { error = "Destination already exists; overwrite prevented."; return false; }
    if (exists_error) { error = "Cannot validate destination: " + exists_error.message(); return false; }
    auto temporary_name = destination.filename();
    temporary_name += fs::path(".dexorgan-partial");
    const auto temporary = destination.parent_path() / temporary_name;
    exists_error.clear();
    if (fs::exists(temporary, exists_error)) { error = "A previous partial transfer exists; manual review is required."; return false; }
    if (exists_error) { error = "Cannot validate temporary path: " + exists_error.message(); return false; }
    std::error_code ec;
    fs::copy_file(source, temporary, fs::copy_options::none, ec);
    if (ec) { error = "Copy failed: " + ec.message(); return false; }
    const auto source_size = fs::file_size(source, ec);
    if (ec) { fs::remove(temporary); error = "Cannot read source size: " + ec.message(); return false; }
    const auto copy_size = fs::file_size(temporary, ec);
    if (ec || copy_size != source_size || !files_equal(source, temporary)) {
        std::error_code cleanup_error;
        fs::remove(temporary, cleanup_error);
        error = "Copied file verification failed; original was preserved.";
        return false;
    }
    (void)rename_no_replace(temporary, destination, ec);
    if (ec) {
        std::error_code cleanup_error;
        fs::remove(temporary, cleanup_error);
        error = "Cannot publish verified copy: " + ec.message();
        return false;
    }
    fs::remove(source, ec);
    if (ec) {
        error = "Copy is safe at destination, but source removal failed: " + ec.message();
        return false;
    }
    return true;
}

} // namespace dexorgan
