#include "ledger/repo/repository.h"

#include <algorithm>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace ledger {
namespace {

std::optional<std::int64_t> optional_int(const Statement& stmt, int column) {
  if (stmt.is_null(column)) return std::nullopt;
  return stmt.as_int64(column);
}

Entry read_entry(Statement& stmt, int base = 0) {
  Entry entry;
  entry.id = stmt.as_int64(base + 0);
  entry.ledger_id = stmt.as_int64(base + 1);
  entry.type = entry_type_from_string(stmt.as_text(base + 2));
  entry.category_id = stmt.as_int64(base + 3);
  entry.amount = Money::from_cents(stmt.as_int64(base + 4));
  entry.business_date = stmt.as_text(base + 5);
  entry.payer_id = stmt.as_int64(base + 6);
  entry.submitter_id = stmt.as_int64(base + 7);
  entry.split_mode = split_mode_from_string(stmt.as_text(base + 8));
  entry.status = entry_status_from_string(stmt.as_text(base + 9));
  entry.request_key = stmt.as_text(base + 10);
  entry.version = stmt.as_int(base + 11);
  entry.note = stmt.as_text(base + 12);
  entry.reviewer_id = optional_int(stmt, base + 13);
  entry.reviewed_at = optional_int(stmt, base + 14);
  entry.reject_reason = stmt.as_text(base + 15);
  entry.void_reason = stmt.as_text(base + 16);
  entry.voided_by = optional_int(stmt, base + 17);
  entry.voided_at = optional_int(stmt, base + 18);
  entry.original_entry_id = optional_int(stmt, base + 19);
  entry.correction_id = optional_int(stmt, base + 20);
  entry.created_at = stmt.as_int64(base + 21);
  entry.updated_at = stmt.as_int64(base + 22);
  return entry;
}

struct QueryParam {
  bool is_text;
  std::int64_t number;
  std::string text;
};
QueryParam num_param(std::int64_t value) { return {false, value, {}}; }
QueryParam text_param(std::string value) { return {true, 0, std::move(value)}; }

void bind_params(Statement& stmt, const std::vector<QueryParam>& params, int start) {
  int index = start;
  for (const auto& param : params) {
    if (param.is_text) {
      stmt.bind(index, param.text);
    } else {
      stmt.bind(index, param.number);
    }
    ++index;
  }
}

constexpr const char* kEntrySelect =
    "SELECT e.id, e.ledger_id, e.type, e.category_id, e.amount_cents, e.business_date, "
    "e.payer_id, e.submitter_id, e.split_mode, e.status, e.request_key, e.version, e.note, "
    "e.reviewer_id, e.reviewed_at, e.reject_reason, e.void_reason, e.voided_by, e.voided_at, "
    "e.original_entry_id, e.correction_id, e.created_at, e.updated_at, c.name, pu.username, "
    "su.username, COALESCE(ru.username, ''), "
    "COALESCE((SELECT SUM(s.amount_cents) FROM entry_shares s WHERE s.entry_id = e.id), 0) ";
constexpr const char* kEntryFrom =
    "FROM entries e JOIN categories c ON c.id = e.category_id "
    "JOIN memberships pm ON pm.id = e.payer_id JOIN users pu ON pu.id = pm.user_id "
    "JOIN memberships sm ON sm.id = e.submitter_id JOIN users su ON su.id = sm.user_id "
    "LEFT JOIN memberships rm ON rm.id = e.reviewer_id LEFT JOIN users ru ON ru.id = rm.user_id ";

}  // namespace

std::int64_t Repository::insert_entry(const Entry& entry) {
  Statement stmt(db_,
                 "INSERT INTO entries(ledger_id, type, category_id, amount_cents, business_date, "
                 "payer_id, submitter_id, split_mode, status, request_key, version, note, "
                 "reviewer_id, reviewed_at, reject_reason, void_reason, voided_by, voided_at, "
                 "original_entry_id, correction_id, created_at, updated_at) "
                 "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)");
  stmt.bind(1, entry.ledger_id).bind(2, to_string(entry.type)).bind(3, entry.category_id)
      .bind(4, entry.amount.cents()).bind(5, entry.business_date).bind(6, entry.payer_id)
      .bind(7, entry.submitter_id).bind(8, to_string(entry.split_mode))
      .bind(9, to_string(entry.status)).bind(10, entry.request_key).bind(11, entry.version)
      .bind(12, entry.note);
  if (entry.reviewer_id) {
    stmt.bind(13, *entry.reviewer_id);
  } else {
    stmt.bind_null(13);
  }
  if (entry.reviewed_at) {
    stmt.bind(14, *entry.reviewed_at);
  } else {
    stmt.bind_null(14);
  }
  stmt.bind(15, entry.reject_reason).bind(16, entry.void_reason);
  if (entry.voided_by) {
    stmt.bind(17, *entry.voided_by);
  } else {
    stmt.bind_null(17);
  }
  if (entry.voided_at) {
    stmt.bind(18, *entry.voided_at);
  } else {
    stmt.bind_null(18);
  }
  if (entry.original_entry_id) {
    stmt.bind(19, *entry.original_entry_id);
  } else {
    stmt.bind_null(19);
  }
  if (entry.correction_id) {
    stmt.bind(20, *entry.correction_id);
  } else {
    stmt.bind_null(20);
  }
  stmt.bind(21, entry.created_at).bind(22, entry.updated_at);
  stmt.step();
  return db_.last_insert_id();
}

