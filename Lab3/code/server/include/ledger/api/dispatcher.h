#pragma once

#include <string>

#include "ledger/common/json.h"
#include "ledger/services/auth_service.h"
#include "ledger/services/entry_service.h"
#include "ledger/services/ledger_service.h"
#include "ledger/services/report_service.h"
#include "ledger/services/review_service.h"

namespace ledger {

// 把 JSON 请求路由到服务层；鉴权、错误码与响应格式都在这里统一处理。
class Dispatcher {
 public:
  Dispatcher(Database& db, Repository& repo)
      : repo_(repo),
        auth_(db, repo),
        ledgers_(db, repo),
        entries_(db, repo, ledgers_),
        reviews_(db, repo, ledgers_, entries_),
        reports_(db, repo, ledgers_) {}

  Json handle(const Json& request);

 private:
  Json dispatch_authenticated(const SessionContext& context, const std::string& action,
                              const Json& data);
  Repository& repo_;
  AuthService auth_;
  LedgerService ledgers_;
  EntryService entries_;
  ReviewService reviews_;
  ReportService reports_;
};

}  // namespace ledger
