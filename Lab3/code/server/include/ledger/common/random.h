#pragma once

#include <string>

namespace ledger {

// 随机串：令牌、邀请码、邮箱验证码。使用 std::random_device 播种，
// 原型阶段足够；生产环境应替换为操作系统 CSPRNG。
std::string random_hex(std::size_t bytes);
std::string random_invite_code();
std::string random_email_code();
std::string random_token();

}  // namespace ledger