void Repository::insert_entry_share(std::int64_t entry_id, std::int64_t membership_id,
                                    std::int64_t amount_cents) {
  Statement stmt(db_, "INSERT INTO entry_shares(entry_id, membership_id, amount_cents) "
                      "VALUES (?, ?, ?)");
  stmt.bind(1, entry_id).bind(2, membership_id).bind(3, amount_cents);
  stmt.step();
}

std::optional<Entry> Repository::find_entry(std::int64_t entry_id) {
  Statement stmt(db_, "SELECT id, ledger_id, type, category_id, amount_cents, business_date, "
                      "payer_id, submitter_id, split_mode, status, request_key, version, note, "
                      "reviewer_id, reviewed_at, reject_reason, void_reason, voided_by, "
                      "voided_at, original_entry_id, correction_id, created_at, updated_at "
                      "FROM entries WHERE id = ?");
  stmt.bind(1, entry_id);
  if (!stmt.step()) return std::nullopt;
  return read_entry(stmt);
}

std::vector<EntryShare> Repository::list_entry_shares(std::int64_t entry_id) {
  Statement stmt(db_, "SELECT id, entry_id, membership_id, amount_cents FROM entry_shares "
                      "WHERE entry_id = ? ORDER BY id");
  stmt.bind(1, entry_id);
  std::vector<EntryShare> result;
  while (stmt.step()) {
    EntryShare share;
    share.id = stmt.as_int64(0);
    share.entry_id = stmt.as_int64(1);
    share.membership_id = stmt.as_int64(2);
    share.amount = Money::from_cents(stmt.as_int64(3));
    result.push_back(share);
  }
  return result;
}

std::vector<EntryRow> Repository::query_entries(const EntryFilter& filter, int* total) {
  std::string where = " WHERE e.ledger_id = ?";
  std::vector<QueryParam> params{num_param(filter.ledger_id)};
  if (filter.type) {
    where += " AND e.type = ?";
    params.push_back(text_param(to_string(*filter.type)));
  }
  if (filter.category_id) {
    where += " AND e.category_id = ?";
    params.push_back(num_param(*filter.category_id));
  }
  if (filter.member_id) {
    where += " AND (pm.user_id = ? OR EXISTS (SELECT 1 FROM entry_shares s2 "
             "JOIN memberships m2 ON m2.id = s2.membership_id "
             "WHERE s2.entry_id = e.id AND m2.user_id = ?))";
    params.push_back(num_param(*filter.member_id));
    params.push_back(num_param(*filter.member_id));
  }
  if (filter.date_from) {
    where += " AND e.business_date >= ?";
    params.push_back(text_param(*filter.date_from));
  }
  if (filter.date_to) {
    where += " AND e.business_date <= ?";
    params.push_back(text_param(*filter.date_to));
  }
  if (filter.min_cents) {
    where += " AND e.amount_cents >= ?";
    params.push_back(num_param(*filter.min_cents));
  }
  if (filter.max_cents) {
    where += " AND e.amount_cents <= ?";
    params.push_back(num_param(*filter.max_cents));
  }
  if (filter.status) {
    where += " AND e.status = ?";
    params.push_back(text_param(to_string(*filter.status)));
  }

  {
    Statement count_stmt(db_, std::string("SELECT COUNT(*) ") + kEntryFrom + where);
    bind_params(count_stmt, params, 1);
    count_stmt.step();
    if (total != nullptr) *total = count_stmt.as_int(0);
  }

  const int page = std::max(1, filter.page);
  const int page_size = std::clamp(filter.page_size, 1, 100);
  Statement stmt(db_, std::string(kEntrySelect) + kEntryFrom + where +
                           " ORDER BY e.business_date DESC, e.created_at DESC, e.id DESC "
                           "LIMIT ? OFFSET ?");
  bind_params(stmt, params, 1);
  stmt.bind(static_cast<int>(params.size()) + 1, page_size);
  stmt.bind(static_cast<int>(params.size()) + 2,
            static_cast<std::int64_t>((page - 1) * page_size));
  std::vector<EntryRow> rows;
  while (stmt.step()) {
    EntryRow row;
    row.entry = read_entry(stmt);
    row.category_name = stmt.as_text(23);
    row.payer_name = stmt.as_text(24);
    row.submitter_name = stmt.as_text(25);
    row.reviewer_name = stmt.as_text(26);
    row.share_total_cents = stmt.as_int64(27);
    rows.push_back(row);
  }
  return rows;
}

