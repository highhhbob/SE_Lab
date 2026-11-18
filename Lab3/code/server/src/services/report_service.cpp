#include "ledger/services/report_service.h"

#include <algorithm>
#include <map>
#include <string>
#include <tuple>

#include <vector>

#include "ledger/common/errors.h"
#include "ledger/common/time.h"
#include "ledger/domain/permissions.h"

namespace ledger {
namespace {

std::string month_or_current(const std::optional<std::string>& month) {
  if (!month || month->empty()) return today_local().substr(0, 7);
  if (month->size() != 7 || (*month)[4] != '-') throw validation_error("month must be YYYY-MM");
  return *month;
}

std::string month_first_day(const std::string& month) { return month + "-01"; }
std::string month_last_day(const std::string& month) { return month + "-31"; }

std::int64_t parse_amount_cents(const Json& data, const char* key, const char* field) {
  if (!data.contains(key) || data[key].is_null()) return -1;
  if (data[key].is_string()) return Money::parse(data[key].get<std::string>()).cents();
  if (data[key].is_number_integer()) return data[key].get<std::int64_t>();
  throw validation_error(std::string(field) + " must be an amount");
}

}  // namespace

std::string ReportService::username_of(std::int64_t membership_id) {
  auto membership = repo_.find_membership_by_id(membership_id);
  if (!membership) return "";
  auto user = repo_.find_user_by_id(membership->user_id);
  return user ? user->username : "";
}

Json ReportService::list_entries(const SessionContext& context, const Json& data) {
  const std::int64_t ledger_id = require_int(data, "ledger_id", "ledger_id");
  Membership self = ledgers_.require_membership(ledger_id, context.user.id);
  EntryFilter filter;
  filter.ledger_id = ledger_id;
  if (auto type = optional_string(data, "type"); type && !type->empty()) {
    filter.type = entry_type_from_string(*type);
  }
  if (auto category = optional_int(data, "category_id"); category && *category > 0) {
    filter.category_id = category;
  }
  if (auto member = optional_int(data, "member_id"); member && *member > 0) {
    filter.member_id = member;
  }
  if (auto from = optional_string(data, "date_from"); from && !from->empty()) {
    filter.date_from = from;
  }
  if (auto to = optional_string(data, "date_to"); to && !to->empty()) {
    filter.date_to = to;
  }
  if (const auto min = parse_amount_cents(data, "min_amount", "min_amount"); min >= 0) {
    filter.min_cents = min;
  }
  if (const auto max = parse_amount_cents(data, "max_amount", "max_amount"); max >= 0) {
    filter.max_cents = max;
  }
  if (auto status = optional_string(data, "status"); status && !status->empty()) {
    filter.status = entry_status_from_string(*status);
  }
  filter.page = static_cast<int>(optional_int(data, "page").value_or(1));
  filter.page_size = static_cast<int>(optional_int(data, "page_size").value_or(20));

  int total = 0;
  const auto rows = repo_.query_entries(filter, &total);
  Json entries = Json::array();
  for (const auto& row : rows) entries.push_back(entry_row_json(row));
  Json roles = Json::array();
  for (const auto role : self.roles) roles.push_back(to_string(role));
  return Json{{"entries", entries},
              {"total", total},
              {"page", filter.page},
              {"page_size", filter.page_size},
              {"roles", roles},
              {"membership_id", self.id}};
}

Json ReportService::review_queue(const SessionContext& context, const Json& data) {
  Json payload = data;
  payload["status"] = "PENDING";
  payload["page_size"] = optional_int(data, "page_size").value_or(50);
  return list_entries(context, payload);
}

Json ReportService::stats(const SessionContext& context, const Json& data) {
  const std::int64_t ledger_id = require_int(data, "ledger_id", "ledger_id");
  ledgers_.require_membership(ledger_id, context.user.id);
  const std::string month =
      month_or_current(optional_string(data, "month"));
  const std::string from = optional_string(data, "date_from").value_or(month_first_day(month));
  const std::string to = optional_string(data, "date_to").value_or(month_last_day(month));

  const std::int64_t income = repo_.sum_approved(ledger_id, EntryType::INCOME, from, to);
  const std::int64_t expense = repo_.sum_approved(ledger_id, EntryType::EXPENSE, from, to);

  Json categories = Json::array();
  for (const auto& [name, cents] : repo_.sum_by_category(ledger_id, from, to)) {
    categories.push_back(Json{{"name", name}, {"amount", Money::from_cents(cents).to_string()}});
  }
  Json members = Json::array();
  for (const auto& [user_id, cents] : repo_.sum_by_member_paid(ledger_id, from, to)) {
    auto user = repo_.find_user_by_id(user_id);
    members.push_back(Json{{"user_id", user_id},
                           {"username", user ? user->username : ""},
                           {"amount", Money::from_cents(cents).to_string()}});
  }
  Json months = Json::array();
  for (const auto& [month_key, income_cents, expense_cents] :
       repo_.sum_by_month(ledger_id, from, to)) {
    months.push_back(Json{{"month", month_key},
                          {"income", Money::from_cents(income_cents).to_string()},
                          {"expense", Money::from_cents(expense_cents).to_string()}});
  }
  return Json{{"from", from},
              {"to", to},
              {"income", Money::from_cents(income).to_string()},
              {"expense", Money::from_cents(expense).to_string()},
              {"balance", Money::from_cents(income - expense).to_string()},
              {"categories", categories},
              {"members", members},
              {"months", months}};
}

Json ReportService::set_budget(const SessionContext& context, const Json& data) {
  const std::int64_t ledger_id = require_int(data, "ledger_id", "ledger_id");
  Membership self = ledgers_.require_admin_membership(ledger_id, context.user.id);
  const std::string month = month_or_current(optional_string(data, "month"));
  const std::int64_t category_id = optional_int(data, "category_id").value_or(0);
  if (category_id != 0) {
    auto category = repo_.find_category(category_id);
    if (!category || category->ledger_id != ledger_id) {
      throw validation_error("category does not belong to this ledger");
    }
  }
  const Money amount = require_money(data, "amount");
  if (amount.cents() <= 0) throw validation_error("budget amount must be greater than 0");
  const std::int64_t now = now_epoch();
  repo_.upsert_budget(ledger_id, month, category_id, amount.cents(), self.id, now);
  repo_.insert_log(ledger_id, context.user.id, "BUDGET_SET", "budget", category_id, "SUCCESS",
                   month + " " + amount.to_string(), now);
  return Json{{"month", month},
              {"category_id", category_id},
              {"amount", amount.to_string()}};
}

Json ReportService::list_budgets(const SessionContext& context, const Json& data) {
  const std::int64_t ledger_id = require_int(data, "ledger_id", "ledger_id");
  ledgers_.require_membership(ledger_id, context.user.id);
  const std::string month = month_or_current(optional_string(data, "month"));
  Json budgets = Json::array();
  for (const auto& budget : repo_.list_budgets(ledger_id, month)) {
    const std::int64_t usage = repo_.budget_usage(ledger_id, month, budget.category_id);
    const int ratio = budget.amount.cents() > 0
                          ? static_cast<int>(usage * 100 / budget.amount.cents())
                          : 0;
    const char* level = ratio >= 100 ? "OVER" : (ratio >= 80 ? "WARNING" : "OK");
    std::string category_name = "TOTAL";
    if (budget.category_id != 0) {
      auto category = repo_.find_category(budget.category_id);
      if (category) category_name = category->name;
    }
    budgets.push_back(Json{{"category_id", budget.category_id},
                           {"category_name", category_name},
                           {"amount", budget.amount.to_string()},
                           {"usage", Money::from_cents(usage).to_string()},
                           {"ratio", ratio},
                           {"level", level}});
  }
  return Json{{"month", month}, {"budgets", budgets}};
}

Json ReportService::settlement_detail(const Settlement& settlement) {
  Json lines = Json::array();
  std::int64_t total_paid = 0;
  std::int64_t total_share = 0;
  for (const auto& line : repo_.list_settlement_lines(settlement.id)) {
    total_paid += line.paid.cents();
    total_share += line.share.cents();
    lines.push_back(Json{{"membership_id", line.membership_id},
                         {"username", username_of(line.membership_id)},
                         {"paid", line.paid.to_string()},
                         {"share", line.share.to_string()},
                         {"net", line.net.to_string()},
                         {"kind", to_string(line.kind)}});
  }
  return Json{{"id", settlement.id},
              {"ledger_id", settlement.ledger_id},
              {"period_start", settlement.period_start},
              {"period_end", settlement.period_end},
              {"status", settlement.status},
              {"created_at", settlement.created_at},
              {"created_time", format_local_datetime(settlement.created_at)},
              {"total_paid", Money::from_cents(total_paid).to_string()},
              {"total_share", Money::from_cents(total_share).to_string()},
              {"lines", lines}};
}

Json ReportService::create_settlement(const SessionContext& context, const Json& data) {
  const std::int64_t ledger_id = require_int(data, "ledger_id", "ledger_id");
  Membership self = ledgers_.require_admin_membership(ledger_id, context.user.id);
  const std::string start = require_string(data, "period_start", "period_start");
  const std::string end = require_string(data, "period_end", "period_end");
  if (!is_valid_date(start) || !is_valid_date(end) || start > end) {
    throw validation_error("settlement period is invalid");
  }
  for (const auto& existing : repo_.list_settlements(ledger_id)) {
    if (existing.period_start == start && existing.period_end == end) {
      throw conflict("settlement for this period already exists");
    }
  }

  struct Balance {
    std::int64_t paid = 0;
    std::int64_t share = 0;
  };
  std::map<std::int64_t, Balance> balances;

  EntryFilter filter;
  filter.ledger_id = ledger_id;
  filter.type = EntryType::EXPENSE;
  filter.status = EntryStatus::APPROVED;
  filter.date_from = start;
  filter.date_to = end;
  filter.page_size = 100;
  int total = 0;
  int page = 1;
  do {
    filter.page = page;
    const auto rows = repo_.query_entries(filter, &total);
    for (const auto& row : rows) {
      balances[row.entry.payer_id].paid += row.entry.amount.cents();
      for (const auto& share : repo_.list_entry_shares(row.entry.id)) {
        balances[share.membership_id].share += share.amount.cents();
      }
    }
    ++page;
  } while ((page - 1) * filter.page_size < total && page < 1000);

  // 结算后发生的更正/作废：在下一期生成冲销或补差。
  struct AdjustmentLine {
    std::int64_t membership_id;
    std::int64_t paid;
    std::int64_t share;
    std::int64_t ref_entry_id;
  };
  std::vector<AdjustmentLine> adjustments;
  for (const auto& prior : repo_.list_settlements(ledger_id)) {
    if (prior.period_end >= start) continue;
    for (const auto& changed : repo_.list_settled_entries_changed(ledger_id, prior.id)) {
      adjustments.push_back({changed.payer_id, -changed.amount.cents(), 0, changed.id});
      for (const auto& share : repo_.list_entry_shares(changed.id)) {
        adjustments.push_back({share.membership_id, 0, -share.amount.cents(), changed.id});
      }
      if (changed.status == EntryStatus::CORRECTED) {
        Statement stmt(db_, "SELECT id FROM entries WHERE original_entry_id = ? "
                            "AND status = 'APPROVED' LIMIT 1");
        stmt.bind(1, changed.id);
        if (stmt.step()) {
          const std::int64_t replacement_id = stmt.as_int64(0);
          auto replacement = repo_.find_entry(replacement_id);
          if (replacement && replacement->business_date < start) {
            adjustments.push_back(
                {replacement->payer_id, replacement->amount.cents(), 0, changed.id});
            for (const auto& share : repo_.list_entry_shares(replacement_id)) {
              adjustments.push_back({share.membership_id, 0, share.amount.cents(), changed.id});
            }
          }
        }
      }
    }
  }

  const std::int64_t now = now_epoch();
  Transaction tx(db_);
  const std::int64_t settlement_id =
      repo_.insert_settlement(ledger_id, start, end, self.id, now);
  for (const auto& [membership_id, balance] : balances) {
    if (balance.paid == 0 && balance.share == 0) continue;
    repo_.insert_settlement_line(settlement_id, membership_id, balance.paid, balance.share,
                                 LineKind::NORMAL, std::nullopt);
  }
  for (const auto& adjustment : adjustments) {
    if (adjustment.paid == 0 && adjustment.share == 0) continue;
    repo_.insert_settlement_line(settlement_id, adjustment.membership_id, adjustment.paid,
                                 adjustment.share, LineKind::ADJUSTMENT,
                                 adjustment.ref_entry_id);
  }
  repo_.insert_log(ledger_id, context.user.id, "SETTLEMENT_CREATE", "settlement", settlement_id,
                   "SUCCESS", start + " ~ " + end, now);
  tx.commit();

  auto settlement = repo_.find_settlement(settlement_id);
  return settlement_detail(*settlement);
}

Json ReportService::list_settlements(const SessionContext& context, const Json& data) {
  const std::int64_t ledger_id = require_int(data, "ledger_id", "ledger_id");
  ledgers_.require_membership(ledger_id, context.user.id);
  Json result = Json::array();
  for (const auto& settlement : repo_.list_settlements(ledger_id)) {
    std::int64_t paid = 0;
    for (const auto& line : repo_.list_settlement_lines(settlement.id)) paid += line.paid.cents();
    result.push_back(Json{{"id", settlement.id},
                          {"period_start", settlement.period_start},
                          {"period_end", settlement.period_end},
                          {"status", settlement.status},
                          {"created_at", settlement.created_at},
                          {"created_time", format_local_datetime(settlement.created_at)},
                          {"total_paid", Money::from_cents(paid).to_string()}});
  }
  return Json{{"settlements", result}};
}

Json ReportService::get_settlement(const SessionContext& context, const Json& data) {
  const std::int64_t settlement_id = require_int(data, "settlement_id", "settlement_id");
  auto settlement = repo_.find_settlement(settlement_id);
  if (!settlement) throw not_found("settlement not found");
  ledgers_.require_membership(settlement->ledger_id, context.user.id);
  return settlement_detail(*settlement);
}

Json ReportService::list_logs(const SessionContext& context, const Json& data) {
  const std::int64_t ledger_id = require_int(data, "ledger_id", "ledger_id");
  Membership self = ledgers_.require_membership(ledger_id, context.user.id);
  std::optional<std::int64_t> actor = optional_int(data, "actor_id");
  if (!is_admin(self) && !can_review(self)) actor = context.user.id;

  const int page = static_cast<int>(optional_int(data, "page").value_or(1));
  const int page_size = static_cast<int>(optional_int(data, "page_size").value_or(50));
  const auto logs = repo_.list_logs(ledger_id, actor, optional_string(data, "action"),
                                    optional_string(data, "date_from"),
                                    optional_string(data, "date_to"), page_size,
                                    (page - 1) * page_size);
  Json result = Json::array();
  for (const auto& log : logs) {
    Json item = log_json(log);
    auto actor_user = repo_.find_user_by_id(log.actor_id);
    item["actor_name"] = actor_user ? actor_user->username : "";
    result.push_back(item);
  }
  return Json{{"logs", result}, {"page", page}, {"page_size", page_size}};
}

}  // namespace ledger
