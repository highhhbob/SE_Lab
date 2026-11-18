#include "ledger/services/auth_service.h"

#include <algorithm>
#include <cctype>

#include <string>

#include "ledger/common/errors.h"
#include "ledger/common/random.h"
#include "ledger/common/time.h"
#include "ledger/crypto/sha256.h"
#include "ledger/services/service_util.h"

namespace ledger {
namespace {

constexpr std::int64_t kSessionSeconds = 30 * 60;
constexpr std::int64_t kCodeSeconds = 10 * 60;

bool valid_username(const std::string& value) {
  return value.size() >= 3 && value.size() <= 30 &&
         std::all_of(value.begin(), value.end(),
                     [](char ch) { return std::isalnum(static_cast<unsigned char>(ch)) || ch == '_'; });
}

bool valid_email(const std::string& value) {
  const auto at = value.find('@');
  if (at == std::string::npos || at == 0 || at + 1 >= value.size()) return false;
  const auto dot = value.find('.', at + 1);
  return dot != std::string::npos && dot + 1 < value.size() && value.size() <= 120;
}

bool valid_password(const std::string& value) {
  if (value.size() < 8 || value.size() > 64) return false;
  const bool has_letter = std::any_of(value.begin(), value.end(), [](char ch) {
    return std::isalpha(static_cast<unsigned char>(ch)) != 0;
  });
  const bool has_digit = std::any_of(value.begin(), value.end(), [](char ch) {
    return std::isdigit(static_cast<unsigned char>(ch)) != 0;
  });
  return has_letter && has_digit;
}

}  // namespace

Json AuthService::reset_code_payload(const std::string& email, const std::string& purpose) {
  const std::string code = random_email_code();
  const std::int64_t now = now_epoch();
  repo_.insert_code(email, sha256_hex(code), purpose, now + kCodeSeconds, now);
  // 原型不发送真实邮件：把验证码返回给客户端，便于演示与自动化测试。
  return Json{{"email", email}, {"dev_code", code}, {"expires_in", kCodeSeconds}};
}

Json AuthService::handle_register(const Json& data) {
  const std::string username = require_string(data, "username", "username");
  const std::string email = require_string(data, "email", "email");
  const std::string password = require_string(data, "password", "password");
  if (!valid_username(username)) {
    throw validation_error("username must be 3-30 characters of letters, digits or underscore");
  }
  if (!valid_email(email)) throw validation_error("email is invalid");
  if (!valid_password(password)) {
    throw validation_error("password must be 8-64 characters and contain letters and digits");
  }
  if (repo_.find_user_by_username(username)) throw AppError("USERNAME_TAKEN", "username is taken");
  if (repo_.find_user_by_email(email)) throw AppError("EMAIL_TAKEN", "email is already registered");

  const std::int64_t user_id = repo_.insert_user(username, email, hash_password(password), now_epoch());
  Json payload = reset_code_payload(email, "REGISTER");
  payload["user_id"] = user_id;
  payload["message"] = "verification code generated (demo mode, no real email)";
  return payload;
}

Json AuthService::handle_verify(const Json& data) {
  const std::string email = require_string(data, "email", "email");
  const std::string code = require_string(data, "code", "verification code");
  auto record = repo_.find_latest_code(email, "REGISTER", now_epoch());
  if (!record) throw AppError("CODE_INVALID", "verification code is invalid or expired");
  if (sha256_hex(code) != record->second) {
    throw AppError("CODE_INVALID", "verification code is invalid or expired");
  }
  repo_.mark_code_used(record->first, now_epoch());
  auto user = repo_.find_user_by_email(email);
  if (!user) throw not_found("user not found");
  repo_.set_email_verified(user->id);
  user->email_verified = true;
  return Json{{"user", user_json(*user)}, {"verified", true}};
}

Json AuthService::handle_login(const Json& data) {
  const std::string identifier = require_string(data, "username", "username or email");
  const std::string password = require_string(data, "password", "password");
  std::optional<User> user = repo_.find_user_by_username(identifier);
  if (!user) user = repo_.find_user_by_email(identifier);
  if (!user || !verify_password(password, user->password_hash)) {
    throw AppError("AUTH_FAILED", "invalid username or password");
  }
  if (!user->email_verified) {
    throw AppError("EMAIL_NOT_VERIFIED", "email is not verified");
  }
  const std::string token = random_token();
  const std::int64_t now = now_epoch();
  repo_.insert_session(token, user->id, now, now + kSessionSeconds);
  return Json{{"token", token},
              {"expires_at", now + kSessionSeconds},
              {"expires_in", kSessionSeconds},
              {"user", user_json(*user)}};
}

Json AuthService::handle_logout(const std::string& token) {
  repo_.delete_session(token);
  return Json{{"logged_out", true}};
}

Json AuthService::handle_request_reset(const Json& data) {
  const std::string email = require_string(data, "email", "email");
  auto user = repo_.find_user_by_email(email);
  if (!user || !user->email_verified) {
    // 不泄露账号是否存在。
    return Json{{"sent", true}, {"message", "if the account exists, a code has been sent"}};
  }
  return reset_code_payload(email, "RESET");
}

Json AuthService::handle_confirm_reset(const Json& data) {
  const std::string email = require_string(data, "email", "email");
  const std::string code = require_string(data, "code", "verification code");
  const std::string password = require_string(data, "password", "new password");
  if (!valid_password(password)) {
    throw validation_error("password must be 8-64 characters and contain letters and digits");
  }
  auto record = repo_.find_latest_code(email, "RESET", now_epoch());
  if (!record || sha256_hex(code) != record->second) {
    throw AppError("CODE_INVALID", "verification code is invalid or expired");
  }
  auto user = repo_.find_user_by_email(email);
  if (!user) throw not_found("user not found");
  repo_.mark_code_used(record->first, now_epoch());
  repo_.update_password(user->id, hash_password(password));
  {
    Statement stmt(db_, "DELETE FROM sessions WHERE user_id = ?");
    stmt.bind(1, user->id);
    stmt.step();
  }
  return Json{{"reset", true}};
}

SessionContext AuthService::require_session(const std::string& token) {
  if (token.empty()) throw AppError("AUTH_REQUIRED", "login required");
  auto session = repo_.find_session(token);
  const std::int64_t now = now_epoch();
  if (!session || session->expires_at <= now) {
    if (session) repo_.delete_session(token);
    throw AppError("AUTH_REQUIRED", "session expired or invalid");
  }
  auto user = repo_.find_user_by_id(session->user_id);
  if (!user) throw AppError("AUTH_REQUIRED", "user not found");
  repo_.touch_session(token, now, now + kSessionSeconds);
  SessionContext context;
  context.user = *user;
  return context;
}

}  // namespace ledger