std::vector<EntryRow> Repository::query_entries_for_review(std::int64_t ledger_id, int* total,
                                                           int page, int page_size) {
  EntryFilter filter;
  filter.ledger_id = ledger_id;
  filter.status = EntryStatus::PENDING;
  filter.page = page;
  filter.page_size = page_size;
  return query_entries(filter, total);
}

bool Repository::update_entry_content(std::int64_t entry_id, const Entry& content,
                                      std::int64_t now, int expected_version) {
  Statement stmt(db_,
                 "UPDATE entries SET category_id = ?, amount_cents = ?, business_date = ?, "
                 "payer_id = ?, split_mode = ?, note = ?, "
                 "status = CASE WHEN status = 'REJECTED' THEN 'PENDING' ELSE status END, "
                 "version = version + 1, updated_at = ? "
                 "WHERE id = ? AND version = ? AND status IN ('PENDING', 'REJECTED')");
  stmt.bind(1, content.category_id).bind(2, content.amount.cents()).bind(3, content.business_date)
      .bind(4, content.payer_id).bind(5, to_string(content.split_mode)).bind(6, content.note)
      .bind(7, now).bind(8, entry_id).bind(9, expected_version);
  stmt.step();
  return db_.changes() == 1;
}

bool Repository::approve_entry(std::int64_t entry_id, int expected_version,
                               std::int64_t reviewer_id, std::int64_t now) {
  Statement stmt(db_, "UPDATE entries SET status = 'APPROVED', reviewer_id = ?, reviewed_at = ?, "
                      "version = version + 1, updated_at = ? "
                      "WHERE id = ? AND status = 'PENDING' AND version = ?");
  stmt.bind(1, reviewer_id).bind(2, now).bind(3, now).bind(4, entry_id).bind(5, expected_version);
  stmt.step();
  return db_.changes() == 1;
}

bool Repository::reject_entry(std::int64_t entry_id, int expected_version,
                              std::int64_t reviewer_id, std::int64_t now,
                              const std::string& reason) {
  Statement stmt(db_, "UPDATE entries SET status = 'REJECTED', reviewer_id = ?, reviewed_at = ?, "
                      "reject_reason = ?, version = version + 1, updated_at = ? "
                      "WHERE id = ? AND status = 'PENDING' AND version = ?");
  stmt.bind(1, reviewer_id).bind(2, now).bind(3, reason).bind(4, now).bind(5, entry_id)
      .bind(6, expected_version);
  stmt.step();
  return db_.changes() == 1;
}

bool Repository::withdraw_entry(std::int64_t entry_id, int expected_version, std::int64_t now) {
  Statement stmt(db_, "UPDATE entries SET status = 'WITHDRAWN', version = version + 1, "
                      "updated_at = ? WHERE id = ? AND status = 'PENDING' AND version = ?");
  stmt.bind(1, now).bind(2, entry_id).bind(3, expected_version);
  stmt.step();
  return db_.changes() == 1;
}

bool Repository::void_entry(std::int64_t entry_id, int expected_version,
                            std::int64_t reviewer_id, std::int64_t now,
                            const std::string& reason) {
  Statement stmt(db_, "UPDATE entries SET status = 'VOIDED', voided_by = ?, voided_at = ?, "
                      "void_reason = ?, version = version + 1, updated_at = ? "
                      "WHERE id = ? AND status = 'APPROVED' AND version = ?");
  stmt.bind(1, reviewer_id).bind(2, now).bind(3, reason).bind(4, now).bind(5, entry_id)
      .bind(6, expected_version);
  stmt.step();
  return db_.changes() == 1;
}

bool Repository::mark_entry_corrected(std::int64_t entry_id, int expected_version,
                                      std::int64_t correction_id, std::int64_t now) {
  Statement stmt(db_, "UPDATE entries SET status = 'CORRECTED', correction_id = ?, "
                      "version = version + 1, updated_at = ? "
                      "WHERE id = ? AND status = 'APPROVED' AND version = ?");
  stmt.bind(1, correction_id).bind(2, now).bind(3, entry_id).bind(4, expected_version);
  stmt.step();
  return db_.changes() == 1;
}

