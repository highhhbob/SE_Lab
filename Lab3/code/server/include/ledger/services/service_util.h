#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include "ledger/common/json.h"
#include "ledger/domain/models.h"
#include "ledger/repo/repository.h"

namespace ledger {

Json user_json(const User& user);
Json membership_json(const Membership& membership, const std::string& username,
                     const std::string& email);
Json entry_json(const Entry& entry, const std::string& category_name = "",
                const std::string& payer_name = "", const std::string& submitter_name = "");
Json entry_row_json(const EntryRow& row);
Json money_json(const Money& money);
Json log_json(const OperationLog& log);

std::string require_string(const Json& data, const char* key, const std::string& field_name);
std::optional<std::string> optional_string(const Json& data, const char* key);
std::int64_t require_int(const Json& data, const char* key, const std::string& field_name);
std::optional<std::int64_t> optional_int(const Json& data, const char* key);
bool require_bool(const Json& data, const char* key, bool fallback = false);
Money require_money(const Json& data, const char* key);

}  // namespace ledger
