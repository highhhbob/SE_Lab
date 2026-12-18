#include "ledger/common/errors.h"

#include <cctype>
#include <cstdlib>
#include <limits>

#include <string>

#include <vector>

namespace ledger {

Money Money::parse(const std::string& text) {
  std::size_t begin = 0;
  std::size_t end = text.size();
  while (begin < end && std::isspace(static_cast<unsigned char>(text[begin]))) ++begin;
  while (end > begin && std::isspace(static_cast<unsigned char>(text[end - 1]))) --end;
  if (begin == end) throw validation_error("amount is empty");

  bool negative = false;
  std::size_t pos = begin;
  if (text[pos] == '+' || text[pos] == '-') {
    negative = text[pos] == '-';
    ++pos;
  }
  std::int64_t integer_part = 0;
  std::int64_t fraction = 0;
  int fraction_digits = 0;
  bool seen_dot = false;
  bool seen_digit = false;
  for (; pos < end; ++pos) {
    const char ch = text[pos];
    if (ch == '.') {
      if (seen_dot) throw validation_error("amount has more than one decimal point");
      seen_dot = true;
      continue;
    }
    if (!std::isdigit(static_cast<unsigned char>(ch))) {
      throw validation_error("amount contains non-digit characters");
    }
    seen_digit = true;
    const int digit = ch - '0';
    if (seen_dot) {
      if (++fraction_digits > 2) throw validation_error("amount has more than 2 decimals");
      fraction = fraction * 10 + digit;
    } else {
      if (integer_part > (std::numeric_limits<std::int64_t>::max() - digit) / 10) {
        throw validation_error("amount is too large");
      }
      integer_part = integer_part * 10 + digit;
    }
  }
  if (!seen_digit) throw validation_error("amount has no digits");
  while (fraction_digits < 2) {
    fraction *= 10;
    ++fraction_digits;
  }
  if (integer_part > (std::numeric_limits<std::int64_t>::max() - fraction) / 100) {
    throw validation_error("amount is too large");
  }
  const std::int64_t total = integer_part * 100 + fraction;
  return Money::from_cents(negative ? -total : total);
}

std::string Money::to_string() const {
  const bool negative = cents_ < 0;
  const std::int64_t absolute = negative ? -cents_ : cents_;
  const std::int64_t yuan = absolute / 100;
  const int fen = static_cast<int>(absolute % 100);
  std::string result = negative ? "-" : "";
  result += std::to_string(yuan);
  result += '.';
  result += static_cast<char>('0' + fen / 10);
  result += static_cast<char>('0' + fen % 10);
  return result;
}

std::vector<Money> Money::split_average(const Money& total, std::size_t count) {
  if (count == 0) throw validation_error("participants must not be empty");
  if (total.cents() < 0) throw validation_error("amount must be positive");
  const std::int64_t base = total.cents() / static_cast<std::int64_t>(count);
  const std::int64_t remainder = total.cents() % static_cast<std::int64_t>(count);
  std::vector<Money> shares;
  shares.reserve(count);
  for (std::size_t i = 0; i < count; ++i) {
    const std::int64_t extra = static_cast<std::int64_t>(i) < remainder ? 1 : 0;
    shares.push_back(Money::from_cents(base + extra));
  }
  return shares;
}

}  // namespace ledger