bool Repository::reopen_rejected_entry(std::int64_t entry_id, int expected_version,
                                       std::int64_t now) {
  Statement stmt(db_, "UPDATE entries SET status = 'PENDING', version = version + 1, "
                      "updated_at = ? WHERE id = ? AND status = 'REJECTED' AND version = ?");
  stmt.bind(1, now).bind(2, entry_id).bind(3, expected_version);
  stmt.step();
  return db_.changes() == 1;
}

std::optional<std::int64_t> Repository::find_entry_id_by_request(std::int64_t ledger_id,
                                                                 const std::string& request_key) {
  Statement stmt(db_, "SELECT id FROM entries WHERE ledger_id = ? AND request_key = ?");
  stmt.bind(1, ledger_id).bind(2, request_key);
  if (!stmt.step()) return std::nullopt;
  return stmt.as_int64(0);
}

void Repository::insert_idempotency(std::int64_t ledger_id, const std::string& request_key,
                                    std::int64_t entry_id, std::int64_t now) {
  Statement stmt(db_, "INSERT OR IGNORE INTO idempotency_keys(ledger_id, request_key, entry_id, "
                      "created_at) VALUES (?, ?, ?, ?)");
  stmt.bind(1, ledger_id).bind(2, request_key).bind(3, entry_id).bind(4, now);
  stmt.step();
}

std::int64_t Repository::insert_correction(std::int64_t original_entry_id,
                                           const std::string& reason,
                                           std::int64_t requested_by, std::int64_t now,
                                           const std::string& payload) {
  Statement stmt(db_, "INSERT INTO corrections(original_entry_id, reason, status, requested_by, "
                      "requested_at, payload) VALUES (?, ?, 'PENDING', ?, ?, ?)");
  stmt.bind(1, original_entry_id).bind(2, reason).bind(3, requested_by).bind(4, now)
      .bind(5, payload);
  stmt.step();
  return db_.last_insert_id();
}

std::optional<Correction> Repository::find_correction_by_id(std::int64_t correction_id) {
  Statement stmt(db_, "SELECT id, original_entry_id, replacement_entry_id, reason, status, "
                      "requested_by, requested_at, reviewed_by, reviewed_at, payload, "
                      "reject_reason FROM corrections WHERE id = ?");
  stmt.bind(1, correction_id);
  if (!stmt.step()) return std::nullopt;
  Correction correction;
  correction.id = stmt.as_int64(0);
  correction.original_entry_id = stmt.as_int64(1);
  correction.replacement_entry_id = optional_int(stmt, 2);
  correction.reason = stmt.as_text(3);
  correction.status = correction_status_from_string(stmt.as_text(4));
  correction.requested_by = stmt.as_int64(5);
  correction.requested_at = stmt.as_int64(6);
  correction.reviewed_by = optional_int(stmt, 7);
  correction.reviewed_at = optional_int(stmt, 8);
  correction.payload = stmt.as_text(9);
  correction.reject_reason = stmt.as_text(10);
  return correction;
}

std::vector<Correction> Repository::list_corrections(std::int64_t ledger_id, bool pending_only) {
  std::string sql = "SELECT c.id, c.original_entry_id, c.replacement_entry_id, c.reason, "
                    "c.status, c.requested_by, c.requested_at, c.reviewed_by, c.reviewed_at, "
                    "c.payload, c.reject_reason FROM corrections c JOIN entries e "
                    "ON e.id = c.original_entry_id WHERE e.ledger_id = ?";
  if (pending_only) sql += " AND c.status = 'PENDING'";
  sql += " ORDER BY c.requested_at DESC";
  Statement stmt(db_, sql);
  stmt.bind(1, ledger_id);
  std::vector<Correction> result;
  while (stmt.step()) {
    Correction correction;
    correction.id = stmt.as_int64(0);
    correction.original_entry_id = stmt.as_int64(1);
    correction.replacement_entry_id = optional_int(stmt, 2);
    correction.reason = stmt.as_text(3);
    correction.status = correction_status_from_string(stmt.as_text(4));
    correction.requested_by = stmt.as_int64(5);
    correction.requested_at = stmt.as_int64(6);
    correction.reviewed_by = optional_int(stmt, 7);
    correction.reviewed_at = optional_int(stmt, 8);
    correction.payload = stmt.as_text(9);
    correction.reject_reason = stmt.as_text(10);
    result.push_back(correction);
  }
  return result;
}

