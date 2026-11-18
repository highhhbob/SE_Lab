#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace ledger {

// 轻量 SHA-256 / HMAC / PBKDF2 实现，仅依赖标准库，便于跨平台与单元测试。
std::string sha256_hex(const std::string& data);
std::string hmac_sha256_hex(const std::string& key, const std::string& data);
std::string pbkdf2_sha256_hex(const std::string& password, const std::string& salt,
                              int iterations, std::size_t out_bytes = 32);

// 存储格式：pbkdf2_sha256$<iterations>$<salt_hex>$<hash_hex>
std::string hash_password(const std::string& password);
bool verify_password(const std::string& password, const std::string& stored);

}  // namespace ledger
