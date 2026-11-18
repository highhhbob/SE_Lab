#include "ledger/api/dispatcher.h"

#include <exception>
#include <string>

#include "ledger/common/errors.h"

namespace ledger {

Json Dispatcher::handle(const Json& request) {
  Json response;
  response["id"] = request.contains("id") ? request["id"] : Json(nullptr);
  try {
    if (!request.is_object()) throw validation_error("request must be a JSON object");
    const std::string action = request.value("action", "");
    if (action.empty()) throw validation_error("action is required");
    const Json data = request.value("data", Json::object());
    const std::string token = request.value("token", "");

    if (action == "auth.register") return Json{{"id", response["id"]}, {"ok", true}, {"data", auth_.handle_register(data)}};
    if (action == "auth.verify") return Json{{"id", response["id"]}, {"ok", true}, {"data", auth_.handle_verify(data)}};
    if (action == "auth.login") return Json{{"id", response["id"]}, {"ok", true}, {"data", auth_.handle_login(data)}};
    if (action == "auth.request_reset") return Json{{"id", response["id"]}, {"ok", true}, {"data", auth_.handle_request_reset(data)}};
    if (action == "auth.confirm_reset") return Json{{"id", response["id"]}, {"ok", true}, {"data", auth_.handle_confirm_reset(data)}};
    if (action == "auth.logout") {
      return Json{{"id", response["id"]}, {"ok", true}, {"data", auth_.handle_logout(token)}};
    }
    if (action == "ping") return Json{{"id", response["id"]}, {"ok", true}, {"data", Json{{"pong", true}}}};

    SessionContext context = auth_.require_session(token);
    Json payload = dispatch_authenticated(context, action, data);
    return Json{{"id", response["id"]}, {"ok", true}, {"data", payload}};
  } catch (const AppError& error) {
    return Json{{"id", response["id"]},
                {"ok", false},
                {"error", Json{{"code", error.code()}, {"message", error.what()}}}};
  } catch (const std::exception& error) {
    return Json{{"id", response["id"]},
                {"ok", false},
                {"error", Json{{"code", "INTERNAL"}, {"message", error.what()}}}};
  }
}

Json Dispatcher::dispatch_authenticated(const SessionContext& context, const std::string& action,
                                        const Json& data) {
  if (action == "user.me") {
    return Json{{"user", user_json(context.user)}};
  }
  if (action == "ledger.create") return ledgers_.create_ledger(context, data);
  if (action == "ledger.list") return ledgers_.list_ledgers(context);
  if (action == "ledger.get") return ledgers_.get_ledger(context, data);
  if (action == "ledger.members") return ledgers_.list_members(context, data);
  if (action == "ledger.categories") return ledgers_.list_categories(context, data);
  if (action == "ledger.invite.create") return ledgers_.create_invitation(context, data);
  if (action == "ledger.invite.list") return ledgers_.list_invitations(context, data);
  if (action == "ledger.invite.revoke") return ledgers_.revoke_invitation(context, data);
  if (action == "ledger.join") return ledgers_.join_ledger(context, data);
  if (action == "ledger.roles.set") return ledgers_.set_roles(context, data);
  if (action == "ledger.member.remove") return ledgers_.remove_member(context, data);
  if (action == "ledger.leave") return ledgers_.leave_ledger(context, data);

  if (action == "entry.create") return entries_.create_entry(context, data);
  if (action == "entry.update") return entries_.update_entry(context, data);
  if (action == "entry.withdraw") return entries_.withdraw_entry(context, data);
  if (action == "entry.get") return entries_.get_entry(context, data);
  if (action == "entry.list") return reports_.list_entries(context, data);
  if (action == "entry.review_queue") return reports_.review_queue(context, data);

  if (action == "review.approve") return reviews_.approve(context, data);
  if (action == "review.reject") return reviews_.reject(context, data);
  if (action == "review.void") return reviews_.void_entry(context, data);
  if (action == "correction.request") return reviews_.request_correction(context, data);
  if (action == "correction.approve") return reviews_.approve_correction(context, data);
  if (action == "correction.reject") return reviews_.reject_correction(context, data);
  if (action == "correction.list") return reviews_.list_corrections(context, data);

  if (action == "stats.summary") return reports_.stats(context, data);
  if (action == "budget.set") return reports_.set_budget(context, data);
  if (action == "budget.list") return reports_.list_budgets(context, data);
  if (action == "settlement.create") return reports_.create_settlement(context, data);
  if (action == "settlement.list") return reports_.list_settlements(context, data);
  if (action == "settlement.get") return reports_.get_settlement(context, data);
  if (action == "log.list") return reports_.list_logs(context, data);

  throw AppError("UNKNOWN_ACTION", "unknown action: " + action);
}

}  // namespace ledger