std::optional<Correction> Repository::find_pending_correction(std::int64_t original_entry_id) {
  Statement stmt(db_, "SELECT id, original_entry_id, replacement_entry_id, reason, status, "
                      "requested_by, requested_at, reviewed_by, reviewed_at FROM corrections "
                      "WHERE original_entry_id = ? AND status = 'PENDING'");
  stmt.bind(1, original_entry_id);
  if (!stmt.step()) return std::nullopt;
  Correction correction;
  correction.id = stmt.as_int64(0);
  correction.original_entry_id = stmt.as_int64(1);
  correction.replacement_entry_id = optional_int(stmt, 2);
  correction.reason = stmt.as_text(3);
  correction.status = correction_status_from_string(stmt.as_text(4));
  correction.requested_by = stmt.as_int64(5);
  correction.requested_at = stmt.as_int64(6);
  correction.reviewed_by = optional_int(stmt, 7);
  correction.reviewed_at = optional_int(stmt, 8);
  return correction;
}

std::optional<Correction> Repository::find_correction_by_replacement(
    std::int64_t replacement_entry_id) {
  Statement stmt(db_, "SELECT id, original_entry_id, replacement_entry_id, reason, status, "
                      "requested_by, requested_at, reviewed_by, reviewed_at FROM corrections "
                      "WHERE replacement_entry_id = ?");
  stmt.bind(1, replacement_entry_id);
  if (!stmt.step()) return std::nullopt;
  Correction correction;
  correction.id = stmt.as_int64(0);
  correction.original_entry_id = stmt.as_int64(1);
  correction.replacement_entry_id = optional_int(stmt, 2);
  correction.reason = stmt.as_text(3);
  correction.status = correction_status_from_string(stmt.as_text(4));
  correction.requested_by = stmt.as_int64(5);
  correction.requested_at = stmt.as_int64(6);
  correction.reviewed_by = optional_int(stmt, 7);
  correction.reviewed_at = optional_int(stmt, 8);
  return correction;
}

void Repository::approve_correction(std::int64_t correction_id,
                                    std::int64_t replacement_entry_id,
                                    std::int64_t reviewed_by, std::int64_t now) {
  Statement stmt(db_, "UPDATE corrections SET status = 'APPROVED', replacement_entry_id = ?, "
                      "reviewed_by = ?, reviewed_at = ? WHERE id = ? AND status = 'PENDING'");
  stmt.bind(1, replacement_entry_id).bind(2, reviewed_by).bind(3, now).bind(4, correction_id);
  stmt.step();
}

void Repository::reject_correction(std::int64_t correction_id, std::int64_t reviewed_by,
                                   std::int64_t now) {
  Statement stmt(db_, "UPDATE corrections SET status = 'REJECTED', reviewed_by = ?, "
                      "reviewed_at = ? WHERE id = ? AND status = 'PENDING'");
  stmt.bind(1, reviewed_by).bind(2, now).bind(3, correction_id);
  stmt.step();
}

void Repository::upsert_budget(std::int64_t ledger_id, const std::string& month,
                               std::int64_t category_id, std::int64_t amount_cents,
                               std::int64_t created_by, std::int64_t now) {
  Statement stmt(db_, "INSERT INTO budgets(ledger_id, month, category_id, amount_cents, "
                      "created_by, created_at) VALUES (?, ?, ?, ?, ?, ?) "
                      "ON CONFLICT(ledger_id, month, category_id) DO UPDATE SET "
                      "amount_cents = excluded.amount_cents, created_by = excluded.created_by, "
                      "created_at = excluded.created_at");
  stmt.bind(1, ledger_id).bind(2, month).bind(3, category_id).bind(4, amount_cents)
      .bind(5, created_by).bind(6, now);
  stmt.step();
}

std::vector<Budget> Repository::list_budgets(std::int64_t ledger_id,
                                             const std::string& month) {
  Statement stmt(db_, "SELECT id, ledger_id, month, category_id, amount_cents, created_by, "
                      "created_at FROM budgets WHERE ledger_id = ? AND month = ? "
                      "ORDER BY category_id");
  stmt.bind(1, ledger_id).bind(2, month);
  std::vector<Budget> result;
  while (stmt.step()) {
    Budget budget;
    budget.id = stmt.as_int64(0);
    budget.ledger_id = stmt.as_int64(1);
    budget.month = stmt.as_text(2);
    budget.category_id = stmt.as_int64(3);
    budget.amount = Money::from_cents(stmt.as_int64(4));
    budget.created_by = stmt.as_int64(5);
    budget.created_at = stmt.as_int64(6);
    result.push_back(budget);
  }
  return result;
}

