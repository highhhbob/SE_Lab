#include "ledger/services/entry_service.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <string>

#include <vector>

#include "ledger/common/errors.h"
#include "ledger/common/time.h"
#include "ledger/domain/permissions.h"
#include "ledger/domain/state_machine.h"

namespace ledger {
namespace {

constexpr std::int64_t kMaxAmountCents = 100000000;  // 1,000,000.00 元

SplitMode parse_split_mode(const Json& data) {
  const std::string mode = require_string(data, "split_mode", "split_mode");
  if (mode == "AVERAGE") return SplitMode::AVERAGE;
  if (mode == "CUSTOM") return SplitMode::CUSTOM;
  throw validation_error("split_mode must be AVERAGE or CUSTOM");
}

EntryType parse_entry_type(const Json& data) {
  const std::string type = require_string(data, "type", "type");
  if (type == "INCOME") return EntryType::INCOME;
  if (type == "EXPENSE") return EntryType::EXPENSE;
  throw validation_error("type must be INCOME or EXPENSE");
}

}  // namespace

void EntryService::validate_member(std::int64_t ledger_id, std::int64_t membership_id,
                                   const std::string& field) {
  auto membership = repo_.find_membership_by_id(membership_id);
  if (!membership || membership->ledger_id != ledger_id ||
      membership->status != MembershipStatus::ACTIVE) {
    throw validation_error(field + " must be an active member of this ledger");
  }
}

EntryService::Draft EntryService::build_draft(const SessionContext& context, const Json& data,
                                              bool require_request_key) {
  Draft draft;
  draft.ledger_id = require_int(data, "ledger_id", "ledger_id");
  Membership submitter = ledgers_.require_membership(draft.ledger_id, context.user.id);
  draft.type = parse_entry_type(data);
  draft.category_id = require_int(data, "category_id", "category_id");
  draft.amount = require_money(data, "amount");
  if (draft.amount.cents() <= 0) throw validation_error("amount must be greater than 0");
  if (draft.amount.cents() > kMaxAmountCents) throw validation_error("amount exceeds 1,000,000.00");
  draft.business_date = require_string(data, "business_date", "business_date");
  if (!is_valid_date(draft.business_date)) throw validation_error("business_date is invalid");
  if (draft.business_date > today_local()) throw validation_error("business_date can not be in the future");
  auto ledger = repo_.find_ledger(draft.ledger_id);
  if (!ledger) throw not_found("ledger not found");
  if (draft.business_date < format_local_date(ledger->created_at) &&
      !require_bool(data, "confirm_before_ledger", false)) {
    throw AppError("NEED_CONFIRM", "business date is before the ledger creation date");
  }
  draft.payer_id = require_int(data, "payer_id", "payer_id");
  validate_member(draft.ledger_id, draft.payer_id, "payer");
  draft.split_mode = parse_split_mode(data);
  draft.note = optional_string(data, "note").value_or("");
  if (draft.note.size() > 200) throw validation_error("note is too long");
  if (require_request_key) {
    draft.request_key = require_string(data, "request_key", "request_key");
    if (draft.request_key.size() < 8 || draft.request_key.size() > 64) {
      throw validation_error("request_key length must be 8-64");
    }
  }

  auto category = repo_.find_category(draft.category_id);
  if (!category || category->ledger_id != draft.ledger_id) {
    throw validation_error("category does not belong to this ledger");
  }
  if (category->type != draft.type) throw validation_error("category type does not match entry type");

  if (draft.type == EntryType::INCOME) {
    if (data.contains("participant_ids") && data["participant_ids"].is_array() &&
        !data["participant_ids"].empty()) {
      throw validation_error("income entries do not have participants");
    }
    return draft;
  }

  std::vector<std::int64_t> participant_ids;
  if (data.contains("participant_ids")) {
    if (!data["participant_ids"].is_array()) throw validation_error("participant_ids must be an array");
    for (const auto& item : data["participant_ids"]) {
      if (!item.is_number_integer()) throw validation_error("participant id must be an integer");
      participant_ids.push_back(item.get<std::int64_t>());
    }
  }
  if (draft.split_mode == SplitMode::AVERAGE) {
    if (participant_ids.empty()) throw validation_error("participants must not be empty");
    std::sort(participant_ids.begin(), participant_ids.end());
    participant_ids.erase(std::unique(participant_ids.begin(), participant_ids.end()),
                          participant_ids.end());
    std::vector<Membership> members;
    for (const auto id : participant_ids) {
      validate_member(draft.ledger_id, id, "participant");
      members.push_back(*repo_.find_membership_by_id(id));
    }
    std::sort(members.begin(), members.end(), [](const Membership& a, const Membership& b) {
      if (a.joined_at != b.joined_at) return a.joined_at < b.joined_at;
      return a.id < b.id;
    });
    const auto amounts = Money::split_average(draft.amount, members.size());
    for (std::size_t i = 0; i < members.size(); ++i) {
      draft.shares.emplace_back(members[i].id, amounts[i]);
    }
  } else {
    if (!data.contains("shares") || !data["shares"].is_array() || data["shares"].empty()) {
      throw validation_error("custom split requires shares");
    }
    Money total;
    for (const auto& item : data["shares"]) {
      if (!item.is_object()) throw validation_error("share must be an object");
      const std::int64_t membership_id = require_int(item, "membership_id", "membership_id");
      validate_member(draft.ledger_id, membership_id, "participant");
      const Money amount = require_money(item, "amount");
      if (amount.cents() < 0) throw validation_error("share amount must not be negative");
      total = total + amount;
      draft.shares.emplace_back(membership_id, amount);
    }
    if (total != draft.amount) {
      throw validation_error("sum of shares must equal the entry amount");
    }
  }
  if (draft.shares.empty()) throw validation_error("expense entries require participants");
  return draft;
}

Json EntryService::shares_json(std::int64_t entry_id) {
  Json shares = Json::array();
  std::int64_t total = 0;
  for (const auto& share : repo_.list_entry_shares(entry_id)) {
    auto membership = repo_.find_membership_by_id(share.membership_id);
    std::string username;
    if (membership) {
      auto user = repo_.find_user_by_id(membership->user_id);
      if (user) username = user->username;
    }
    total += share.amount.cents();
    shares.push_back(Json{{"membership_id", share.membership_id},
                          {"username", username},
                          {"amount", money_json(share.amount)}});
  }
  return Json{{"shares", shares}, {"total", Money::from_cents(total).to_string()}};
}

Json EntryService::entry_payload(const Entry& entry, bool idempotent, bool duplicate_hint) {
  Json result{{"entry", entry_json(entry)},
              {"idempotent", idempotent},
              {"duplicate_hint", duplicate_hint}};
  const Json share_payload = shares_json(entry.id);
  result["shares"] = share_payload["shares"];
  result["share_total"] = share_payload["total"];
  return result;
}

Json EntryService::create_entry(const SessionContext& context, const Json& data) {
  const Draft draft = build_draft(context, data, true);
  Membership submitter = ledgers_.require_membership(draft.ledger_id, context.user.id);

  if (auto existing = repo_.find_entry_id_by_request(draft.ledger_id, draft.request_key)) {
    auto entry = repo_.find_entry(*existing);
    return entry_payload(*entry, true, false);
  }

  const std::int64_t now = now_epoch();
  Entry entry;
  entry.ledger_id = draft.ledger_id;
  entry.type = draft.type;
  entry.category_id = draft.category_id;
  entry.amount = draft.amount;
  entry.business_date = draft.business_date;
  entry.payer_id = draft.payer_id;
  entry.submitter_id = submitter.id;
  entry.split_mode = draft.split_mode;
  entry.status = EntryStatus::PENDING;
  entry.request_key = draft.request_key;
  entry.note = draft.note;
  entry.created_at = now;
  entry.updated_at = now;

  std::int64_t entry_id = 0;
  try {
    Transaction tx(db_);
    entry_id = repo_.insert_entry(entry);
    for (const auto& [membership_id, amount] : draft.shares) {
      repo_.insert_entry_share(entry_id, membership_id, amount.cents());
    }
    repo_.insert_idempotency(draft.ledger_id, draft.request_key, entry_id, now);
    repo_.insert_log(draft.ledger_id, context.user.id, "ENTRY_CREATE", "entry", entry_id, "SUCCESS",
                     "amount " + draft.amount.to_string(), now);
    tx.commit();
  } catch (const AppError& error) {
    // 并发同 request_key：唯一索引冲突时返回已存在的记录。
    if (auto existing = repo_.find_entry_id_by_request(draft.ledger_id, draft.request_key)) {
      auto stored = repo_.find_entry(*existing);
      return entry_payload(*stored, true, false);
    }
    throw;
  }

  bool duplicate_hint = false;
  {
    Statement stmt(db_, "SELECT 1 FROM entries WHERE ledger_id = ? AND category_id = ? "
                        "AND amount_cents = ? AND business_date = ? AND id <> ? "
                        "AND status IN ('PENDING', 'APPROVED') LIMIT 1");
    stmt.bind(1, draft.ledger_id).bind(2, draft.category_id).bind(3, draft.amount.cents())
        .bind(4, draft.business_date).bind(5, entry_id);
    duplicate_hint = stmt.step();
  }
  auto stored = repo_.find_entry(entry_id);
  return entry_payload(*stored, false, duplicate_hint);
}

Json EntryService::update_entry(const SessionContext& context, const Json& data) {
  const std::int64_t entry_id = require_int(data, "entry_id", "entry_id");
  auto entry = repo_.find_entry(entry_id);
  if (!entry) throw not_found("entry not found");
  Membership self = ledgers_.require_membership(entry->ledger_id, context.user.id);
  if (entry->submitter_id != self.id) throw forbidden("only the submitter can edit this entry");
  if (entry->status != EntryStatus::PENDING && entry->status != EntryStatus::REJECTED) {
    throw conflict("only pending or rejected entries can be edited");
  }
  const Draft draft = build_draft(context, data, false);
  if (draft.ledger_id != entry->ledger_id) throw validation_error("ledger mismatch");
  if (auto expected = optional_int(data, "version"); expected && *expected != entry->version) {
    throw conflict("entry has changed, please reload");
  }

  const std::int64_t now = now_epoch();
  Transaction tx(db_);
  Entry content = *entry;
  content.category_id = draft.category_id;
  content.amount = draft.amount;
  content.business_date = draft.business_date;
  content.payer_id = draft.payer_id;
  content.split_mode = draft.split_mode;
  content.note = draft.note;
  const int expected_version = static_cast<int>(
      optional_int(data, "version").value_or(entry->version));
  if (!repo_.update_entry_content(entry_id, content, now, expected_version)) {
    throw conflict("entry has changed, please reload");
  }
  {
    Statement del(db_, "DELETE FROM entry_shares WHERE entry_id = ?");
    del.bind(1, entry_id);
    del.step();
  }
  for (const auto& [membership_id, amount] : draft.shares) {
    repo_.insert_entry_share(entry_id, membership_id, amount.cents());
  }
  repo_.insert_log(entry->ledger_id, context.user.id, "ENTRY_UPDATE", "entry", entry_id, "SUCCESS",
                   "", now);
  tx.commit();

  auto updated = repo_.find_entry(entry_id);
  return entry_payload(*updated, false, false);
}

Json EntryService::withdraw_entry(const SessionContext& context, const Json& data) {
  const std::int64_t entry_id = require_int(data, "entry_id", "entry_id");
  auto entry = repo_.find_entry(entry_id);
  if (!entry) throw not_found("entry not found");
  Membership self = ledgers_.require_membership(entry->ledger_id, context.user.id);
  if (entry->submitter_id != self.id) throw forbidden("only the submitter can withdraw this entry");
  assert_transition(entry->status, EntryStatus::WITHDRAWN);
  const int expected_version = static_cast<int>(require_int(data, "version", "version"));
  if (!repo_.withdraw_entry(entry_id, expected_version, now_epoch())) {
    throw conflict("entry has changed, please reload");
  }
  repo_.insert_log(entry->ledger_id, context.user.id, "ENTRY_WITHDRAW", "entry", entry_id,
                   "SUCCESS", "", now_epoch());
  auto updated = repo_.find_entry(entry_id);
  return entry_payload(*updated, false, false);
}

Json EntryService::normalize_draft(const SessionContext& context, const Json& data) {
  const Draft draft = build_draft(context, data, false);
  Json shares = Json::array();
  for (const auto& [membership_id, amount] : draft.shares) {
    shares.push_back(Json{{"membership_id", membership_id}, {"amount_cents", amount.cents()}});
  }
  return Json{{"type", to_string(draft.type)},
              {"category_id", draft.category_id},
              {"amount_cents", draft.amount.cents()},
              {"business_date", draft.business_date},
              {"payer_id", draft.payer_id},
              {"split_mode", to_string(draft.split_mode)},
              {"note", draft.note},
              {"shares", shares}};
}

Json EntryService::get_entry(const SessionContext& context, const Json& data) {
  const std::int64_t entry_id = require_int(data, "entry_id", "entry_id");
  auto entry = repo_.find_entry(entry_id);
  if (!entry) throw not_found("entry not found");
  ledgers_.require_membership(entry->ledger_id, context.user.id);
  auto category = repo_.find_category(entry->category_id);
  auto payer = repo_.find_membership_by_id(entry->payer_id);
  auto submitter = repo_.find_membership_by_id(entry->submitter_id);
  std::string payer_name;
  std::string submitter_name;
  if (payer) {
    auto user = repo_.find_user_by_id(payer->user_id);
    if (user) payer_name = user->username;
  }
  if (submitter) {
    auto user = repo_.find_user_by_id(submitter->user_id);
    if (user) submitter_name = user->username;
  }
  Json result{{"entry", entry_json(*entry, category ? category->name : "", payer_name,
                                   submitter_name)}};
  const Json share_payload = shares_json(entry_id);
  result["shares"] = share_payload["shares"];
  result["share_total"] = share_payload["total"];
  return result;
}

}  // namespace ledger
