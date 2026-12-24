#pragma once
#include "dexorgan/history_store.hpp"
#include "dexorgan/rule_engine.hpp"
#include "dexorgan/file_scanner.hpp"
#include <atomic>

namespace dexorgan {

class Organizer {
public:
    explicit Organizer(HistoryStore* history = nullptr);

    [[nodiscard]] std::vector<MoveProposal> preview(const std::vector<FileEntry>& files,
        const fs::path& destination_root, const RuleEngine& rules) const;

    // Executes only proposals that are both selected and validated. Never overwrites.
    [[nodiscard]] std::vector<MoveProposal> execute(std::vector<MoveProposal> proposals,
        const std::atomic_bool* cancel = nullptr) const;

    [[nodiscard]] bool undo(const OperationRecord& operation, std::string& error) const;
    [[nodiscard]] static bool is_protected_path(const fs::path& path);

private:
    HistoryStore* history_;
    [[nodiscard]] static fs::path unique_destination(const fs::path& desired);
    [[nodiscard]] static bool copy_verify_remove(const fs::path& source, const fs::path& destination,
        std::string& error);
};

} // namespace dexorgan
