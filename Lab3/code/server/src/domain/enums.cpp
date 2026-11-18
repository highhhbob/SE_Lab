#include "ledger/domain/enums.h"

#include <stdexcept>

#include <set>
#include <string>

namespace ledger {

std::string to_string(Role value) {
  switch (value) {
    case Role::MEMBER: return "MEMBER";
    case Role::REVIEWER: return "REVIEWER";
    case Role::ADMIN: return "ADMIN";
  }
  return "MEMBER";
}
std::string to_string(MembershipStatus value) {
  switch (value) {
    case MembershipStatus::ACTIVE: return "ACTIVE";
    case MembershipStatus::LEFT: return "LEFT";
    case MembershipStatus::REMOVED: return "REMOVED";
  }
  return "ACTIVE";
}
std::string to_string(InvitationStatus value) {
  switch (value) {
    case InvitationStatus::UNUSED: return "UNUSED";
    case InvitationStatus::USED: return "USED";
    case InvitationStatus::REVOKED: return "REVOKED";
    case InvitationStatus::EXPIRED: return "EXPIRED";
  }
  return "UNUSED";
}
std::string to_string(EntryType value) {
  return value == EntryType::INCOME ? "INCOME" : "EXPENSE";
}
std::string to_string(EntryStatus value) {
  switch (value) {
    case EntryStatus::PENDING: return "PENDING";
    case EntryStatus::APPROVED: return "APPROVED";
    case EntryStatus::REJECTED: return "REJECTED";
    case EntryStatus::WITHDRAWN: return "WITHDRAWN";
    case EntryStatus::CORRECTED: return "CORRECTED";
    case EntryStatus::VOIDED: return "VOIDED";
  }
  return "PENDING";
}
std::string to_string(SplitMode value) {
  return value == SplitMode::AVERAGE ? "AVERAGE" : "CUSTOM";
}
std::string to_string(CorrectionStatus value) {
  switch (value) {
    case CorrectionStatus::PENDING: return "PENDING";
    case CorrectionStatus::APPROVED: return "APPROVED";
    case CorrectionStatus::REJECTED: return "REJECTED";
  }
  return "PENDING";
}
std::string to_string(LineKind value) {
  return value == LineKind::NORMAL ? "NORMAL" : "ADJUSTMENT";
}

EntryType entry_type_from_string(const std::string& text) {
  if (text == "INCOME") return EntryType::INCOME;
  if (text == "EXPENSE") return EntryType::EXPENSE;
  throw std::invalid_argument("unknown entry type: " + text);
}
EntryStatus entry_status_from_string(const std::string& text) {
  if (text == "PENDING") return EntryStatus::PENDING;
  if (text == "APPROVED") return EntryStatus::APPROVED;
  if (text == "REJECTED") return EntryStatus::REJECTED;
  if (text == "WITHDRAWN") return EntryStatus::WITHDRAWN;
  if (text == "CORRECTED") return EntryStatus::CORRECTED;
  if (text == "VOIDED") return EntryStatus::VOIDED;
  throw std::invalid_argument("unknown entry status: " + text);
}
SplitMode split_mode_from_string(const std::string& text) {
  if (text == "AVERAGE") return SplitMode::AVERAGE;
  if (text == "CUSTOM") return SplitMode::CUSTOM;
  throw std::invalid_argument("unknown split mode: " + text);
}
MembershipStatus membership_status_from_string(const std::string& text) {
  if (text == "ACTIVE") return MembershipStatus::ACTIVE;
  if (text == "LEFT") return MembershipStatus::LEFT;
  if (text == "REMOVED") return MembershipStatus::REMOVED;
  throw std::invalid_argument("unknown membership status: " + text);
}
InvitationStatus invitation_status_from_string(const std::string& text) {
  if (text == "UNUSED") return InvitationStatus::UNUSED;
  if (text == "USED") return InvitationStatus::USED;
  if (text == "REVOKED") return InvitationStatus::REVOKED;
  if (text == "EXPIRED") return InvitationStatus::EXPIRED;
  throw std::invalid_argument("unknown invitation status: " + text);
}
CorrectionStatus correction_status_from_string(const std::string& text) {
  if (text == "PENDING") return CorrectionStatus::PENDING;
  if (text == "APPROVED") return CorrectionStatus::APPROVED;
  if (text == "REJECTED") return CorrectionStatus::REJECTED;
  throw std::invalid_argument("unknown correction status: " + text);
}

std::set<Role> roles_from_string(const std::string& text) {
  std::set<Role> roles;
  std::size_t start = 0;
  while (start <= text.size()) {
    const std::size_t comma = text.find(',', start);
    const std::string token = text.substr(start, comma == std::string::npos
                                                   ? std::string::npos
                                                   : comma - start);
    if (!token.empty()) {
      const std::string lowered = token;
      if (lowered == "MEMBER") roles.insert(Role::MEMBER);
      else if (lowered == "REVIEWER") roles.insert(Role::REVIEWER);
      else if (lowered == "ADMIN") roles.insert(Role::ADMIN);
    }
    if (comma == std::string::npos) break;
    start = comma + 1;
  }
  return roles;
}

std::string roles_to_string(const std::set<Role>& roles) {
  std::string result;
  for (const Role role : roles) {
    if (!result.empty()) result += ",";
    result += to_string(role);
  }
  return result;
}

bool has_role(const std::set<Role>& roles, Role role) {
  return roles.find(role) != roles.end();
}

}  // namespace ledger
