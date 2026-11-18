#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "ledger/common/json.h"
#include "ledger/services/auth_service.h"
#include "ledger/services/ledger_service.h"

namespace ledger {

class EntryService {
 public:
  EntryService(Database& db, Repository& repo, LedgerService& ledgers)
      : db_(db), repo_(repo), ledgers_(ledgers) {}

  Json create_entry(const SessionContext& context, const Json& data);
  Json update_entry(const SessionContext& context, const Json& data);
  Json withdraw_entry(const SessionContext& context, const Json& data);
  Json get_entry(const SessionContext& context, const Json& data);
  // 把客户端的录入草稿校验并规范化为可存储的 JSON（更正申请使用）。
  Json normalize_draft(const SessionContext& context, const Json& data);

  Json shares_json(std::int64_t entry_id);

 private:
  struct Draft {
    std::int64_t ledger_id = 0;
    EntryType type = EntryType::EXPENSE;
    std::int64_t category_id = 0;
    Money amount;
    std::string business_date;
    std::int64_t payer_id = 0;
    SplitMode split_mode = SplitMode::AVERAGE;
    std::string note;
    std::string request_key;
    std::vector<std::pair<std::int64_t, Money>> shares;
  };

  Draft build_draft(const SessionContext& context, const Json& data, bool require_request_key);
  void validate_member(std::int64_t ledger_id, std::int64_t membership_id,
                       const std::string& field);
  Json entry_payload(const Entry& entry, bool idempotent, bool duplicate_hint);
  Database& db_;
  Repository& repo_;
  LedgerService& ledgers_;
};

}  // namespace ledger
