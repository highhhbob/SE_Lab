#include "ledger/services/service_util.h"

#include <string>

#include "ledger/common/errors.h"
#include "ledger/common/time.h"

namespace ledger {

Json money_json(const Money& money) {
  return Json{{"cents", money.cents()}, {"text", money.to_string()}};
}

Json user_json(const User& user) {
  return Json{{"id", user.id},
              {"username", user.username},
              {"email", user.email},
              {"email_verified", user.email_verified},
              {"created_at", user.created_at}};
}

Json membership_json(const Membership& membership, const std::string& username,
                     const std::string& email) {
  Json roles = Json::array();
  for (const Role role : membership.roles) roles.push_back(to_string(role));
  return Json{{"id", membership.id},
              {"ledger_id", membership.ledger_id},
              {"user_id", membership.user_id},
              {"username", username},
              {"email", email},
              {"roles", roles},
              {"status", to_string(membership.status)},
              {"joined_at", membership.joined_at},
              {"joined_time", format_local_datetime(membership.joined_at)}};
}

Json entry_json(const Entry& entry, const std::string& category_name,
                const std::string& payer_name, const std::string& submitter_name) {
  Json result{{"id", entry.id},
              {"ledger_id", entry.ledger_id},
              {"type", to_string(entry.type)},
              {"category_id", entry.category_id},
              {"category_name", category_name},
              {"amount", money_json(entry.amount)},
              {"business_date", entry.business_date},
              {"payer_id", entry.payer_id},
              {"payer_name", payer_name},
              {"submitter_id", entry.submitter_id},
              {"submitter_name", submitter_name},
              {"split_mode", to_string(entry.split_mode)},
              {"status", to_string(entry.status)},
              {"version", entry.version},
              {"note", entry.note},
              {"reject_reason", entry.reject_reason},
              {"void_reason", entry.void_reason},
              {"created_at", entry.created_at},
              {"updated_at", entry.updated_at}};
  if (entry.reviewer_id) result["reviewer_id"] = *entry.reviewer_id;
  if (entry.reviewed_at) result["reviewed_at"] = *entry.reviewed_at;
  if (entry.original_entry_id) result["original_entry_id"] = *entry.original_entry_id;
  return result;
}

Json entry_row_json(const EntryRow& row) {
  Json result = entry_json(row.entry, row.category_name, row.payer_name, row.submitter_name);
  result["reviewer_name"] = row.reviewer_name;
  result["share_total"] = Money::from_cents(row.share_total_cents).to_string();
  return result;
}

Json log_json(const OperationLog& log) {
  return Json{{"id", log.id},
              {"ledger_id", log.ledger_id},
              {"actor_id", log.actor_id},
              {"action", log.action},
              {"target_type", log.target_type},
              {"target_id", log.target_id},
              {"result", log.result},
              {"detail", log.detail},
              {"created_at", log.created_at},
              {"time", format_local_datetime(log.created_at)}};
}

std::string require_string(const Json& data, const char* key, const std::string& field_name) {
  if (!data.contains(key) || !data[key].is_string()) {
    throw validation_error(field_name + " is required");
  }
  std::string value = data[key].get<std::string>();
  if (value.empty()) throw validation_error(field_name + " must not be empty");
  return value;
}

std::optional<std::string> optional_string(const Json& data, const char* key) {
  if (!data.contains(key) || data[key].is_null()) return std::nullopt;
  if (!data[key].is_string()) throw validation_error(std::string(key) + " must be a string");
  return data[key].get<std::string>();
}

std::int64_t require_int(const Json& data, const char* key, const std::string& field_name) {
  if (!data.contains(key) || !data[key].is_number_integer()) {
    throw validation_error(field_name + " is required");
  }
  return data[key].get<std::int64_t>();
}

std::optional<std::int64_t> optional_int(const Json& data, const char* key) {
  if (!data.contains(key) || data[key].is_null()) return std::nullopt;
  if (!data[key].is_number_integer()) throw validation_error(std::string(key) + " must be an integer");
  return data[key].get<std::int64_t>();
}

bool require_bool(const Json& data, const char* key, bool fallback) {
  if (!data.contains(key) || data[key].is_null()) return fallback;
  if (!data[key].is_boolean()) throw validation_error(std::string(key) + " must be a boolean");
  return data[key].get<bool>();
}

Money require_money(const Json& data, const char* key) {
  if (!data.contains(key)) throw validation_error(std::string(key) + " is required");
  if (data[key].is_string()) return Money::parse(data[key].get<std::string>());
  if (data[key].is_number()) return Money::from_cents(data[key].get<std::int64_t>());
  throw validation_error(std::string(key) + " must be an amount");
}

}  // namespace ledger
