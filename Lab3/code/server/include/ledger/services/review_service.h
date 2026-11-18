#pragma once

#include <cstdint>

#include "ledger/common/json.h"
#include "ledger/services/entry_service.h"

namespace ledger {

class ReviewService {
 public:
  ReviewService(Database& db, Repository& repo, LedgerService& ledgers, EntryService& entries)
      : db_(db), repo_(repo), ledgers_(ledgers), entries_(entries) {}

  Json approve(const SessionContext& context, const Json& data);
  Json reject(const SessionContext& context, const Json& data);
  Json void_entry(const SessionContext& context, const Json& data);
  Json request_correction(const SessionContext& context, const Json& data);
  Json approve_correction(const SessionContext& context, const Json& data);
  Json reject_correction(const SessionContext& context, const Json& data);
  Json list_corrections(const SessionContext& context, const Json& data);

 private:
  Entry require_approved_entry(std::int64_t entry_id, std::int64_t user_id);
  Database& db_;
  Repository& repo_;
  LedgerService& ledgers_;
  EntryService& entries_;
};

}  // namespace ledger
