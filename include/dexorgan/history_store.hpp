#pragma once
#include "dexorgan/types.hpp"
#include <memory>
#include <mutex>

struct sqlite3;

namespace dexorgan {

class HistoryStore {
public:
    explicit HistoryStore(const fs::path& database_path);
    ~HistoryStore();
    HistoryStore(const HistoryStore&) = delete;
    HistoryStore& operator=(const HistoryStore&) = delete;

    [[nodiscard]] bool ready() const noexcept;
    [[nodiscard]] std::string last_error() const;
    [[nodiscard]] std::int64_t begin_operation(const std::string& transaction_id,
        const fs::path& source, const fs::path& destination, const std::string& operation);
    void finish_operation(std::int64_t id, const std::string& status, const std::string& details = {});
    [[nodiscard]] std::vector<OperationRecord> recent_operations(std::size_t limit = 100) const;
    void mark_undone(std::int64_t id);

private:
    sqlite3* db_{nullptr};
    mutable std::mutex mutex_;
    std::string error_;
    bool initialize();
};

} // namespace dexorgan
