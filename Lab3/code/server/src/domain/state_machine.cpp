#include "ledger/domain/state_machine.h"

#include "ledger/common/errors.h"

namespace ledger {

bool is_terminal(EntryStatus status) {
  return status == EntryStatus::WITHDRAWN || status == EntryStatus::CORRECTED ||
         status == EntryStatus::VOIDED;
}

bool can_transition(EntryStatus from, EntryStatus to) {
  switch (from) {
    case EntryStatus::PENDING:
      return to == EntryStatus::APPROVED || to == EntryStatus::REJECTED ||
             to == EntryStatus::WITHDRAWN;
    case EntryStatus::REJECTED:
      return to == EntryStatus::PENDING;
    case EntryStatus::APPROVED:
      return to == EntryStatus::CORRECTED || to == EntryStatus::VOIDED;
    case EntryStatus::WITHDRAWN:
    case EntryStatus::CORRECTED:
    case EntryStatus::VOIDED:
      return false;
  }
  return false;
}

void assert_transition(EntryStatus from, EntryStatus to) {
  if (!can_transition(from, to)) {
    throw conflict("illegal transition from " + to_string(from) + " to " + to_string(to));
  }
}

}  // namespace ledger
