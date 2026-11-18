#include "ledger/domain/permissions.h"

#include "ledger/common/errors.h"

namespace ledger {

bool is_admin(const Membership& membership) {
  return membership.status == MembershipStatus::ACTIVE && has_role(membership.roles, Role::ADMIN);
}

bool can_review(const Membership& membership) {
  return membership.status == MembershipStatus::ACTIVE &&
         has_role(membership.roles, Role::REVIEWER);
}

void require_active(const Membership& membership) {
  if (membership.status != MembershipStatus::ACTIVE) {
    throw forbidden("membership is not active");
  }
}

void require_admin(const Membership& membership) {
  require_active(membership);
  if (!has_role(membership.roles, Role::ADMIN)) {
    throw forbidden("administrator role required");
  }
}

void require_reviewer(const Membership& membership) {
  require_active(membership);
  if (!has_role(membership.roles, Role::REVIEWER)) {
    throw forbidden("reviewer role required");
  }
}

}  // namespace ledger
