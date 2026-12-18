#pragma once

#include <cstdint>
#include <optional>

#include <set>
#include <string>
#include <vector>

#include "ledger/db/database.h"
#include "ledger/domain/models.h"

namespace ledger {

struct EntryFilter {
  std::int64_t ledger_id = 0;
  std::optional<EntryType> type;
  std::optional<std::int64_t> category_id;
  std::optional<std::int64_t> member_id;
  std::optional<std::string> date_from;
  std::optional<std::string> date_to;
  std::optional<std::int64_t> min_cents;
  std::optional<std::int64_t> max_cents;
  std::optional<EntryStatus> status;
  int page = 1;
  int page_size = 20;
};

struct EntryRow {
  Entry entry;
  std::string category_name;
  std::string payer_name;
  std::string submitter_name;
  std::string reviewer_name;
  std::int64_t share_total_cents = 0;
};

struct MemberRow {
  Membership membership;
  std::string username;
  std::string email;
};

// 仓储层：集中所有 SQL，服务层只做业务规则与事务编排。
class Repository {
 public:
  explicit Repository(Database& db) : db_(db) {}

  // ---- users / sessions / codes ----
  std::optional<User> find_user_by_username(const std::string& username);
  std::optional<User> find_user_by_email(const std::string& email);
  std::optional<User> find_user_by_id(std::int64_t id);
  std::int64_t insert_user(const std::string& username, const std::string& email,
                           const std::string& password_hash, std::int64_t now);
  void set_email_verified(std::int64_t user_id);
  void update_password(std::int64_t user_id, const std::string& password_hash);

  void insert_code(const std::string& email, const std::string& code_hash,
                   const std::string& purpose, std::int64_t expires_at, std::int64_t now);
  std::optional<std::pair<std::int64_t, std::string>> find_latest_code(
      const std::string& email, const std::string& purpose, std::int64_t now);
  void mark_code_used(std::int64_t code_id, std::int64_t now);

  void insert_session(const std::string& token, std::int64_t user_id, std::int64_t now,
                      std::int64_t expires_at);
  std::optional<Session> find_session(const std::string& token);
  void touch_session(const std::string& token, std::int64_t now, std::int64_t expires_at);
  void delete_session(const std::string& token);

  // ---- ledgers / memberships / invitations / categories ----
  std::int64_t insert_ledger(const std::string& name, std::int64_t created_by, std::int64_t now);
  std::optional<Ledger> find_ledger(std::int64_t ledger_id);
  std::vector<Ledger> list_ledgers_for_user(std::int64_t user_id);

  std::int64_t insert_membership(std::int64_t ledger_id, std::int64_t user_id,
                                 const std::set<Role>& roles, MembershipStatus status,
                                 std::int64_t joined_at);
  std::optional<Membership> find_membership(std::int64_t ledger_id, std::int64_t user_id);
  std::optional<Membership> find_membership_by_id(std::int64_t membership_id);
  std::vector<MemberRow> list_member_rows(std::int64_t ledger_id);
  void update_membership_roles(std::int64_t membership_id, const std::set<Role>& roles);
  void update_membership_status(std::int64_t membership_id, MembershipStatus status);
  int count_active_admins(std::int64_t ledger_id);
  std::vector<std::int64_t> list_active_member_ids(std::int64_t ledger_id);

  std::int64_t insert_invitation(std::int64_t ledger_id, const std::string& code,
                                 std::int64_t created_by, std::int64_t expires_at,
                                 std::int64_t now);
  std::optional<Invitation> find_invitation_by_code(const std::string& code);
  bool mark_invitation_used(std::int64_t invitation_id, std::int64_t membership_id,
                            std::int64_t now);
  bool revoke_invitation(std::int64_t ledger_id, std::int64_t invitation_id);
  std::vector<Invitation> list_invitations(std::int64_t ledger_id);

  void insert_category(std::int64_t ledger_id, const std::string& name, EntryType type);
  std::vector<Category> list_categories(std::int64_t ledger_id);
  std::optional<Category> find_category(std::int64_t category_id);
  std::optional<Category> find_category_by_name(std::int64_t ledger_id, const std::string& name,
                                                EntryType type);

