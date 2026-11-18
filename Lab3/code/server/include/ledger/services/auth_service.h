#pragma once

#include <cstdint>
#include <string>

#include "ledger/common/json.h"
#include "ledger/domain/models.h"
#include "ledger/repo/repository.h"

namespace ledger {

struct SessionContext {
  User user;
  Membership membership;  // 当前账本中的成员关系（可能为空）
  std::int64_t ledger_id = 0;
};

class AuthService {
 public:
  AuthService(Database& db, Repository& repo) : db_(db), repo_(repo) {}

  Json handle_register(const Json& data);
  Json handle_verify(const Json& data);
  Json handle_login(const Json& data);
  Json handle_logout(const std::string& token);
  Json handle_request_reset(const Json& data);
  Json handle_confirm_reset(const Json& data);

  // 校验会话令牌并延长有效期（30 分钟无操作失效）。
  SessionContext require_session(const std::string& token);

 private:
  Json reset_code_payload(const std::string& email, const std::string& purpose);
  Database& db_;
  Repository& repo_;
};

}  // namespace ledger
