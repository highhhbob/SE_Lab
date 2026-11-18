#pragma once

#include "ledger/domain/models.h"

namespace ledger {

bool is_admin(const Membership& membership);
bool can_review(const Membership& membership);
void require_active(const Membership& membership);
void require_admin(const Membership& membership);
void require_reviewer(const Membership& membership);

}  // namespace ledger
