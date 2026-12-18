#include <iostream>
#include <string>
#include <vector>

#include "ledger/common/errors.h"
#include "ledger/common/time.h"
#include "ledger/crypto/sha256.h"
#include "ledger/domain/permissions.h"
#include "ledger/domain/state_machine.h"

namespace {

int g_failures = 0;
int g_checks = 0;

void check(bool condition, const std::string& name) {
  ++g_checks;
  if (!condition) {
    ++g_failures;
    std::cerr << "FAIL: " << name << "\n";
  }
}

template <typename Callable>
void check_throws(Callable callable, const std::string& expected_code, const std::string& name) {
  ++g_checks;
  try {
    callable();
    ++g_failures;
    std::cerr << "FAIL (no throw): " << name << "\n";
  } catch (const ledger::AppError& error) {
    if (error.code() != expected_code) {
      ++g_failures;
      std::cerr << "FAIL (code " << error.code() << "): " << name << "\n";
    }
  } catch (...) {
    ++g_failures;
    std::cerr << "FAIL (wrong exception): " << name << "\n";
  }
}

void test_money() {
  using ledger::Money;
  check(Money::parse("100.00").cents() == 10000, "parse 100.00");
  check(Money::parse("0.01").cents() == 1, "parse 0.01");
  check(Money::parse("1000000.00").cents() == 100000000, "parse upper bound");
  check(Money::parse(" 12.3 ").cents() == 1230, "parse trims and pads decimals");
  check(Money::from_cents(123456).to_string() == "1234.56", "format 1234.56");
  check(Money::from_cents(-5).to_string() == "-0.05", "format negative");
  check((Money::parse("1.10") + Money::parse("2.20")).to_string() == "3.30", "money addition");
  check_throws([] { Money::parse("1.001"); }, "VALIDATION_ERROR", "reject three decimals");
  check_throws([] { Money::parse("abc"); }, "VALIDATION_ERROR", "reject non-digit");
  check_throws([] { Money::parse(""); }, "VALIDATION_ERROR", "reject empty");
  check(Money::parse("92233720368547758.07").cents() == 9223372036854775807LL,
        "parse int64 max boundary");
  check_throws([] { Money::parse("92233720368547758.08"); }, "VALIDATION_ERROR",
               "reject amount overflowing cents");
  check_throws([] { Money::parse("999999999999999999.99"); }, "VALIDATION_ERROR",
               "reject huge amount before multiplication");
}

void test_split() {
  using ledger::Money;
  const auto shares = Money::split_average(Money::parse("100.00"), 3);
  check(shares.size() == 3, "split size");
  check(shares[0].cents() == 3334 && shares[1].cents() == 3333 && shares[2].cents() == 3333,
        "100.00 / 3 = 33.34 / 33.33 / 33.33");
  std::int64_t sum = 0;
  for (const auto& share : shares) sum += share.cents();
  check(sum == 10000, "split sums to total");

  const auto tiny = Money::split_average(Money::from_cents(1), 3);
  check(tiny[0].cents() == 1 && tiny[1].cents() == 0 && tiny[2].cents() == 0, "one cent split");
  const auto exact = Money::split_average(Money::from_cents(900), 3);
  check(exact[0].cents() == 300 && exact[1].cents() == 300 && exact[2].cents() == 300,
        "exact division");
  check_throws([] { Money::split_average(Money::from_cents(100), 0); }, "VALIDATION_ERROR",
               "reject zero participants");
}

void test_state_machine() {
  using ledger::EntryStatus;
  using ledger::can_transition;
  using ledger::is_terminal;
  check(can_transition(EntryStatus::PENDING, EntryStatus::APPROVED), "pending to approved");
  check(can_transition(EntryStatus::PENDING, EntryStatus::REJECTED), "pending to rejected");
  check(can_transition(EntryStatus::PENDING, EntryStatus::WITHDRAWN), "pending to withdrawn");
  check(can_transition(EntryStatus::REJECTED, EntryStatus::PENDING), "rejected to pending");
  check(can_transition(EntryStatus::APPROVED, EntryStatus::CORRECTED), "approved to corrected");
  check(can_transition(EntryStatus::APPROVED, EntryStatus::VOIDED), "approved to voided");
  check(!can_transition(EntryStatus::PENDING, EntryStatus::VOIDED), "pending can not be voided");
  check(!can_transition(EntryStatus::APPROVED, EntryStatus::PENDING), "approved is immutable");
  check(!can_transition(EntryStatus::WITHDRAWN, EntryStatus::PENDING), "withdrawn is terminal");
  check(!can_transition(EntryStatus::VOIDED, EntryStatus::APPROVED), "voided is terminal");
  check(!can_transition(EntryStatus::CORRECTED, EntryStatus::APPROVED), "corrected is terminal");
  check(is_terminal(EntryStatus::WITHDRAWN) && is_terminal(EntryStatus::VOIDED) &&
            is_terminal(EntryStatus::CORRECTED),
        "terminal states");
  check_throws([] { ledger::assert_transition(EntryStatus::PENDING, EntryStatus::VOIDED); },
               "STATE_CONFLICT", "illegal transition throws");
}

void test_permissions() {
  using ledger::Membership;
  using ledger::MembershipStatus;
  using ledger::Role;
  Membership admin;
  admin.status = MembershipStatus::ACTIVE;
  admin.roles = {Role::ADMIN};
  check(ledger::is_admin(admin), "admin detection");
  check(!ledger::can_review(admin), "admin without reviewer can not review");
  admin.roles.insert(Role::REVIEWER);
  check(ledger::can_review(admin), "admin with reviewer can review");

  Membership member;
  member.status = MembershipStatus::ACTIVE;
  member.roles = {Role::MEMBER};
  check_throws([&] { ledger::require_admin(member); }, "FORBIDDEN", "member is not admin");
  check_throws([&] { ledger::require_reviewer(member); }, "FORBIDDEN", "member is not reviewer");

  Membership left = admin;
  left.status = MembershipStatus::LEFT;
  check_throws([&] { ledger::require_active(left); }, "FORBIDDEN", "left member is inactive");
}

void test_crypto() {
  check(ledger::sha256_hex("abc") ==
            "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
        "sha256(abc)");
  check(ledger::sha256_hex("") ==
            "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
        "sha256(empty)");
  check(ledger::pbkdf2_sha256_hex("password", "salt", 1) ==
            "120fb6cffcf8b32c43e7225256c4f837a86548c92ccc35480805987cb70be17b",
        "pbkdf2 c=1");
  check(ledger::pbkdf2_sha256_hex("password", "salt", 2) ==
            "ae4d0c95af6b46d32d0adff928f06dd02a303f8ef3c251dfd6e2d85a95474c43",
        "pbkdf2 c=2");
  const std::string hash = ledger::hash_password("Alice1234");
  check(ledger::verify_password("Alice1234", hash), "verify correct password");
  check(!ledger::verify_password("Wrong1234", hash), "reject wrong password");
  check(!ledger::verify_password("Alice1234", "plaintext"), "reject plaintext hash");
}

void test_time_and_roles() {
  check(ledger::is_valid_date("2026-10-31"), "valid date");
  check(!ledger::is_valid_date("2026-02-30"), "invalid date");
  check(!ledger::is_valid_date("2026-13-01"), "invalid month");
  check(ledger::is_valid_date("2024-02-29"), "leap year");
  check(!ledger::is_valid_date("26-10-01"), "invalid format");

  const auto roles = ledger::roles_from_string("ADMIN,REVIEWER");
  check(ledger::has_role(roles, ledger::Role::ADMIN) && ledger::has_role(roles, ledger::Role::REVIEWER),
        "parse roles");
  check(ledger::roles_to_string(roles) == "REVIEWER,ADMIN", "serialize roles");
  check(ledger::roles_from_string("").empty(), "empty roles");
}

}  // namespace

int main() {
  test_money();
  test_split();
  test_state_machine();
  test_permissions();
  test_crypto();
  test_time_and_roles();
  std::cout << "checks: " << g_checks << ", failures: " << g_failures << "\n";
  return g_failures == 0 ? 0 : 1;
}
