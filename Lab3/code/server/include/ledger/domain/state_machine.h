#pragma once

#include "ledger/domain/enums.h"

namespace ledger {

bool is_terminal(EntryStatus status);
bool can_transition(EntryStatus from, EntryStatus to);
// 非法迁移抛出 STATE_CONFLICT，并附带当前状态。
void assert_transition(EntryStatus from, EntryStatus to);

}  // namespace ledger
