#include "ledger/repo/repository.h"

#include <algorithm>
#include <tuple>

#include <set>

#include <string>

#include <utility>

#include <vector>

#include "ledger/common/errors.h"

namespace ledger {
namespace {

std::optional<std::int64_t> optional_int(const Statement& stmt, int column) {
  if (stmt.is_null(column)) return std::nullopt;
  return stmt.as_int64(column);
}

User read_user(Statement& stmt) {
  User user;
  user.id = stmt.as_int64(0);
  user.username = stmt.as_text(1);
  user.email = stmt.as_text(2);
  user.password_hash = stmt.as_text(3);
  user.email_verified = stmt.as_int(4) != 0;
  user.created_at = stmt.as_int64(5);
  return user;
}

Membership read_membership(Statement& stmt) {
  Membership membership;
  membership.id = stmt.as_int64(0);
  membership.ledger_id = stmt.as_int64(1);
  membership.user_id = stmt.as_int64(2);
  membership.roles = roles_from_string(stmt.as_text(3));
  membership.status = membership_status_from_string(stmt.as_text(4));
  membership.joined_at = stmt.as_int64(5);
  return membership;
}

Entry read_entry(Statement& stmt, int base = 0) {
  Entry entry;
  entry.id = stmt.as_int64(base + 0);
  entry.ledger_id = stmt.as_int64(base + 1);
  entry.type = entry_type_from_string(stmt.as_text(base + 2));
  entry.category_id = stmt.as_int64(base + 3);
  entry.amount = Money::from_cents(stmt.as_int64(base + 4));
  entry.business_date = stmt.as_text(base + 5);
  entry.payer_id = stmt.as_int64(base + 6);
  entry.submitter_id = stmt.as_int64(base + 7);
  entry.split_mode = split_mode_from_string(stmt.as_text(base + 8));
  entry.status = entry_status_from_string(stmt.as_text(base + 9));
  entry.request_key = stmt.as_text(base + 10);
  entry.version = stmt.as_int(base + 11);
  entry.note = stmt.as_text(base + 12);
  entry.reviewer_id = optional_int(stmt, base + 13);
  entry.reviewed_at = optional_int(stmt, base + 14);
  entry.reject_reason = stmt.as_text(base + 15);
  entry.void_reason = stmt.as_text(base + 16);
  entry.voided_by = optional_int(stmt, base + 17);
  entry.voided_at = optional_int(stmt, base + 18);
  entry.original_entry_id = optional_int(stmt, base + 19);
  entry.correction_id = optional_int(stmt, base + 20);
  entry.created_at = stmt.as_int64(base + 21);
  entry.updated_at = stmt.as_int64(base + 22);
  return entry;
}

Invitation read_invitation(Statement& stmt) {
  Invitation invitation;
  invitation.id = stmt.as_int64(0);
  invitation.ledger_id = stmt.as_int64(1);
  invitation.code = stmt.as_text(2);
  invitation.created_by = stmt.as_int64(3);
  invitation.expires_at = stmt.as_int64(4);
  invitation.status = invitation_status_from_string(stmt.as_text(5));
  invitation.used_by = optional_int(stmt, 6);
  invitation.used_at = optional_int(stmt, 7);
  invitation.created_at = stmt.as_int64(8);
  return invitation;
}

}  // namespace

// ---------------------------------------------------------------- users
std::optional<User> Repository::find_user_by_username(const std::string& username) {
  Statement stmt(db_, "SELECT id, username, email, password_hash, email_verified, created_at "
                      "FROM users WHERE username = ?");
  stmt.bind(1, username);
  if (!stmt.step()) return std::nullopt;
  return read_user(stmt);
}

std::optional<User> Repository::find_user_by_email(const std::string& email) {
  Statement stmt(db_, "SELECT id, username, email, password_hash, email_verified, created_at "
                      "FROM users WHERE email = ?");
  stmt.bind(1, email);
  if (!stmt.step()) return std::nullopt;
  return read_user(stmt);
}

std::optional<User> Repository::find_user_by_id(std::int64_t user_id) {
  Statement stmt(db_, "SELECT id, username, email, password_hash, email_verified, created_at "
                      "FROM users WHERE id = ?");
  stmt.bind(1, user_id);
  if (!stmt.step()) return std::nullopt;
  return read_user(stmt);
}

std::int64_t Repository::insert_user(const std::string& username, const std::string& email,
                                     const std::string& password_hash, std::int64_t now) {
  Statement stmt(db_, "INSERT INTO users(username, email, password_hash, email_verified, "
                      "created_at) VALUES (?, ?, ?, 0, ?)");
  stmt.bind(1, username).bind(2, email).bind(3, password_hash).bind(4, now);
  stmt.step();
  return db_.last_insert_id();
}

void Repository::set_email_verified(std::int64_t user_id) {
  Statement stmt(db_, "UPDATE users SET email_verified = 1 WHERE id = ?");
  stmt.bind(1, user_id);
  stmt.step();
}

void Repository::update_password(std::int64_t user_id, const std::string& password_hash) {
  Statement stmt(db_, "UPDATE users SET password_hash = ? WHERE id = ?");
  stmt.bind(1, password_hash).bind(2, user_id);
  stmt.step();
}

void Repository::insert_code(const std::string& email, const std::string& code_hash,
                             const std::string& purpose, std::int64_t expires_at,
                             std::int64_t now) {
  Statement stmt(db_, "INSERT INTO verification_codes(email, code_hash, purpose, expires_at, "
                      "created_at) VALUES (?, ?, ?, ?, ?)");
  stmt.bind(1, email).bind(2, code_hash).bind(3, purpose).bind(4, expires_at).bind(5, now);
  stmt.step();
}

std::optional<std::pair<std::int64_t, std::string>> Repository::find_latest_code(
    const std::string& email, const std::string& purpose, std::int64_t now) {
  Statement stmt(db_, "SELECT id, code_hash FROM verification_codes WHERE email = ? AND "
                      "purpose = ? AND used_at IS NULL AND expires_at > ? "
                      "ORDER BY created_at DESC LIMIT 1");
  stmt.bind(1, email).bind(2, purpose).bind(3, now);
  if (!stmt.step()) return std::nullopt;
  return std::make_pair(stmt.as_int64(0), stmt.as_text(1));
}

void Repository::mark_code_used(std::int64_t code_id, std::int64_t now) {
  Statement stmt(db_, "UPDATE verification_codes SET used_at = ? WHERE id = ?");
  stmt.bind(1, now).bind(2, code_id);
  stmt.step();
}

void Repository::insert_session(const std::string& token, std::int64_t user_id,
                                std::int64_t now, std::int64_t expires_at) {
  Statement stmt(db_, "INSERT INTO sessions(token, user_id, last_active_at, expires_at) "
                      "VALUES (?, ?, ?, ?)");
  stmt.bind(1, token).bind(2, user_id).bind(3, now).bind(4, expires_at);
  stmt.step();
}

std::optional<Session> Repository::find_session(const std::string& token) {
  Statement stmt(db_, "SELECT token, user_id, last_active_at, expires_at FROM sessions "
                      "WHERE token = ?");
  stmt.bind(1, token);
  if (!stmt.step()) return std::nullopt;
  Session session;
  session.token = stmt.as_text(0);
  session.user_id = stmt.as_int64(1);
  session.last_active_at = stmt.as_int64(2);
  session.expires_at = stmt.as_int64(3);
  return session;
}

void Repository::touch_session(const std::string& token, std::int64_t now,
                               std::int64_t expires_at) {
  Statement stmt(db_, "UPDATE sessions SET last_active_at = ?, expires_at = ? WHERE token = ?");
  stmt.bind(1, now).bind(2, expires_at).bind(3, token);
  stmt.step();
}

void Repository::delete_session(const std::string& token) {
  Statement stmt(db_, "DELETE FROM sessions WHERE token = ?");
  stmt.bind(1, token);
  stmt.step();
}

// ---------------------------------------------------------------- ledgers
std::int64_t Repository::insert_ledger(const std::string& name, std::int64_t created_by,
                                       std::int64_t now) {
  Statement stmt(db_, "INSERT INTO ledgers(name, created_by, created_at) VALUES (?, ?, ?)");
  stmt.bind(1, name).bind(2, created_by).bind(3, now);
  stmt.step();
  return db_.last_insert_id();
}

std::optional<Ledger> Repository::find_ledger(std::int64_t ledger_id) {
  Statement stmt(db_, "SELECT id, name, created_by, created_at FROM ledgers WHERE id = ?");
  stmt.bind(1, ledger_id);
  if (!stmt.step()) return std::nullopt;
  Ledger ledger;
  ledger.id = stmt.as_int64(0);
  ledger.name = stmt.as_text(1);
  ledger.created_by = stmt.as_int64(2);
  ledger.created_at = stmt.as_int64(3);
  return ledger;
}

std::vector<Ledger> Repository::list_ledgers_for_user(std::int64_t user_id) {
  Statement stmt(db_, "SELECT l.id, l.name, l.created_by, l.created_at FROM ledgers l "
                      "JOIN memberships m ON m.ledger_id = l.id "
                      "WHERE m.user_id = ? AND m.status = 'ACTIVE' ORDER BY l.id");
  stmt.bind(1, user_id);
  std::vector<Ledger> result;
  while (stmt.step()) {
    Ledger ledger;
    ledger.id = stmt.as_int64(0);
    ledger.name = stmt.as_text(1);
    ledger.created_by = stmt.as_int64(2);
    ledger.created_at = stmt.as_int64(3);
    result.push_back(ledger);
  }
  return result;
}

std::int64_t Repository::insert_membership(std::int64_t ledger_id, std::int64_t user_id,
                                           const std::set<Role>& roles, MembershipStatus status,
                                           std::int64_t joined_at) {
  Statement stmt(db_, "INSERT INTO memberships(ledger_id, user_id, roles, status, joined_at) "
                      "VALUES (?, ?, ?, ?, ?)");
  stmt.bind(1, ledger_id).bind(2, user_id).bind(3, roles_to_string(roles))
      .bind(4, to_string(status)).bind(5, joined_at);
  stmt.step();
  return db_.last_insert_id();
}

std::optional<Membership> Repository::find_membership(std::int64_t ledger_id,
                                                      std::int64_t user_id) {
  Statement stmt(db_, "SELECT id, ledger_id, user_id, roles, status, joined_at FROM memberships "
                      "WHERE ledger_id = ? AND user_id = ?");
  stmt.bind(1, ledger_id).bind(2, user_id);
  if (!stmt.step()) return std::nullopt;
  return read_membership(stmt);
}

std::optional<Membership> Repository::find_membership_by_id(std::int64_t membership_id) {
  Statement stmt(db_, "SELECT id, ledger_id, user_id, roles, status, joined_at FROM memberships "
                      "WHERE id = ?");
  stmt.bind(1, membership_id);
  if (!stmt.step()) return std::nullopt;
  return read_membership(stmt);
}

std::vector<MemberRow> Repository::list_member_rows(std::int64_t ledger_id) {
  Statement stmt(db_, "SELECT m.id, m.ledger_id, m.user_id, m.roles, m.status, m.joined_at, "
                      "u.username, u.email FROM memberships m JOIN users u ON u.id = m.user_id "
                      "WHERE m.ledger_id = ? ORDER BY m.joined_at, m.id");
  stmt.bind(1, ledger_id);
  std::vector<MemberRow> result;
  while (stmt.step()) {
    MemberRow row;
    row.membership = read_membership(stmt);
    row.username = stmt.as_text(6);
    row.email = stmt.as_text(7);
    result.push_back(row);
  }
  return result;
}

void Repository::update_membership_roles(std::int64_t membership_id,
                                         const std::set<Role>& roles) {
  Statement stmt(db_, "UPDATE memberships SET roles = ? WHERE id = ?");
  stmt.bind(1, roles_to_string(roles)).bind(2, membership_id);
  stmt.step();
}

void Repository::update_membership_status(std::int64_t membership_id, MembershipStatus status) {
  Statement stmt(db_, "UPDATE memberships SET status = ? WHERE id = ?");
  stmt.bind(1, to_string(status)).bind(2, membership_id);
  stmt.step();
}

int Repository::count_active_admins(std::int64_t ledger_id) {
  Statement stmt(db_, "SELECT COUNT(*) FROM memberships WHERE ledger_id = ? AND status = 'ACTIVE' "
                      "AND roles LIKE '%ADMIN%'");
  stmt.bind(1, ledger_id);
  stmt.step();
  return stmt.as_int(0);
}

std::vector<std::int64_t> Repository::list_active_member_ids(std::int64_t ledger_id) {
  Statement stmt(db_, "SELECT id FROM memberships WHERE ledger_id = ? AND status = 'ACTIVE' "
                      "ORDER BY joined_at, id");
  stmt.bind(1, ledger_id);
  std::vector<std::int64_t> result;
  while (stmt.step()) result.push_back(stmt.as_int64(0));
  return result;
}

std::int64_t Repository::insert_invitation(std::int64_t ledger_id, const std::string& code,
                                           std::int64_t created_by, std::int64_t expires_at,
                                           std::int64_t now) {
  Statement stmt(db_, "INSERT INTO invitations(ledger_id, code, created_by, expires_at, status, "
                      "created_at) VALUES (?, ?, ?, ?, 'UNUSED', ?)");
  stmt.bind(1, ledger_id).bind(2, code).bind(3, created_by).bind(4, expires_at).bind(5, now);
  stmt.step();
  return db_.last_insert_id();
}

std::optional<Invitation> Repository::find_invitation_by_code(const std::string& code) {
  Statement stmt(db_, "SELECT id, ledger_id, code, created_by, expires_at, status, used_by, "
                      "used_at, created_at FROM invitations WHERE code = ?");
  stmt.bind(1, code);
  if (!stmt.step()) return std::nullopt;
  return read_invitation(stmt);
}

bool Repository::mark_invitation_used(std::int64_t invitation_id, std::int64_t membership_id,
                                      std::int64_t now) {
  Statement stmt(db_, "UPDATE invitations SET status = 'USED', used_by = ?, used_at = ? "
                      "WHERE id = ? AND status = 'UNUSED' AND expires_at > ?");
  stmt.bind(1, membership_id).bind(2, now).bind(3, invitation_id).bind(4, now);
  stmt.step();
  return db_.changes() == 1;
}

bool Repository::revoke_invitation(std::int64_t ledger_id, std::int64_t invitation_id) {
  Statement stmt(db_, "UPDATE invitations SET status = 'REVOKED' "
                      "WHERE id = ? AND ledger_id = ? AND status = 'UNUSED'");
  stmt.bind(1, invitation_id).bind(2, ledger_id);
  stmt.step();
  return db_.changes() == 1;
}

std::vector<Invitation> Repository::list_invitations(std::int64_t ledger_id) {
  Statement stmt(db_, "SELECT id, ledger_id, code, created_by, expires_at, status, used_by, "
                      "used_at, created_at FROM invitations WHERE ledger_id = ? "
                      "ORDER BY created_at DESC");
  stmt.bind(1, ledger_id);
  std::vector<Invitation> result;
  while (stmt.step()) result.push_back(read_invitation(stmt));
  return result;
}

void Repository::insert_category(std::int64_t ledger_id, const std::string& name,
                                 EntryType type) {
  Statement stmt(db_, "INSERT OR IGNORE INTO categories(ledger_id, name, type) VALUES (?, ?, ?)");
  stmt.bind(1, ledger_id).bind(2, name).bind(3, to_string(type));
  stmt.step();
}

std::vector<Category> Repository::list_categories(std::int64_t ledger_id) {
  Statement stmt(db_, "SELECT id, ledger_id, name, type FROM categories WHERE ledger_id = ? "
                      "ORDER BY id");
  stmt.bind(1, ledger_id);
  std::vector<Category> result;
  while (stmt.step()) {
    Category category;
    category.id = stmt.as_int64(0);
    category.ledger_id = stmt.as_int64(1);
    category.name = stmt.as_text(2);
    category.type = entry_type_from_string(stmt.as_text(3));
    result.push_back(category);
  }
  return result;
}

std::optional<Category> Repository::find_category(std::int64_t category_id) {
  Statement stmt(db_, "SELECT id, ledger_id, name, type FROM categories WHERE id = ?");
  stmt.bind(1, category_id);
  if (!stmt.step()) return std::nullopt;
  Category category;
  category.id = stmt.as_int64(0);
  category.ledger_id = stmt.as_int64(1);
  category.name = stmt.as_text(2);
  category.type = entry_type_from_string(stmt.as_text(3));
  return category;
}

std::optional<Category> Repository::find_category_by_name(std::int64_t ledger_id,
                                                          const std::string& name,
                                                          EntryType type) {
  Statement stmt(db_, "SELECT id, ledger_id, name, type FROM categories WHERE ledger_id = ? "
                      "AND name = ? AND type = ?");
  stmt.bind(1, ledger_id).bind(2, name).bind(3, to_string(type));
  if (!stmt.step()) return std::nullopt;
  Category category;
  category.id = stmt.as_int64(0);
  category.ledger_id = stmt.as_int64(1);
  category.name = stmt.as_text(2);
  category.type = entry_type_from_string(stmt.as_text(3));
  return category;
}

}  // namespace ledger
