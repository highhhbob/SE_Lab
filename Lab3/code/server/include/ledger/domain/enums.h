#pragma once

#include <set>
#include <string>

namespace ledger {

enum class Role { MEMBER = 0, REVIEWER = 1, ADMIN = 2 };
enum class MembershipStatus { ACTIVE, LEFT, REMOVED };
enum class InvitationStatus { UNUSED, USED, REVOKED, EXPIRED };
enum class EntryType { INCOME, EXPENSE };
enum class EntryStatus { PENDING, APPROVED, REJECTED, WITHDRAWN, CORRECTED, VOIDED };
enum class SplitMode { AVERAGE, CUSTOM };
enum class CorrectionStatus { PENDING, APPROVED, REJECTED };
enum class SettlementStatus { CONFIRMED };
enum class LineKind { NORMAL, ADJUSTMENT };

std::string to_string(Role value);
std::string to_string(MembershipStatus value);
std::string to_string(InvitationStatus value);
std::string to_string(EntryType value);
std::string to_string(EntryStatus value);
std::string to_string(SplitMode value);
std::string to_string(CorrectionStatus value);
std::string to_string(LineKind value);

EntryType entry_type_from_string(const std::string& text);
EntryStatus entry_status_from_string(const std::string& text);
SplitMode split_mode_from_string(const std::string& text);
MembershipStatus membership_status_from_string(const std::string& text);
InvitationStatus invitation_status_from_string(const std::string& text);
CorrectionStatus correction_status_from_string(const std::string& text);

std::set<Role> roles_from_string(const std::string& text);
std::string roles_to_string(const std::set<Role>& roles);
bool has_role(const std::set<Role>& roles, Role role);

}  // namespace ledger