  // ---- entries / shares ----
  std::int64_t insert_entry(const Entry& entry);
  void insert_entry_share(std::int64_t entry_id, std::int64_t membership_id,
                          std::int64_t amount_cents);
  std::optional<Entry> find_entry(std::int64_t entry_id);
  std::vector<EntryShare> list_entry_shares(std::int64_t entry_id);
  std::vector<EntryRow> query_entries(const EntryFilter& filter, int* total);
  std::vector<EntryRow> query_entries_for_review(std::int64_t ledger_id, int* total,
                                                 int page, int page_size);
  bool update_entry_content(std::int64_t entry_id, const Entry& content, std::int64_t now,
                            int expected_version);
  bool approve_entry(std::int64_t entry_id, int expected_version, std::int64_t reviewer_id,
                     std::int64_t now);
  bool reject_entry(std::int64_t entry_id, int expected_version, std::int64_t reviewer_id,
                    std::int64_t now, const std::string& reason);
  bool withdraw_entry(std::int64_t entry_id, int expected_version, std::int64_t now);
  bool void_entry(std::int64_t entry_id, int expected_version, std::int64_t reviewer_id,
                  std::int64_t now, const std::string& reason);
  bool mark_entry_corrected(std::int64_t entry_id, int expected_version,
                            std::int64_t correction_id, std::int64_t now);
  bool reopen_rejected_entry(std::int64_t entry_id, int expected_version, std::int64_t now);
  std::optional<std::int64_t> find_entry_id_by_request(std::int64_t ledger_id,
                                                       const std::string& request_key);
  void insert_idempotency(std::int64_t ledger_id, const std::string& request_key,
                          std::int64_t entry_id, std::int64_t now);

  // ---- corrections ----
  std::int64_t insert_correction(std::int64_t original_entry_id, const std::string& reason,
                                 std::int64_t requested_by, std::int64_t now,
                                 const std::string& payload);
  std::optional<Correction> find_pending_correction(std::int64_t original_entry_id);
  std::optional<Correction> find_correction_by_id(std::int64_t correction_id);
  std::vector<Correction> list_corrections(std::int64_t ledger_id, bool pending_only);
  std::optional<Correction> find_correction_by_replacement(std::int64_t replacement_entry_id);
  void approve_correction(std::int64_t correction_id, std::int64_t replacement_entry_id,
                          std::int64_t reviewed_by, std::int64_t now);
  void reject_correction(std::int64_t correction_id, std::int64_t reviewed_by, std::int64_t now);

  // ---- budgets ----
  void upsert_budget(std::int64_t ledger_id, const std::string& month,
                     std::int64_t category_id, std::int64_t amount_cents,
                     std::int64_t created_by, std::int64_t now);
  std::vector<Budget> list_budgets(std::int64_t ledger_id, const std::string& month);

  // ---- settlements ----
  std::int64_t insert_settlement(std::int64_t ledger_id, const std::string& start,
                                 const std::string& end, std::int64_t created_by,
                                 std::int64_t now);
  void insert_settlement_line(std::int64_t settlement_id, std::int64_t membership_id,
                              std::int64_t paid_cents, std::int64_t share_cents,
                              LineKind kind, std::optional<std::int64_t> ref_entry_id);
  std::vector<Settlement> list_settlements(std::int64_t ledger_id);
  std::optional<Settlement> find_settlement(std::int64_t settlement_id);
  std::vector<SettlementLine> list_settlement_lines(std::int64_t settlement_id);
  std::optional<Settlement> latest_settlement_before(std::int64_t ledger_id,
                                                     const std::string& date);
  bool adjustment_exists(std::int64_t ledger_id, std::int64_t entry_id);
  std::vector<Entry> list_settled_entries_changed(std::int64_t ledger_id,
                                                  std::int64_t settlement_id);

  // ---- aggregates ----
  std::int64_t sum_approved(const std::int64_t ledger_id, EntryType type,
                            const std::string& from, const std::string& to,
                            std::optional<std::int64_t> category_id = std::nullopt);
  std::vector<std::tuple<std::string, std::int64_t>> sum_by_category(
      std::int64_t ledger_id, const std::string& from, const std::string& to);
  std::vector<std::tuple<std::int64_t, std::int64_t>> sum_by_member_paid(
      std::int64_t ledger_id, const std::string& from, const std::string& to);
  std::vector<std::tuple<std::string, std::int64_t, std::int64_t>> sum_by_month(
      std::int64_t ledger_id, const std::string& from, const std::string& to);
  std::int64_t budget_usage(std::int64_t ledger_id, const std::string& month,
                            std::int64_t category_id);

  // ---- logs ----
  void insert_log(std::int64_t ledger_id, std::int64_t actor_id, const std::string& action,
                  const std::string& target_type, std::int64_t target_id,
                  const std::string& result, const std::string& detail, std::int64_t now);
  std::vector<OperationLog> list_logs(std::int64_t ledger_id,
                                      const std::optional<std::int64_t>& actor_id,
                                      const std::optional<std::string>& action,
                                      const std::optional<std::string>& from,
                                      const std::optional<std::string>& to, int limit,
                                      int offset);

 private:
  Database& db_;
};

}  // namespace ledger
