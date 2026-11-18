#pragma once

#include <cstdint>
#include <string>

namespace ledger {

// 统一时间工具：数据库存储 Unix 秒，业务日期使用 yyyy-mm-dd 本地日期。
std::int64_t now_epoch();
std::int64_t add_seconds(std::int64_t epoch, std::int64_t seconds);
std::int64_t add_minutes(std::int64_t epoch, std::int64_t minutes);
std::int64_t add_hours(std::int64_t epoch, std::int64_t hours);
std::int64_t add_days(std::int64_t epoch, std::int64_t days);

std::string format_local_date(std::int64_t epoch);
std::string format_local_datetime(std::int64_t epoch);
std::string format_utc_iso(std::int64_t epoch);
std::string today_local();
bool is_valid_date(const std::string& text);

}  // namespace ledger
