#include "ledger/services/review_service.h"

#include <string>

#include "ledger/common/errors.h"
#include "ledger/common/random.h"
#include "ledger/common/time.h"
#include "ledger/domain/permissions.h"
#include "ledger/domain/state_machine.h"

namespace ledger {

Entry ReviewService::require_approved_entry(std::int64_t entry_id, std::int64_t user_id) {
  auto entry = repo_.find_entry(entry_id);
  if (!entry) throw not_found("entry not found");
  ledgers_.require_membership(entry->ledger_id, user_id);
  if (entry->status != EntryStatus::APPROVED) {
    throw conflict("entry is not approved");
  }
  return *entry;
}

Json ReviewService::approve(const SessionContext& context, const Json& data) {
  const std::int64_t entry_id = require_int(data, "entry_id", "entry_id");
  auto entry = repo_.find_entry(entry_id);
  if (!entry) throw not_found("entry not found");
  Membership self = ledgers_.require_membership(entry->ledger_id, context.user.id);
  require_reviewer(self);
  if (entry->submitter_id == self.id) throw forbidden("you can not review your own entry");
  assert_transition(entry->status, EntryStatus::APPROVED);
  const std::int64_t now = now_epoch();
  if (!repo_.approve_entry(entry_id, entry->version, self.id, now)) {
    throw conflict("entry has changed, please reload");
  }
  repo_.insert_log(entry->ledger_id, context.user.id, "ENTRY_APPROVE", "entry", entry_id,
                   "SUCCESS", "", now);
  auto updated = repo_.find_entry(entry_id);
  Json result{{"entry", entry_json(*updated)}};
  const Json shares = entries_.shares_json(entry_id);
  result["shares"] = shares["shares"];
  return result;
}

Json ReviewService::reject(const SessionContext& context, const Json& data) {
  const std::int64_t entry_id = require_int(data, "entry_id", "entry_id");
  const std::string reason = require_string(data, "reason", "reject reason");
  auto entry = repo_.find_entry(entry_id);
  if (!entry) throw not_found("entry not found");
  Membership self = ledgers_.require_membership(entry->ledger_id, context.user.id);
  require_reviewer(self);
  if (entry->submitter_id == self.id) throw forbidden("you can not review your own entry");
  assert_transition(entry->status, EntryStatus::REJECTED);
  const std::int64_t now = now_epoch();
  if (!repo_.reject_entry(entry_id, entry->version, self.id, now, reason)) {
    throw conflict("entry has changed, please reload");
  }
  repo_.insert_log(entry->ledger_id, context.user.id, "ENTRY_REJECT", "entry", entry_id,
                   "SUCCESS", reason, now);
  auto updated = repo_.find_entry(entry_id);
  return Json{{"entry", entry_json(*updated)}};
}

Json ReviewService::void_entry(const SessionContext& context, const Json& data) {
  const std::int64_t entry_id = require_int(data, "entry_id", "entry_id");
  const std::string reason = require_string(data, "reason", "void reason");
  auto entry = repo_.find_entry(entry_id);
  if (!entry) throw not_found("entry not found");
  Membership self = ledgers_.require_membership(entry->ledger_id, context.user.id);
  require_reviewer(self);
  if (entry->submitter_id == self.id) throw forbidden("you can not void your own entry");
  assert_transition(entry->status, EntryStatus::VOIDED);
  const std::int64_t now = now_epoch();
  if (!repo_.void_entry(entry_id, entry->version, self.id, now, reason)) {
    throw conflict("entry has changed, please reload");
  }
  repo_.insert_log(entry->ledger_id, context.user.id, "ENTRY_VOID", "entry", entry_id, "SUCCESS",
                   reason, now);
  auto updated = repo_.find_entry(entry_id);
  return Json{{"entry", entry_json(*updated)}};
}

Json ReviewService::request_correction(const SessionContext& context, const Json& data) {
  const std::int64_t entry_id = require_int(data, "entry_id", "entry_id");
  const std::string reason = require_string(data, "reason", "correction reason");
  auto entry = repo_.find_entry(entry_id);
  if (!entry) throw not_found("entry not found");
  Membership self = ledgers_.require_membership(entry->ledger_id, context.user.id);
  if (entry->status != EntryStatus::APPROVED) throw conflict("only approved entries can be corrected");
  if (repo_.find_pending_correction(entry_id)) {
    throw conflict("a correction request is already pending for this entry");
  }

  Json draft = data;
  draft["ledger_id"] = entry->ledger_id;
  draft["type"] = to_string(entry->type);
  const Json payload = entries_.normalize_draft(context, draft);

  const std::int64_t now = now_epoch();
  const std::int64_t correction_id =
      repo_.insert_correction(entry_id, reason, self.id, now, payload.dump());
  repo_.insert_log(entry->ledger_id, context.user.id, "CORRECTION_REQUEST", "entry", entry_id,
                   "SUCCESS", reason, now);
  return Json{{"correction_id", correction_id},
              {"entry_id", entry_id},
              {"status", "PENDING"},
              {"payload", payload}};
}

Json ReviewService::approve_correction(const SessionContext& context, const Json& data) {
  const std::int64_t correction_id = require_int(data, "correction_id", "correction_id");
  auto correction = repo_.find_correction_by_id(correction_id);
  if (!correction) throw not_found("correction not found");
  if (correction->status != CorrectionStatus::PENDING) throw conflict("correction is already reviewed");
  auto original = repo_.find_entry(correction->original_entry_id);
  if (!original) throw not_found("original entry not found");
  Membership self = ledgers_.require_membership(original->ledger_id, context.user.id);
  require_reviewer(self);
  if (self.id == correction->requested_by) throw forbidden("you can not approve your own correction");
  if (original->status != EntryStatus::APPROVED) throw conflict("original entry is no longer approved");

  Json payload;
  try {
    payload = Json::parse(correction->payload);
  } catch (const std::exception&) {
    throw AppError("CORRUPTED_PAYLOAD", "correction payload is invalid");
  }
  const std::int64_t amount_cents = require_int(payload, "amount_cents", "amount_cents");
  const std::int64_t category_id = require_int(payload, "category_id", "category_id");
  const std::int64_t payer_id = require_int(payload, "payer_id", "payer_id");
  const std::string business_date = require_string(payload, "business_date", "business_date");
  const std::string split_mode_text = require_string(payload, "split_mode", "split_mode");
  auto category = repo_.find_category(category_id);
  if (!category || category->ledger_id != original->ledger_id) {
    throw validation_error("correction category is invalid");
  }
  auto payer = repo_.find_membership_by_id(payer_id);
  if (!payer || payer->ledger_id != original->ledger_id ||
      payer->status != MembershipStatus::ACTIVE) {
    throw validation_error("correction payer is invalid");
  }
  if (!payload.contains("shares") || !payload["shares"].is_array()) {
    throw validation_error("correction shares are missing");
  }
  std::int64_t share_total = 0;
  for (const auto& share : payload["shares"]) {
    const std::int64_t membership_id = require_int(share, "membership_id", "membership_id");
    const std::int64_t share_cents = require_int(share, "amount_cents", "amount_cents");
    auto member = repo_.find_membership_by_id(membership_id);
    if (!member || member->ledger_id != original->ledger_id ||
        member->status != MembershipStatus::ACTIVE) {
      throw validation_error("correction participant is invalid");
    }
    share_total += share_cents;
  }
  if (original->type == EntryType::EXPENSE && share_total != amount_cents) {
    throw validation_error("correction shares must equal the amount");
  }

  const std::int64_t now = now_epoch();
  Transaction tx(db_);
  Entry replacement;
  replacement.ledger_id = original->ledger_id;
  replacement.type = original->type;
  replacement.category_id = category_id;
  replacement.amount = Money::from_cents(amount_cents);
  replacement.business_date = business_date;
  replacement.payer_id = payer_id;
  replacement.submitter_id = correction->requested_by;
  replacement.split_mode = split_mode_from_string(split_mode_text);
  replacement.status = EntryStatus::APPROVED;
  replacement.request_key = "corr-" + std::to_string(correction_id) + "-" + random_hex(6);
  replacement.note = payload.value("note", "");
  replacement.reviewer_id = self.id;
  replacement.reviewed_at = now;
  replacement.original_entry_id = original->id;
  replacement.created_at = now;
  replacement.updated_at = now;
  const std::int64_t replacement_id = repo_.insert_entry(replacement);
  for (const auto& share : payload["shares"]) {
    repo_.insert_entry_share(replacement_id,
                             share["membership_id"].get<std::int64_t>(),
                             share["amount_cents"].get<std::int64_t>());
  }
  if (!repo_.mark_entry_corrected(original->id, original->version, correction_id, now)) {
    throw conflict("original entry has changed, please reload");
  }
  repo_.approve_correction(correction_id, replacement_id, self.id, now);
  repo_.insert_log(original->ledger_id, context.user.id, "CORRECTION_APPROVE", "entry",
                   original->id, "SUCCESS", "replacement " + std::to_string(replacement_id), now);
  tx.commit();

  auto created = repo_.find_entry(replacement_id);
  Json result{{"entry", entry_json(*created)}, {"original_entry_id", original->id}};
  const Json shares = entries_.shares_json(replacement_id);
  result["shares"] = shares["shares"];
  return result;
}

Json ReviewService::reject_correction(const SessionContext& context, const Json& data) {
  const std::int64_t correction_id = require_int(data, "correction_id", "correction_id");
  const std::string reason = optional_string(data, "reason").value_or("correction rejected");
  auto correction = repo_.find_correction_by_id(correction_id);
  if (!correction) throw not_found("correction not found");
  auto original = repo_.find_entry(correction->original_entry_id);
  if (!original) throw not_found("original entry not found");
  Membership self = ledgers_.require_membership(original->ledger_id, context.user.id);
  require_reviewer(self);
  if (self.id == correction->requested_by) throw forbidden("you can not review your own correction");
  const std::int64_t now = now_epoch();
  Statement stmt(db_, "UPDATE corrections SET status = 'REJECTED', reviewed_by = ?, "
                      "reviewed_at = ?, reject_reason = ? WHERE id = ? AND status = 'PENDING'");
  stmt.bind(1, self.id).bind(2, now).bind(3, reason).bind(4, correction_id);
  stmt.step();
  if (db_.changes() != 1) throw conflict("correction has already been reviewed");
  repo_.insert_log(original->ledger_id, context.user.id, "CORRECTION_REJECT", "entry",
                   original->id, "SUCCESS", reason, now);
  return Json{{"correction_id", correction_id}, {"status", "REJECTED"}};
}

Json ReviewService::list_corrections(const SessionContext& context, const Json& data) {
  const std::int64_t ledger_id = require_int(data, "ledger_id", "ledger_id");
  ledgers_.require_membership(ledger_id, context.user.id);
  const bool pending_only = require_bool(data, "pending_only", true);
  Json result = Json::array();
  for (const auto& correction : repo_.list_corrections(ledger_id, pending_only)) {
    Json item{{"id", correction.id},
              {"original_entry_id", correction.original_entry_id},
              {"status", to_string(correction.status)},
              {"reason", correction.reason},
              {"requested_by", correction.requested_by},
              {"requested_at", correction.requested_at}};
    if (correction.replacement_entry_id) item["replacement_entry_id"] = *correction.replacement_entry_id;
    if (!correction.payload.empty()) item["payload"] = Json::parse(correction.payload, nullptr, false);
    result.push_back(item);
  }
  return Json{{"corrections", result}};
}

}  // namespace ledger
