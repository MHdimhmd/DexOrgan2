#include "dexorgan/history_store.hpp"
#include <sqlite3.h>
#include <sstream>

namespace dexorgan {
namespace {
class Statement {
public:
    Statement(sqlite3* db, const char* sql) { if (sqlite3_prepare_v2(db, sql, -1, &stmt_, nullptr) != SQLITE_OK) stmt_ = nullptr; }
    ~Statement() { if (stmt_) sqlite3_finalize(stmt_); }
    sqlite3_stmt* get() const noexcept { return stmt_; }
private:
    sqlite3_stmt* stmt_{nullptr};
};
std::string path_text(const fs::path& path) { return path_to_utf8(path); }
}

HistoryStore::HistoryStore(const fs::path& database_path) {
    std::error_code ec;
    if (!database_path.parent_path().empty()) fs::create_directories(database_path.parent_path(), ec);
    if (sqlite3_open_v2(path_to_utf8(database_path).c_str(), &db_, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX, nullptr) != SQLITE_OK) {
        error_ = db_ ? sqlite3_errmsg(db_) : "Unable to allocate SQLite connection";
        if (db_) { sqlite3_close(db_); db_ = nullptr; }
        return;
    }
    sqlite3_busy_timeout(db_, 3000);
    (void)sqlite3_exec(db_, "PRAGMA journal_mode=WAL; PRAGMA foreign_keys=ON;", nullptr, nullptr, nullptr);
    (void)initialize();
}

HistoryStore::~HistoryStore() { if (db_) sqlite3_close(db_); }
bool HistoryStore::ready() const noexcept { return db_ != nullptr && error_.empty(); }
std::string HistoryStore::last_error() const { std::lock_guard lock(mutex_); return error_; }

bool HistoryStore::initialize() {
    constexpr const char* sql =
        "CREATE TABLE IF NOT EXISTS operations ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, transaction_id TEXT NOT NULL,"
        "source TEXT NOT NULL, destination TEXT NOT NULL, operation TEXT NOT NULL,"
        "status TEXT NOT NULL, details TEXT NOT NULL DEFAULT '', created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP);"
        "CREATE INDEX IF NOT EXISTS idx_operations_created ON operations(id DESC);";
    char* message = nullptr;
    if (sqlite3_exec(db_, sql, nullptr, nullptr, &message) != SQLITE_OK) {
        error_ = message ? message : sqlite3_errmsg(db_);
        sqlite3_free(message);
        return false;
    }
    return true;
}

std::int64_t HistoryStore::begin_operation(const std::string& transaction_id, const fs::path& source,
    const fs::path& destination, const std::string& operation) {
    std::lock_guard lock(mutex_);
    if (!db_) return -1;
    Statement statement(db_, "INSERT INTO operations(transaction_id,source,destination,operation,status) VALUES(?,?,?,?, 'in_progress')");
    if (!statement.get()) { error_ = sqlite3_errmsg(db_); return -1; }
    sqlite3_bind_text(statement.get(), 1, transaction_id.c_str(), -1, SQLITE_TRANSIENT);
    const auto src = path_text(source); const auto dst = path_text(destination);
    sqlite3_bind_text(statement.get(), 2, src.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(statement.get(), 3, dst.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(statement.get(), 4, operation.c_str(), -1, SQLITE_TRANSIENT);
    if (sqlite3_step(statement.get()) != SQLITE_DONE) { error_ = sqlite3_errmsg(db_); return -1; }
    return sqlite3_last_insert_rowid(db_);
}

void HistoryStore::finish_operation(std::int64_t id, const std::string& status, const std::string& details) {
    std::lock_guard lock(mutex_);
    if (!db_ || id < 0) return;
    Statement statement(db_, "UPDATE operations SET status=?, details=? WHERE id=?");
    if (!statement.get()) { error_ = sqlite3_errmsg(db_); return; }
    sqlite3_bind_text(statement.get(), 1, status.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(statement.get(), 2, details.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int64(statement.get(), 3, id);
    if (sqlite3_step(statement.get()) != SQLITE_DONE) error_ = sqlite3_errmsg(db_);
}

std::vector<OperationRecord> HistoryStore::recent_operations(std::size_t limit) const {
    std::lock_guard lock(mutex_);
    std::vector<OperationRecord> result;
    if (!db_) return result;
    Statement statement(db_, "SELECT id,transaction_id,source,destination,operation,status FROM operations ORDER BY id DESC LIMIT ?");
    if (!statement.get()) return result;
    sqlite3_bind_int64(statement.get(), 1, static_cast<sqlite3_int64>(limit));
    while (sqlite3_step(statement.get()) == SQLITE_ROW) {
        OperationRecord record;
        record.id = sqlite3_column_int64(statement.get(), 0);
        const auto text_at = [&](int col) {
            const auto* value = sqlite3_column_text(statement.get(), col);
            return value ? std::string(reinterpret_cast<const char*>(value)) : std::string{};
        };
        record.transaction_id = text_at(1);
        record.source = path_from_utf8(text_at(2));
        record.destination = path_from_utf8(text_at(3));
        record.operation = text_at(4);
        record.status = text_at(5);
        result.push_back(std::move(record));
    }
    return result;
}

void HistoryStore::mark_undone(std::int64_t id) { finish_operation(id, "undone"); }

} // namespace dexorgan
