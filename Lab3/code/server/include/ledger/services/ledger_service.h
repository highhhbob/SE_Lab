#pragma once

#include <cstdint>
#include <string>

#include "ledger/common/json.h"
#include "ledger/services/auth_service.h"
#include "ledger/services/service_util.h"

namespace ledger {

class LedgerService {
 public:
  LedgerService(Database& db, Repository& repo) : db_(db), repo_(repo) {}

  Json create_ledger(const SessionContext& context, const Json& data);
  Json list_ledgers(const SessionContext& context);
  Json get_ledger(const SessionContext& context, const Json& data);
  Json list_members(const SessionContext& context, const Json& data);
  Json list_categories(const SessionContext& context, const Json& data);

  Json create_invitation(const SessionContext& context, const Json& data);
  Json list_invitations(const SessionContext& context, const Json& data);
  Json revoke_invitation(const SessionContext& context, const Json& data);
  Json join_ledger(const SessionContext& context, const Json& data);

  Json set_roles(const SessionContext& context, const Json& data);
  Json remove_member(const SessionContext& context, const Json& data);
  Json leave_ledger(const SessionContext& context, const Json& data);

  Membership require_membership(std::int64_t ledger_id, std::int64_t user_id);
  Membership require_admin_membership(std::int64_t ledger_id, std::int64_t user_id);

 private:
  Database& db_;
  Repository& repo_;
};

}  // namespace ledger