std::int64_t Repository::insert_settlement(std::int64_t ledger_id, const std::string& start,
                                           const std::string& end, std::int64_t created_by,
                                           std::int64_t now) {
  Statement stmt(db_, "INSERT INTO settlements(ledger_id, period_start, period_end, status, "
                      "created_by, created_at) VALUES (?, ?, ?, 'CONFIRMED', ?, ?)");
  stmt.bind(1, ledger_id).bind(2, start).bind(3, end).bind(4, created_by).bind(5, now);
  stmt.step();
  return db_.last_insert_id();
}

void Repository::insert_settlement_line(std::int64_t settlement_id, std::int64_t membership_id,
                                        std::int64_t paid_cents, std::int64_t share_cents,
                                        LineKind kind, std::optional<std::int64_t> ref_entry_id) {
  Statement stmt(db_, "INSERT INTO settlement_lines(settlement_id, membership_id, paid_cents, "
                      "share_cents, net_cents, kind, ref_entry_id) VALUES (?, ?, ?, ?, ?, ?, ?)");
  stmt.bind(1, settlement_id).bind(2, membership_id).bind(3, paid_cents).bind(4, share_cents)
      .bind(5, paid_cents - share_cents).bind(6, to_string(kind));
  if (ref_entry_id) {
    stmt.bind(7, *ref_entry_id);
  } else {
    stmt.bind_null(7);
  }
  stmt.step();
}

std::vector<Settlement> Repository::list_settlements(std::int64_t ledger_id) {
  Statement stmt(db_, "SELECT id, ledger_id, period_start, period_end, status, created_by, "
                      "created_at FROM settlements WHERE ledger_id = ? "
                      "ORDER BY period_end DESC, id DESC");
  stmt.bind(1, ledger_id);
  std::vector<Settlement> result;
  while (stmt.step()) {
    Settlement settlement;
    settlement.id = stmt.as_int64(0);
    settlement.ledger_id = stmt.as_int64(1);
    settlement.period_start = stmt.as_text(2);
    settlement.period_end = stmt.as_text(3);
    settlement.status = stmt.as_text(4);
    settlement.created_by = stmt.as_int64(5);
    settlement.created_at = stmt.as_int64(6);
    result.push_back(settlement);
  }
  return result;
}

std::optional<Settlement> Repository::find_settlement(std::int64_t settlement_id) {
  Statement stmt(db_, "SELECT id, ledger_id, period_start, period_end, status, created_by, "
                      "created_at FROM settlements WHERE id = ?");
  stmt.bind(1, settlement_id);
  if (!stmt.step()) return std::nullopt;
  Settlement settlement;
  settlement.id = stmt.as_int64(0);
  settlement.ledger_id = stmt.as_int64(1);
  settlement.period_start = stmt.as_text(2);
  settlement.period_end = stmt.as_text(3);
  settlement.status = stmt.as_text(4);
  settlement.created_by = stmt.as_int64(5);
  settlement.created_at = stmt.as_int64(6);
  return settlement;
}

std::vector<SettlementLine> Repository::list_settlement_lines(std::int64_t settlement_id) {
  Statement stmt(db_, "SELECT id, settlement_id, membership_id, paid_cents, share_cents, "
                      "net_cents, kind, ref_entry_id FROM settlement_lines "
                      "WHERE settlement_id = ? ORDER BY membership_id, kind, id");
  stmt.bind(1, settlement_id);
  std::vector<SettlementLine> result;
  while (stmt.step()) {
    SettlementLine line;
    line.id = stmt.as_int64(0);
    line.settlement_id = stmt.as_int64(1);
    line.membership_id = stmt.as_int64(2);
    line.paid = Money::from_cents(stmt.as_int64(3));
    line.share = Money::from_cents(stmt.as_int64(4));
    line.net = Money::from_cents(stmt.as_int64(5));
    line.kind = stmt.as_text(6) == "ADJUSTMENT" ? LineKind::ADJUSTMENT : LineKind::NORMAL;
    line.ref_entry_id = optional_int(stmt, 7);
    result.push_back(line);
  }
  return result;
}

std::optional<Settlement> Repository::latest_settlement_before(std::int64_t ledger_id,
                                                               const std::string& date) {
  Statement stmt(db_, "SELECT id, ledger_id, period_start, period_end, status, created_by, "
                      "created_at FROM settlements WHERE ledger_id = ? AND period_end < ? "
                      "ORDER BY period_end DESC, id DESC LIMIT 1");
  stmt.bind(1, ledger_id).bind(2, date);
  if (!stmt.step()) return std::nullopt;
  Settlement settlement;
  settlement.id = stmt.as_int64(0);
  settlement.ledger_id = stmt.as_int64(1);
  settlement.period_start = stmt.as_text(2);
  settlement.period_end = stmt.as_text(3);
  settlement.status = stmt.as_text(4);
  settlement.created_by = stmt.as_int64(5);
  settlement.created_at = stmt.as_int64(6);
  return settlement;
}

