#pragma once

#include <cstdint>
#include <string>

#include "ledger/common/json.h"
#include "ledger/services/ledger_service.h"

namespace ledger {

class ReportService {
 public:
  ReportService(Database& db, Repository& repo, LedgerService& ledgers)
      : db_(db), repo_(repo), ledgers_(ledgers) {}

  Json list_entries(const SessionContext& context, const Json& data);
  Json review_queue(const SessionContext& context, const Json& data);
  Json stats(const SessionContext& context, const Json& data);
  Json set_budget(const SessionContext& context, const Json& data);
  Json list_budgets(const SessionContext& context, const Json& data);
  Json create_settlement(const SessionContext& context, const Json& data);
  Json list_settlements(const SessionContext& context, const Json& data);
  Json get_settlement(const SessionContext& context, const Json& data);
  Json list_logs(const SessionContext& context, const Json& data);

 private:
  Json settlement_detail(const Settlement& settlement);
  std::string username_of(std::int64_t membership_id);
  Database& db_;
  Repository& repo_;
  LedgerService& ledgers_;
};

}  // namespace ledger
