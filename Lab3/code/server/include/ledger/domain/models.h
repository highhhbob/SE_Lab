#pragma once

#include <cstdint>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "ledger/common/errors.h"
#include "ledger/domain/enums.h"

namespace ledger {

struct User {
  std::int64_t id = 0;
  std::string username;
  std::string email;
  std::string password_hash;
  bool email_verified = false;
  std::int64_t created_at = 0;
};

struct Session {
  std::string token;
  std::int64_t user_id = 0;
  std::int64_t last_active_at = 0;
  std::int64_t expires_at = 0;
};

struct Ledger {
  std::int64_t id = 0;
  std::string name;
  std::int64_t created_by = 0;
  std::int64_t created_at = 0;
};

struct Membership {
  std::int64_t id = 0;
  std::int64_t ledger_id = 0;
  std::int64_t user_id = 0;
  std::set<Role> roles;
  MembershipStatus status = MembershipStatus::ACTIVE;
  std::int64_t joined_at = 0;
};

struct Invitation {
  std::int64_t id = 0;
  std::int64_t ledger_id = 0;
  std::string code;
  std::int64_t created_by = 0;
  std::int64_t expires_at = 0;
  InvitationStatus status = InvitationStatus::UNUSED;
  std::optional<std::int64_t> used_by;
  std::optional<std::int64_t> used_at;
  std::int64_t created_at = 0;
};

struct Category {
  std::int64_t id = 0;
  std::int64_t ledger_id = 0;
  std::string name;
  EntryType type = EntryType::EXPENSE;
};

struct Entry {
  std::int64_t id = 0;
  std::int64_t ledger_id = 0;
  EntryType type = EntryType::EXPENSE;
  std::int64_t category_id = 0;
  Money amount;
  std::string business_date;
  std::int64_t payer_id = 0;
  std::int64_t submitter_id = 0;
  SplitMode split_mode = SplitMode::AVERAGE;
  EntryStatus status = EntryStatus::PENDING;
  std::string request_key;
  int version = 1;
  std::string note;
  std::optional<std::int64_t> reviewer_id;
  std::optional<std::int64_t> reviewed_at;
  std::string reject_reason;
  std::string void_reason;
  std::optional<std::int64_t> voided_by;
  std::optional<std::int64_t> voided_at;
  std::optional<std::int64_t> original_entry_id;
  std::optional<std::int64_t> correction_id;
  std::int64_t created_at = 0;
  std::int64_t updated_at = 0;
};

struct EntryShare {
  std::int64_t id = 0;
  std::int64_t entry_id = 0;
  std::int64_t membership_id = 0;
  Money amount;
};

struct Correction {
  std::int64_t id = 0;
  std::int64_t original_entry_id = 0;
  std::optional<std::int64_t> replacement_entry_id;
  std::string reason;
  CorrectionStatus status = CorrectionStatus::PENDING;
  std::int64_t requested_by = 0;
  std::int64_t requested_at = 0;
  std::optional<std::int64_t> reviewed_by;
  std::optional<std::int64_t> reviewed_at;
  std::string payload;
  std::string reject_reason;
};

struct Budget {
  std::int64_t id = 0;
  std::int64_t ledger_id = 0;
  std::string month;
  std::int64_t category_id = 0;  // 0 表示账本总预算
  Money amount;
  std::int64_t created_by = 0;
  std::int64_t created_at = 0;
};

struct Settlement {
  std::int64_t id = 0;
  std::int64_t ledger_id = 0;
  std::string period_start;
  std::string period_end;
  std::string status = "CONFIRMED";
  std::int64_t created_by = 0;
  std::int64_t created_at = 0;
};

struct SettlementLine {
  std::int64_t id = 0;
  std::int64_t settlement_id = 0;
  std::int64_t membership_id = 0;
  Money paid;
  Money share;
  Money net;
  LineKind kind = LineKind::NORMAL;
  std::optional<std::int64_t> ref_entry_id;
};

struct OperationLog {
  std::int64_t id = 0;
  std::int64_t ledger_id = 0;
  std::int64_t actor_id = 0;
  std::string action;
  std::string target_type;
  std::int64_t target_id = 0;
  std::string result;
  std::string detail;
  std::int64_t created_at = 0;
};

}  // namespace ledger
