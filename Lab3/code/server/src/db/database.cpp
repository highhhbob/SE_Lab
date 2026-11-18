#include "ledger/db/database.h"

#include <stdexcept>
#include <utility>

#include <string>

#include "ledger/common/errors.h"

namespace ledger {
namespace {
[[noreturn]] void throw_sqlite(const std::string& context, sqlite3* db) {
  throw AppError("DB_ERROR", context + ": " + (db != nullptr ? sqlite3_errmsg(db) : "unknown"));
}
}  // namespace

Database::Database(const std::string& path) {
  const int rc = sqlite3_open_v2(path.c_str(), &db_,
                                 SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, nullptr);
  if (rc != SQLITE_OK) {
    const std::string message = db_ != nullptr ? sqlite3_errmsg(db_) : "cannot open database";
    sqlite3_close(db_);
    db_ = nullptr;
    throw AppError("DB_ERROR", "open database failed: " + message);
  }
  sqlite3_busy_timeout(db_, 5000);
  exec("PRAGMA foreign_keys = ON;");
}

Database::~Database() {
  if (db_ != nullptr) sqlite3_close(db_);
}

void Database::exec(const std::string& sql) {
  char* error = nullptr;
  const int rc = sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &error);
  if (rc != SQLITE_OK) {
    std::string message = error != nullptr ? error : sqlite3_errmsg(db_);
    sqlite3_free(error);
    throw AppError("DB_ERROR", "sql failed: " + message);
  }
}

Statement::Statement(Database& db, const std::string& sql) {
  const int rc = sqlite3_prepare_v2(db.raw(), sql.c_str(), -1, &stmt_, nullptr);
  if (rc != SQLITE_OK) throw_sqlite("prepare failed", db.raw());
}

Statement::~Statement() {
  if (stmt_ != nullptr) sqlite3_finalize(stmt_);
}

Statement& Statement::bind(int index, std::int64_t value) {
  if (sqlite3_bind_int64(stmt_, index, value) != SQLITE_OK) {
    throw AppError("DB_ERROR", "bind int64 failed");
  }
  return *this;
}

Statement& Statement::bind(int index, const std::string& value) {
  if (sqlite3_bind_text(stmt_, index, value.c_str(), static_cast<int>(value.size()),
                        SQLITE_TRANSIENT) != SQLITE_OK) {
    throw AppError("DB_ERROR", "bind text failed");
  }
  return *this;
}

Statement& Statement::bind(int index, std::string_view value) {
  if (sqlite3_bind_text(stmt_, index, value.data(), static_cast<int>(value.size()),
                        SQLITE_TRANSIENT) != SQLITE_OK) {
    throw AppError("DB_ERROR", "bind text failed");
  }
  return *this;
}

Statement& Statement::bind_null(int index) {
  if (sqlite3_bind_null(stmt_, index) != SQLITE_OK) {
    throw AppError("DB_ERROR", "bind null failed");
  }
  return *this;
}

bool Statement::step() {
  const int rc = sqlite3_step(stmt_);
  if (rc == SQLITE_ROW) return true;
  if (rc == SQLITE_DONE) return false;
  throw AppError("DB_ERROR", std::string("step failed: ") + sqlite3_errstr(rc));
}

void Statement::reset() {
  sqlite3_reset(stmt_);
  sqlite3_clear_bindings(stmt_);
}

std::int64_t Statement::as_int64(int column) const {
  return sqlite3_column_int64(stmt_, column);
}

int Statement::as_int(int column) const { return sqlite3_column_int(stmt_, column); }

std::string Statement::as_text(int column) const {
  const auto* text = sqlite3_column_text(stmt_, column);
  if (text == nullptr) return {};
  return std::string(reinterpret_cast<const char*>(text),
                     static_cast<std::size_t>(sqlite3_column_bytes(stmt_, column)));
}

bool Statement::is_null(int column) const { return sqlite3_column_type(stmt_, column) == SQLITE_NULL; }

Transaction::Transaction(Database& db) : db_(db) { db_.exec("BEGIN IMMEDIATE;"); }

Transaction::~Transaction() {
  if (active_) {
    try {
      db_.exec("ROLLBACK;");
    } catch (...) {
      // 析构函数中不能再抛异常。
    }
  }
}

void Transaction::commit() {
  db_.exec("COMMIT;");
  active_ = false;
}

void Transaction::rollback() {
  db_.exec("ROLLBACK;");
  active_ = false;
}

}  // namespace ledger
