#include "ledger/services/ledger_service.h"

#include <algorithm>
#include <set>
#include <string>

#include "ledger/common/errors.h"
#include "ledger/common/random.h"
#include "ledger/common/time.h"
#include "ledger/domain/permissions.h"

namespace ledger {
namespace {

Json ledger_json(const Ledger& ledger) {
  return Json{{"id", ledger.id},
              {"name", ledger.name},
              {"created_by", ledger.created_by},
              {"created_at", ledger.created_at},
              {"created_time", format_local_datetime(ledger.created_at)}};
}

std::set<Role> parse_roles(const Json& data) {
  if (!data.contains("roles") || !data["roles"].is_array() || data["roles"].empty()) {
    throw validation_error("roles must be a non-empty array");
  }
  std::set<Role> roles;
  for (const auto& item : data["roles"]) {
    if (!item.is_string()) throw validation_error("role must be a string");
    const std::string role = item.get<std::string>();
    if (role == "ADMIN") roles.insert(Role::ADMIN);
    else if (role == "REVIEWER") roles.insert(Role::REVIEWER);
    else if (role == "MEMBER") roles.insert(Role::MEMBER);
    else throw validation_error("unknown role: " + role);
  }
  return roles;
}

Json roles_json(const std::set<Role>& roles) {
  Json result = Json::array();
  for (const Role role : roles) result.push_back(to_string(role));
  return result;
}

void withdraw_pending_entries(Database& db, std::int64_t membership_id, std::int64_t now) {
  Statement stmt(db,
                 "UPDATE entries SET status = 'WITHDRAWN', version = version + 1, updated_at = ? "
                 "WHERE submitter_id = ? AND status IN ('PENDING', 'REJECTED')");
  stmt.bind(1, now).bind(2, membership_id);
  stmt.step();
}

}  // namespace

Membership LedgerService::require_membership(std::int64_t ledger_id, std::int64_t user_id) {
  auto membership = repo_.find_membership(ledger_id, user_id);
  if (!membership || membership->status != MembershipStatus::ACTIVE) {
    throw forbidden("you are not an active member of this ledger");
  }
  return *membership;
}

Membership LedgerService::require_admin_membership(std::int64_t ledger_id, std::int64_t user_id) {
  Membership membership = require_membership(ledger_id, user_id);
  require_admin(membership);
  return membership;
}

Json LedgerService::create_ledger(const SessionContext& context, const Json& data) {
  const std::string name = require_string(data, "name", "ledger name");
  if (name.size() > 60) throw validation_error("ledger name is too long");
  const std::int64_t now = now_epoch();
  Transaction tx(db_);
  const std::int64_t ledger_id = repo_.insert_ledger(name, context.user.id, now);
  std::set<Role> roles{Role::ADMIN};
  const std::int64_t membership_id =
      repo_.insert_membership(ledger_id, context.user.id, roles, MembershipStatus::ACTIVE, now);
  const char* expense_categories[] = {"Food", "Transport", "Lodging", "Tickets", "Shopping", "Other"};
  for (const char* category : expense_categories) {
    repo_.insert_category(ledger_id, category, EntryType::EXPENSE);
  }
  repo_.insert_category(ledger_id, "Income", EntryType::INCOME);
  repo_.insert_log(ledger_id, context.user.id, "LEDGER_CREATE", "ledger", ledger_id, "SUCCESS",
                   "created ledger " + name, now);
  tx.commit();

  auto membership = repo_.find_membership_by_id(membership_id);
  auto ledger = repo_.find_ledger(ledger_id);
  return Json{{"ledger", ledger_json(*ledger)},
              {"membership", membership_json(*membership, context.user.username, context.user.email)}};
}

Json LedgerService::list_ledgers(const SessionContext& context) {
  Json result = Json::array();
  const std::string month = today_local().substr(0, 7);
  for (const auto& ledger : repo_.list_ledgers_for_user(context.user.id)) {
    auto membership = repo_.find_membership(ledger.id, context.user.id);
    if (!membership) continue;
    int active_members = 0;
    for (const auto& member : repo_.list_member_rows(ledger.id)) {
      if (member.membership.status == MembershipStatus::ACTIVE) ++active_members;
    }
    const std::int64_t expense = repo_.sum_approved(
        ledger.id, EntryType::EXPENSE, month + "-01", month + "-31");
    result.push_back(Json{{"id", ledger.id},
                          {"name", ledger.name},
                          {"created_at", ledger.created_at},
                          {"created_time", format_local_datetime(ledger.created_at)},
                          {"roles", roles_json(membership->roles)},
                          {"member_count", active_members},
                          {"month_expense", Money::from_cents(expense).to_string()}});
  }
  return Json{{"ledgers", result}};
}

Json LedgerService::get_ledger(const SessionContext& context, const Json& data) {
  const std::int64_t ledger_id = require_int(data, "ledger_id", "ledger_id");
  Membership membership = require_membership(ledger_id, context.user.id);
  auto ledger = repo_.find_ledger(ledger_id);
  if (!ledger) throw not_found("ledger not found");
  return Json{{"ledger", ledger_json(*ledger)},
              {"roles", roles_json(membership.roles)},
              {"membership_id", membership.id}};
}

Json LedgerService::list_members(const SessionContext& context, const Json& data) {
  const std::int64_t ledger_id = require_int(data, "ledger_id", "ledger_id");
  Membership self = require_membership(ledger_id, context.user.id);
  Json members = Json::array();
  for (const auto& row : repo_.list_member_rows(ledger_id)) {
    members.push_back(membership_json(row.membership, row.username, row.email));
  }
  Json invitations = Json::array();
  if (is_admin(self)) {
    for (const auto& invitation : repo_.list_invitations(ledger_id)) {
      Json item{{"id", invitation.id},
                {"code", invitation.code},
                {"expires_at", invitation.expires_at},
                {"status", to_string(invitation.status)},
                {"created_at", invitation.created_at}};
      if (invitation.used_by) item["used_by"] = *invitation.used_by;
      invitations.push_back(item);
    }
  }
  return Json{{"members", members}, {"invitations", invitations}};
}

Json LedgerService::list_categories(const SessionContext& context, const Json& data) {
  const std::int64_t ledger_id = require_int(data, "ledger_id", "ledger_id");
  require_membership(ledger_id, context.user.id);
  Json categories = Json::array();
  for (const auto& category : repo_.list_categories(ledger_id)) {
    categories.push_back(Json{{"id", category.id},
                              {"name", category.name},
                              {"type", to_string(category.type)}});
  }
  return Json{{"categories", categories}};
}

Json LedgerService::create_invitation(const SessionContext& context, const Json& data) {
  const std::int64_t ledger_id = require_int(data, "ledger_id", "ledger_id");
  Membership admin = require_admin_membership(ledger_id, context.user.id);
  const std::int64_t now = now_epoch();
  const std::int64_t expires_at = add_hours(now, 24);
  std::string code = random_invite_code();
  while (repo_.find_invitation_by_code(code)) code = random_invite_code();
  const std::int64_t invitation_id =
      repo_.insert_invitation(ledger_id, code, admin.id, expires_at, now);
  repo_.insert_log(ledger_id, context.user.id, "INVITATION_CREATE", "invitation", invitation_id,
                   "SUCCESS", "code " + code, now);
  return Json{{"code", code},
              {"invitation_id", invitation_id},
              {"expires_at", expires_at},
              {"expires_in", 24 * 3600}};
}

Json LedgerService::list_invitations(const SessionContext& context, const Json& data) {
  const std::int64_t ledger_id = require_int(data, "ledger_id", "ledger_id");
  require_admin_membership(ledger_id, context.user.id);
  Json result = Json::array();
  for (const auto& invitation : repo_.list_invitations(ledger_id)) {
    result.push_back(Json{{"id", invitation.id},
                          {"code", invitation.code},
                          {"expires_at", invitation.expires_at},
                          {"status", to_string(invitation.status)},
                          {"created_at", invitation.created_at}});
  }
  return Json{{"invitations", result}};
}

Json LedgerService::revoke_invitation(const SessionContext& context, const Json& data) {
  const std::int64_t ledger_id = require_int(data, "ledger_id", "ledger_id");
  const std::int64_t invitation_id = require_int(data, "invitation_id", "invitation_id");
  require_admin_membership(ledger_id, context.user.id);
  if (!repo_.revoke_invitation(ledger_id, invitation_id)) {
    throw conflict("invitation is not revocable");
  }
  repo_.insert_log(ledger_id, context.user.id, "INVITATION_REVOKE", "invitation", invitation_id,
                   "SUCCESS", "", now_epoch());
  return Json{{"revoked", true}};
}

Json LedgerService::join_ledger(const SessionContext& context, const Json& data) {
  const std::string code = require_string(data, "code", "invitation code");
  auto invitation = repo_.find_invitation_by_code(code);
  if (!invitation) throw AppError("INVITE_INVALID", "invitation code is invalid or expired");
  const std::int64_t now = now_epoch();
  if (invitation->status != InvitationStatus::UNUSED || invitation->expires_at <= now) {
    throw AppError("INVITE_INVALID", "invitation code is invalid or expired");
  }
  auto existing = repo_.find_membership(invitation->ledger_id, context.user.id);
  if (existing && existing->status == MembershipStatus::ACTIVE) {
    throw conflict("you are already a member of this ledger");
  }

  Transaction tx(db_);
  std::int64_t membership_id = 0;
  if (existing) {
    repo_.update_membership_status(existing->id, MembershipStatus::ACTIVE);
    repo_.update_membership_roles(existing->id, {Role::MEMBER});
    membership_id = existing->id;
  } else {
    membership_id = repo_.insert_membership(invitation->ledger_id, context.user.id,
                                            {Role::MEMBER}, MembershipStatus::ACTIVE, now);
  }
  if (!repo_.mark_invitation_used(invitation->id, membership_id, now)) {
    throw AppError("INVITE_INVALID", "invitation code has already been used");
  }
  repo_.insert_log(invitation->ledger_id, context.user.id, "MEMBER_JOIN", "membership",
                   membership_id, "SUCCESS", "code " + code, now);
  tx.commit();

  auto membership = repo_.find_membership_by_id(membership_id);
  auto ledger = repo_.find_ledger(invitation->ledger_id);
  return Json{{"ledger", ledger_json(*ledger)},
              {"membership", membership_json(*membership, context.user.username, context.user.email)}};
}

Json LedgerService::set_roles(const SessionContext& context, const Json& data) {
  const std::int64_t ledger_id = require_int(data, "ledger_id", "ledger_id");
  const std::int64_t membership_id = require_int(data, "membership_id", "membership_id");
  const std::set<Role> roles = parse_roles(data);
  Membership admin = require_admin_membership(ledger_id, context.user.id);
  auto target = repo_.find_membership_by_id(membership_id);
  if (!target || target->ledger_id != ledger_id) throw not_found("membership not found");
  if (target->status != MembershipStatus::ACTIVE) throw conflict("member is not active");

  const bool was_admin = has_role(target->roles, Role::ADMIN);
  const bool will_admin = has_role(roles, Role::ADMIN);
  if (was_admin && !will_admin && repo_.count_active_admins(ledger_id) <= 1) {
    throw conflict("ledger must keep at least one administrator");
  }
  repo_.update_membership_roles(membership_id, roles);
  repo_.insert_log(ledger_id, context.user.id, "ROLE_UPDATE", "membership", membership_id,
                   "SUCCESS", "roles=" + roles_to_string(roles), now_epoch());
  auto updated = repo_.find_membership_by_id(membership_id);
  return Json{{"membership", membership_json(*updated, "", "")}};
}

Json LedgerService::remove_member(const SessionContext& context, const Json& data) {
  const std::int64_t ledger_id = require_int(data, "ledger_id", "ledger_id");
  const std::int64_t membership_id = require_int(data, "membership_id", "membership_id");
  Membership admin = require_admin_membership(ledger_id, context.user.id);
  if (membership_id == admin.id) throw conflict("use leave instead of removing yourself");
  auto target = repo_.find_membership_by_id(membership_id);
  if (!target || target->ledger_id != ledger_id) throw not_found("membership not found");
  if (target->status != MembershipStatus::ACTIVE) throw conflict("member is not active");
  if (has_role(target->roles, Role::ADMIN) && repo_.count_active_admins(ledger_id) <= 1) {
    throw conflict("ledger must keep at least one administrator");
  }
  const std::int64_t now = now_epoch();
  Transaction tx(db_);
  repo_.update_membership_status(membership_id, MembershipStatus::REMOVED);
  withdraw_pending_entries(db_, membership_id, now);
  repo_.insert_log(ledger_id, context.user.id, "MEMBER_REMOVE", "membership", membership_id,
                   "SUCCESS", "", now);
  tx.commit();
  return Json{{"removed", true}};
}

Json LedgerService::leave_ledger(const SessionContext& context, const Json& data) {
  const std::int64_t ledger_id = require_int(data, "ledger_id", "ledger_id");
  Membership self = require_membership(ledger_id, context.user.id);
  if (has_role(self.roles, Role::ADMIN) && repo_.count_active_admins(ledger_id) <= 1) {
    throw conflict("the last administrator cannot leave the ledger");
  }
  const std::int64_t now = now_epoch();
  Transaction tx(db_);
  repo_.update_membership_status(self.id, MembershipStatus::LEFT);
  withdraw_pending_entries(db_, self.id, now);
  repo_.insert_log(ledger_id, context.user.id, "MEMBER_LEAVE", "membership", self.id, "SUCCESS",
                   "", now);
  tx.commit();
  return Json{{"left", true}};
}

}  // namespace ledger
