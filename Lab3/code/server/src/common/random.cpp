#include "ledger/common/random.h"

#include <random>

#include <string>

namespace ledger {
namespace {
std::mt19937_64& engine() {
  thread_local std::mt19937_64 rng([] {
    std::random_device device;
    std::seed_seq seed{device(), device(), device(), device()};
    return std::mt19937_64(seed);
  }());
  return rng;
}
}  // namespace

std::string random_hex(std::size_t bytes) {
  static const char* digits = "0123456789abcdef";
  std::string result;
  result.reserve(bytes * 2);
  for (std::size_t i = 0; i < bytes; ++i) {
    const auto value = static_cast<unsigned>(engine()() & 0xFF);
    result.push_back(digits[value >> 4]);
    result.push_back(digits[value & 0x0F]);
  }
  return result;
}

std::string random_token() { return random_hex(32); }

std::string random_invite_code() {
  static const char* alphabet = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
  std::uniform_int_distribution<std::size_t> pick(0, 31);
  std::string code;
  for (int i = 0; i < 8; ++i) {
    if (i == 4) code.push_back('-');
    code.push_back(alphabet[pick(engine())]);
  }
  return code;
}

std::string random_email_code() {
  std::uniform_int_distribution<int> pick(0, 999999);
  const int value = pick(engine());
  std::string code = std::to_string(value);
  code.insert(0, 6 - code.size(), '0');
  return code;
}

}  // namespace ledger
