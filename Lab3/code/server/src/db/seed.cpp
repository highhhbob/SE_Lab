#include "ledger/db/seed.h"

#include <cstdio>
#include <ctime>
#include <string>
#include <utility>
#include <vector>

#include "ledger/common/time.h"
#include "ledger/crypto/sha256.h"
#include "ledger/domain/models.h"

namespace ledger {
namespace {

std::int64_t date_epoch(const std::string& date) {
  int year = 0;
  int month = 0;
  int day = 0;
  std::sscanf(date.c_str(), "%d-%d-%d", &year, &month, &day);
  std::tm tm_value{};
  tm_value.tm_year = year - 1900;
  tm_value.tm_mon = month - 1;
  tm_value.tm_mday = day;
  tm_value.tm_hour = 12;
  return static_cast<std::int64_t>(std::mktime(&tm_value));
}

struct SeedEntry {
  EntryType type;
  std::string category;
  std::int64_t amount_cents;
  std::string business_date;
  std::string payer;
  std::string submitter;
  EntryStatus status;
  std::string reviewer;
  std::vector<std::pair<std::string, std::int64_t>> shares;
  std::string note;
};

}  // namespace

bool is_database_empty(Repository& repo) {
  return repo.find_user_by_username("alice") == std::nullopt;
}

void seed_demo_data(Database& db, Repository& repo) {
  (void)db;
  const std::int64_t base = date_epoch("2026-07-15");
  const std::string current_month = today_local().substr(0, 7);
  auto make_date = [&](int day) {
    char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "%s-%02d", current_month.c_str(), day);
    return std::string(buffer);
  };
  auto add_user = [&](const std::string& username, const std::string& email,
                      const std::string& password) {
    const std::int64_t id = repo.insert_user(username, email, hash_password(password), base);
    repo.set_email_verified(id);
    return id;
  };
  const std::int64_t alice = add_user("alice", "alice@example.com", "Alice1234");
  const std::int64_t bob = add_user("bob", "bob@example.com", "Bob12345");
  const std::int64_t carol = add_user("carol", "carol@example.com", "Carol123");
  const std::int64_t dave = add_user("dave", "dave@example.com", "Dave1234");

  const std::int64_t ledger_id = repo.insert_ledger("Graduation Trip 2026", alice, base);
  const std::int64_t m_alice = repo.insert_membership(
      ledger_id, alice, {Role::ADMIN, Role::REVIEWER}, MembershipStatus::ACTIVE, base);
  const std::int64_t m_bob = repo.insert_membership(
      ledger_id, bob, {Role::REVIEWER}, MembershipStatus::ACTIVE, base + 60);
  const std::int64_t m_carol = repo.insert_membership(
      ledger_id, carol, {Role::MEMBER}, MembershipStatus::ACTIVE, base + 120);
  const std::int64_t m_dave = repo.insert_membership(
      ledger_id, dave, {Role::MEMBER}, MembershipStatus::ACTIVE, base + 180);

  const char* expense_categories[] = {"Food", "Transport", "Lodging", "Tickets", "Shopping",
                                      "Other"};
  for (const char* name : expense_categories) {
    repo.insert_category(ledger_id, name, EntryType::EXPENSE);
  }
  repo.insert_category(ledger_id, "Income", EntryType::INCOME);

  std::vector<SeedEntry> entries = {
      {EntryType::EXPENSE, "Lodging", 128000, make_date(5), "bob", "bob",
       EntryStatus::APPROVED, "alice", {{"alice", 32000}, {"bob", 32000}, {"carol", 32000}, {"dave", 32000}},
       "Guesthouse near the old town, two nights"},
      {EntryType::EXPENSE, "Transport", 234000, make_date(6), "alice", "alice",
       EntryStatus::APPROVED, "bob", {{"alice", 58500}, {"bob", 58500}, {"carol", 58500}, {"dave", 58500}},
       "High-speed rail tickets"},
      {EntryType::EXPENSE, "Food", 120000, make_date(7), "alice", "carol",
       EntryStatus::APPROVED, "bob", {{"alice", 30000}, {"bob", 30000}, {"carol", 30000}, {"dave", 30000}},
       "Team dinner"},
      {EntryType::EXPENSE, "Tickets", 18000, make_date(8), "carol", "carol",
       EntryStatus::APPROVED, "alice", {{"alice", 4500}, {"bob", 4500}, {"carol", 4500}, {"dave", 4500}},
       "Bike rental and shuttle bus"},
      {EntryType::INCOME, "Income", 300000, make_date(9), "alice", "alice",
       EntryStatus::APPROVED, "bob", {}, "Public fund collected before departure"},
      {EntryType::EXPENSE, "Food", 10000, make_date(12), "bob", "bob", EntryStatus::PENDING, "",
       {{"alice", 3334}, {"bob", 3333}, {"carol", 3333}}, "Hotpot by the lake"},
      {EntryType::EXPENSE, "Tickets", 24000, make_date(12), "carol", "carol", EntryStatus::PENDING, "",
       {{"alice", 6000}, {"bob", 6000}, {"carol", 6000}, {"dave", 6000}}, "Three pagodas tickets"},
      {EntryType::EXPENSE, "Transport", 9600, make_date(6), "alice", "alice", EntryStatus::PENDING, "",
       {{"alice", 3200}, {"bob", 3200}, {"carol", 3200}}, "Car rental around the lake"},
      {EntryType::EXPENSE, "Food", 26000, make_date(8), "dave", "dave", EntryStatus::REJECTED, "alice",
       {{"alice", 6500}, {"bob", 6500}, {"carol", 6500}, {"dave", 6500}}, "Lunch in the old town"},
      {EntryType::EXPENSE, "Shopping", 18000, make_date(7), "carol", "carol", EntryStatus::VOIDED,
       "alice", {{"carol", 9000}, {"dave", 9000}}, "Souvenir shop"},
  };