bool Repository::adjustment_exists(std::int64_t ledger_id, std::int64_t entry_id) {
  Statement stmt(db_, "SELECT 1 FROM settlement_lines sl JOIN settlements s "
                      "ON s.id = sl.settlement_id WHERE s.ledger_id = ? AND sl.kind = 'ADJUSTMENT' "
                      "AND sl.ref_entry_id = ? LIMIT 1");
  stmt.bind(1, ledger_id).bind(2, entry_id);
  return stmt.step();
}

std::vector<Entry> Repository::list_settled_entries_changed(std::int64_t ledger_id,
                                                           std::int64_t settlement_id) {
  Statement stmt(db_,
                 "SELECT e.id, e.ledger_id, e.type, e.category_id, e.amount_cents, "
                 "e.business_date, e.payer_id, e.submitter_id, e.split_mode, e.status, "
                 "e.request_key, e.version, e.note, e.reviewer_id, e.reviewed_at, "
                 "e.reject_reason, e.void_reason, e.voided_by, e.voided_at, "
                 "e.original_entry_id, e.correction_id, e.created_at, e.updated_at "
                 "FROM entries e JOIN settlements s ON s.ledger_id = e.ledger_id "
                 "WHERE e.ledger_id = ? AND s.id = ? "
                 "AND e.business_date >= s.period_start AND e.business_date <= s.period_end "
                 "AND e.reviewed_at IS NOT NULL AND e.reviewed_at <= s.created_at "
                 "AND e.status IN ('CORRECTED', 'VOIDED') AND e.updated_at > s.created_at "
                 "AND NOT EXISTS (SELECT 1 FROM settlement_lines sl JOIN settlements s2 "
                 "ON s2.id = sl.settlement_id WHERE s2.ledger_id = e.ledger_id "
                 "AND sl.kind = 'ADJUSTMENT' AND sl.ref_entry_id = e.id) "
                 "ORDER BY e.id");
  stmt.bind(1, ledger_id).bind(2, settlement_id);
  std::vector<Entry> result;
  while (stmt.step()) result.push_back(read_entry(stmt));
  return result;
}

std::int64_t Repository::sum_approved(const std::int64_t ledger_id, EntryType type,
                                      const std::string& from, const std::string& to,
                                      std::optional<std::int64_t> category_id) {
  std::string sql = "SELECT COALESCE(SUM(amount_cents), 0) FROM entries WHERE ledger_id = ? "
                    "AND type = ? AND status = 'APPROVED' AND business_date >= ? "
                    "AND business_date <= ?";
  if (category_id) sql += " AND category_id = ?";
  Statement stmt(db_, sql);
  stmt.bind(1, ledger_id).bind(2, to_string(type)).bind(3, from).bind(4, to);
  if (category_id) stmt.bind(5, *category_id);
  stmt.step();
  return stmt.as_int64(0);
}

std::vector<std::tuple<std::string, std::int64_t>> Repository::sum_by_category(
    std::int64_t ledger_id, const std::string& from, const std::string& to) {
  Statement stmt(db_, "SELECT c.name, SUM(e.amount_cents) FROM entries e "
                      "JOIN categories c ON c.id = e.category_id "
                      "WHERE e.ledger_id = ? AND e.type = 'EXPENSE' AND e.status = 'APPROVED' "
                      "AND e.business_date >= ? AND e.business_date <= ? "
                      "GROUP BY c.name ORDER BY SUM(e.amount_cents) DESC");
  stmt.bind(1, ledger_id).bind(2, from).bind(3, to);
  std::vector<std::tuple<std::string, std::int64_t>> result;
  while (stmt.step()) result.emplace_back(stmt.as_text(0), stmt.as_int64(1));
  return result;
}

std::vector<std::tuple<std::int64_t, std::int64_t>> Repository::sum_by_member_paid(
    std::int64_t ledger_id, const std::string& from, const std::string& to) {
  Statement stmt(db_, "SELECT pm.user_id, SUM(e.amount_cents) FROM entries e "
                      "JOIN memberships pm ON pm.id = e.payer_id "
                      "WHERE e.ledger_id = ? AND e.type = 'EXPENSE' AND e.status = 'APPROVED' "
                      "AND e.business_date >= ? AND e.business_date <= ? "
                      "GROUP BY pm.user_id ORDER BY SUM(e.amount_cents) DESC");
  stmt.bind(1, ledger_id).bind(2, from).bind(3, to);
  std::vector<std::tuple<std::int64_t, std::int64_t>> result;
  while (stmt.step()) result.emplace_back(stmt.as_int64(0), stmt.as_int64(1));
  return result;
}

