#include "ledger/common/time.h"

#include <ctime>

#include <string>

namespace ledger {
namespace {
std::tm to_local(std::int64_t epoch) {
  const std::time_t value = static_cast<std::time_t>(epoch);
  std::tm tm_value{};
#ifdef _WIN32
  localtime_s(&tm_value, &value);
#else
  localtime_r(&value, &tm_value);
#endif
  return tm_value;
}
std::tm to_utc(std::int64_t epoch) {
  const std::time_t value = static_cast<std::time_t>(epoch);
  std::tm tm_value{};
#ifdef _WIN32
  gmtime_s(&tm_value, &value);
#else
  gmtime_r(&value, &tm_value);
#endif
  return tm_value;
}
}  // namespace

std::int64_t now_epoch() {
  return static_cast<std::int64_t>(std::time(nullptr));
}

std::int64_t add_seconds(std::int64_t epoch, std::int64_t seconds) { return epoch + seconds; }
std::int64_t add_minutes(std::int64_t epoch, std::int64_t minutes) {
  return epoch + minutes * 60;
}
std::int64_t add_hours(std::int64_t epoch, std::int64_t hours) { return epoch + hours * 3600; }
std::int64_t add_days(std::int64_t epoch, std::int64_t days) { return epoch + days * 86400; }

std::string format_local_date(std::int64_t epoch) {
  const std::tm tm_value = to_local(epoch);
  char buffer[16];
  std::strftime(buffer, sizeof(buffer), "%Y-%m-%d", &tm_value);
  return buffer;
}

std::string format_local_datetime(std::int64_t epoch) {
  const std::tm tm_value = to_local(epoch);
  char buffer[32];
  std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &tm_value);
  return buffer;
}

std::string format_utc_iso(std::int64_t epoch) {
  const std::tm tm_value = to_utc(epoch);
  char buffer[32];
  std::strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H:%M:%SZ", &tm_value);
  return buffer;
}

std::string today_local() { return format_local_date(now_epoch()); }

bool is_valid_date(const std::string& text) {
  if (text.size() != 10 || text[4] != '-' || text[7] != '-') return false;
  for (std::size_t i = 0; i < text.size(); ++i) {
    if (i == 4 || i == 7) continue;
    if (text[i] < '0' || text[i] > '9') return false;
  }
  const int year = std::stoi(text.substr(0, 4));
  const int month = std::stoi(text.substr(5, 2));
  const int day = std::stoi(text.substr(8, 2));
  if (year < 1900 || year > 2200 || month < 1 || month > 12 || day < 1 || day > 31) return false;
  static const int days_per_month[] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  int limit = days_per_month[month];
  const bool leap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
  if (month == 2 && leap) limit = 29;
  return day <= limit;
}

}  // namespace ledger