  const std::string names[] = {"alice", "bob", "carol", "dave"};
  const std::int64_t membership_ids[] = {m_alice, m_bob, m_carol, m_dave};
  auto membership_of = [&](const std::string& name) {
    for (int i = 0; i < 4; ++i) {
      if (names[i] == name) return membership_ids[i];
    }
    return m_alice;
  };

  int index = 1;
  for (const auto& seed : entries) {
    const std::int64_t created = date_epoch(seed.business_date) + 3600 * 8 + index * 60;
    Entry entry;
    entry.ledger_id = ledger_id;
    entry.type = seed.type;
    entry.category_id = repo.find_category_by_name(ledger_id, seed.category, seed.type)->id;
    entry.amount = Money::from_cents(seed.amount_cents);
    entry.business_date = seed.business_date;
    entry.payer_id = membership_of(seed.payer);
    entry.submitter_id = membership_of(seed.submitter);
    entry.split_mode = SplitMode::AVERAGE;
    entry.status = seed.status;
    entry.request_key = "seed-" + std::to_string(index);
    entry.note = seed.note;
    entry.created_at = created;
    entry.updated_at = created;
    if (seed.status == EntryStatus::APPROVED || seed.status == EntryStatus::VOIDED ||
        seed.status == EntryStatus::REJECTED) {
      entry.reviewer_id = membership_of(seed.reviewer);
      entry.reviewed_at = created + 1800;
      entry.updated_at = created + 1800;
    }
    if (seed.status == EntryStatus::REJECTED) entry.reject_reason = "Missing receipt";
    if (seed.status == EntryStatus::VOIDED) {
      entry.voided_by = m_alice;
      entry.voided_at = created + 7200;
      entry.void_reason = "Duplicate purchase";
      entry.updated_at = created + 7200;
    }
    const std::int64_t entry_id = repo.insert_entry(entry);
    for (const auto& [member, amount] : seed.shares) {
      repo.insert_entry_share(entry_id, membership_of(member), amount);
    }
    repo.insert_idempotency(ledger_id, entry.request_key, entry_id, created);
    ++index;
  }

  repo.upsert_budget(ledger_id, current_month, 0, 800000, m_alice, base);
  const std::int64_t food_id = repo.find_category_by_name(ledger_id, "Food", EntryType::EXPENSE)->id;
  const std::int64_t transport_id =
      repo.find_category_by_name(ledger_id, "Transport", EntryType::EXPENSE)->id;
  const std::int64_t lodging_id =
      repo.find_category_by_name(ledger_id, "Lodging", EntryType::EXPENSE)->id;
  repo.upsert_budget(ledger_id, current_month, food_id, 150000, m_alice, base);
  repo.upsert_budget(ledger_id, current_month, transport_id, 300000, m_alice, base);
  repo.upsert_budget(ledger_id, current_month, lodging_id, 150000, m_alice, base);

  repo.insert_log(ledger_id, alice, "LEDGER_CREATE", "ledger", ledger_id, "SUCCESS",
                  "created demo ledger", base);
  repo.insert_log(ledger_id, alice, "ENTRY_APPROVE", "entry", 1, "SUCCESS", "", base + 1800);
  repo.insert_log(ledger_id, bob, "ENTRY_REJECT", "entry", 9, "SUCCESS", "Missing receipt",
                  base + 1800);
}

}  // namespace ledger
