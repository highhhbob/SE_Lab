#pragma once

#include <cstdint>
#include <stdexcept>
#include <string>

#include <utility>
#include <vector>

namespace ledger {

// 业务异常：code 用于客户端提示与测试断言，message 面向用户。
class AppError : public std::runtime_error {
 public:
  AppError(std::string code, std::string message)
      : std::runtime_error(message), code_(std::move(code)) {}
  const std::string& code() const { return code_; }

 private:
  std::string code_;
};

inline AppError validation_error(const std::string& message) {
  return AppError("VALIDATION_ERROR", message);
}
inline AppError not_found(const std::string& message) {
  return AppError("NOT_FOUND", message);
}
inline AppError forbidden(const std::string& message) {
  return AppError("FORBIDDEN", message);
}
inline AppError conflict(const std::string& message) {
  return AppError("STATE_CONFLICT", message);
}

// 以"分"为单位的金额值对象，避免浮点误差（REQ-021、REQ-027）。
class Money {
 public:
  constexpr Money() : cents_(0) {}
  static constexpr Money from_cents(std::int64_t cents) { return Money(cents); }
  static Money parse(const std::string& text);
  static Money yuan(std::int64_t yuan) { return Money(yuan * 100); }

  std::int64_t cents() const { return cents_; }
  std::string to_string() const;

  Money operator+(const Money& other) const { return Money(cents_ + other.cents_); }
  Money operator-(const Money& other) const { return Money(cents_ - other.cents_); }
  Money operator-() const { return Money(-cents_); }
  bool operator==(const Money& other) const { return cents_ == other.cents_; }
  bool operator!=(const Money& other) const { return cents_ != other.cents_; }
  bool operator<(const Money& other) const { return cents_ < other.cents_; }
  bool operator>(const Money& other) const { return cents_ > other.cents_; }
  bool operator<=(const Money& other) const { return cents_ <= other.cents_; }
  bool operator>=(const Money& other) const { return cents_ >= other.cents_; }

  // 平均分摊：先整除，余数按参与顺序每人补 1 分，合计恒等于总额。
  static std::vector<Money> split_average(const Money& total, std::size_t count);

 private:
  explicit constexpr Money(std::int64_t cents) : cents_(cents) {}
  std::int64_t cents_;
};

}  // namespace ledger