std::vector<std::tuple<std::string, std::int64_t, std::int64_t>> Repository::sum_by_month(
    std::int64_t ledger_id, const std::string& from, const std::string& to) {
  Statement stmt(db_, "SELECT substr(business_date, 1, 7), "
                      "SUM(CASE WHEN type = 'INCOME' THEN amount_cents ELSE 0 END), "
                      "SUM(CASE WHEN type = 'EXPENSE' THEN amount_cents ELSE 0 END) "
                      "FROM entries WHERE ledger_id = ? AND status = 'APPROVED' "
                      "AND business_date >= ? AND business_date <= ? "
                      "GROUP BY substr(business_date, 1, 7) ORDER BY 1");
  stmt.bind(1, ledger_id).bind(2, from).bind(3, to);
  std::vector<std::tuple<std::string, std::int64_t, std::int64_t>> result;
  while (stmt.step()) result.emplace_back(stmt.as_text(0), stmt.as_int64(1), stmt.as_int64(2));
  return result;
}

std::int64_t Repository::budget_usage(std::int64_t ledger_id, const std::string& month,
                                      std::int64_t category_id) {
  std::string sql = "SELECT COALESCE(SUM(amount_cents), 0) FROM entries "
                    "WHERE ledger_id = ? AND type = 'EXPENSE' AND status = 'APPROVED' "
                    "AND substr(business_date, 1, 7) = ?";
  if (category_id != 0) sql += " AND category_id = ?";
  Statement stmt(db_, sql);
  stmt.bind(1, ledger_id).bind(2, month);
  if (category_id != 0) stmt.bind(3, category_id);
  stmt.step();
  return stmt.as_int64(0);
}

void Repository::insert_log(std::int64_t ledger_id, std::int64_t actor_id,
                            const std::string& action, const std::string& target_type,
                            std::int64_t target_id, const std::string& result,
                            const std::string& detail, std::int64_t now) {
  Statement stmt(db_, "INSERT INTO operation_logs(ledger_id, actor_id, action, target_type, "
                      "target_id, result, detail, created_at) VALUES (?, ?, ?, ?, ?, ?, ?, ?)");
  stmt.bind(1, ledger_id).bind(2, actor_id).bind(3, action).bind(4, target_type)
      .bind(5, target_id).bind(6, result).bind(7, detail).bind(8, now);
  stmt.step();
}

std::vector<OperationLog> Repository::list_logs(std::int64_t ledger_id,
                                                const std::optional<std::int64_t>& actor_id,
                                                const std::optional<std::string>& action,
                                                const std::optional<std::string>& from,
                                                const std::optional<std::string>& to, int limit,
                                                int offset) {
  std::string sql = "SELECT id, ledger_id, actor_id, action, target_type, target_id, result, "
                    "detail, created_at FROM operation_logs WHERE ledger_id = ?";
  std::vector<QueryParam> params{num_param(ledger_id)};
  if (actor_id) {
    sql += " AND actor_id = ?";
    params.push_back(num_param(*actor_id));
  }
  if (action) {
    sql += " AND action = ?";
    params.push_back(text_param(*action));
  }
  if (from) {
    sql += " AND created_at >= CAST(strftime('%s', ?) AS INTEGER)";
    params.push_back(text_param(*from));
  }
  if (to) {
    sql += " AND created_at < CAST(strftime('%s', ?) AS INTEGER) + 86400";
    params.push_back(text_param(*to));
  }
  sql += " ORDER BY created_at DESC, id DESC LIMIT ? OFFSET ?";
  Statement stmt(db_, sql);
  bind_params(stmt, params, 1);
  stmt.bind(static_cast<int>(params.size()) + 1, limit);
  stmt.bind(static_cast<int>(params.size()) + 2, static_cast<std::int64_t>(offset));
  std::vector<OperationLog> result;
  while (stmt.step()) {
    OperationLog log;
    log.id = stmt.as_int64(0);
    log.ledger_id = stmt.as_int64(1);
    log.actor_id = stmt.as_int64(2);
    log.action = stmt.as_text(3);
    log.target_type = stmt.as_text(4);
    log.target_id = stmt.as_int64(5);
    log.result = stmt.as_text(6);
    log.detail = stmt.as_text(7);
    log.created_at = stmt.as_int64(8);
    result.push_back(log);
  }
  return result;
}

}  // namespace ledger
