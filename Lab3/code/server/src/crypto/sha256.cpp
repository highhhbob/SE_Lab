#include "ledger/crypto/sha256.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <stdexcept>

#include <string>

#include "ledger/common/random.h"

namespace ledger {
namespace {

constexpr std::uint32_t K[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4,
    0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe,
    0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f,
    0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7,
    0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc,
    0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b,
    0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116,
    0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7,
    0xc67178f2};

inline std::uint32_t rotr(std::uint32_t value, int bits) {
  return (value >> bits) | (value << (32 - bits));
}

class Sha256 {
 public:
  Sha256() { reset(); }

  void update(const std::uint8_t* data, std::size_t length) {
    total_ += length;
    while (length > 0) {
      const std::size_t take = std::min(length, sizeof(buffer_) - buffered_);
      std::memcpy(buffer_ + buffered_, data, take);
      buffered_ += take;
      data += take;
      length -= take;
      if (buffered_ == sizeof(buffer_)) {
        transform(buffer_);
        buffered_ = 0;
      }
    }
  }

  std::array<std::uint8_t, 32> finish() {
    const std::uint64_t bit_length = total_ * 8;
    const std::uint8_t pad = 0x80;
    update(&pad, 1);
    const std::uint8_t zero = 0x00;
    while (buffered_ != 56) update(&zero, 1);
    std::uint8_t length_bytes[8];
    for (int i = 0; i < 8; ++i) {
      length_bytes[7 - i] = static_cast<std::uint8_t>(bit_length >> (i * 8));
    }
    update(length_bytes, 8);
    std::array<std::uint8_t, 32> digest{};
    for (int i = 0; i < 8; ++i) {
      digest[i * 4] = static_cast<std::uint8_t>(state_[i] >> 24);
      digest[i * 4 + 1] = static_cast<std::uint8_t>(state_[i] >> 16);
      digest[i * 4 + 2] = static_cast<std::uint8_t>(state_[i] >> 8);
      digest[i * 4 + 3] = static_cast<std::uint8_t>(state_[i]);
    }
    return digest;
  }

 private:
  void reset() {
    state_ = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
              0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    total_ = 0;
    buffered_ = 0;
  }

  void transform(const std::uint8_t* block) {
    std::uint32_t w[64];
    for (int i = 0; i < 16; ++i) {
      w[i] = (static_cast<std::uint32_t>(block[i * 4]) << 24) |
             (static_cast<std::uint32_t>(block[i * 4 + 1]) << 16) |
             (static_cast<std::uint32_t>(block[i * 4 + 2]) << 8) |
             static_cast<std::uint32_t>(block[i * 4 + 3]);
    }
    for (int i = 16; i < 64; ++i) {
      const std::uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
      const std::uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
      w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    std::uint32_t a = state_[0], b = state_[1], c = state_[2], d = state_[3];
    std::uint32_t e = state_[4], f = state_[5], g = state_[6], h = state_[7];
    for (int i = 0; i < 64; ++i) {
      const std::uint32_t s1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
      const std::uint32_t ch = (e & f) ^ ((~e) & g);
      const std::uint32_t temp1 = h + s1 + ch + K[i] + w[i];
      const std::uint32_t s0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
      const std::uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
      const std::uint32_t temp2 = s0 + maj;
      h = g;
      g = f;
      f = e;
      e = d + temp1;
      d = c;
      c = b;
      b = a;
      a = temp1 + temp2;
    }
    state_[0] += a;
    state_[1] += b;
    state_[2] += c;
    state_[3] += d;
    state_[4] += e;
    state_[5] += f;
    state_[6] += g;
    state_[7] += h;
  }

  std::array<std::uint32_t, 8> state_{};
  std::uint64_t total_ = 0;
  std::uint8_t buffer_[64]{};
  std::size_t buffered_ = 0;
};

std::string to_hex(const std::uint8_t* data, std::size_t length) {
  static const char* digits = "0123456789abcdef";
  std::string result;
  result.reserve(length * 2);
  for (std::size_t i = 0; i < length; ++i) {
    result.push_back(digits[data[i] >> 4]);
    result.push_back(digits[data[i] & 0x0F]);
  }
  return result;
}

std::array<std::uint8_t, 32> sha256_bytes(const std::string& data) {
  Sha256 hasher;
  hasher.update(reinterpret_cast<const std::uint8_t*>(data.data()), data.size());
  return hasher.finish();
}

std::string hmac_bytes(const std::string& key, const std::string& data) {
  std::string block = key;
  if (block.size() > 64) {
    const auto hashed = sha256_bytes(block);
    block.assign(reinterpret_cast<const char*>(hashed.data()), hashed.size());
  }
  block.resize(64, '\0');
  std::string inner(64, '\0');
  std::string outer(64, '\0');
  for (std::size_t i = 0; i < 64; ++i) {
    inner[i] = static_cast<char>(block[i] ^ 0x36);
    outer[i] = static_cast<char>(block[i] ^ 0x5c);
  }
  const auto inner_hash = sha256_bytes(inner + data);
  const std::string inner_digest(reinterpret_cast<const char*>(inner_hash.data()),
                                 inner_hash.size());
  const auto outer_hash = sha256_bytes(outer + inner_digest);
  return std::string(reinterpret_cast<const char*>(outer_hash.data()), outer_hash.size());
}

}  // namespace

std::string sha256_hex(const std::string& data) {
  const auto digest = sha256_bytes(data);
  return to_hex(digest.data(), digest.size());
}

std::string hmac_sha256_hex(const std::string& key, const std::string& data) {
  const std::string digest = hmac_bytes(key, data);
  return to_hex(reinterpret_cast<const std::uint8_t*>(digest.data()), digest.size());
}

std::string pbkdf2_sha256_hex(const std::string& password, const std::string& salt,
                              int iterations, std::size_t out_bytes) {
  if (iterations <= 0) throw std::invalid_argument("iterations must be positive");
  std::string result;
  std::uint32_t block_index = 1;
  while (result.size() < out_bytes * 2) {
    std::string message = salt;
    message.push_back(static_cast<char>(block_index >> 24));
    message.push_back(static_cast<char>(block_index >> 16));
    message.push_back(static_cast<char>(block_index >> 8));
    message.push_back(static_cast<char>(block_index));
    std::string u = hmac_bytes(password, message);
    std::string t = u;
    for (int i = 1; i < iterations; ++i) {
      u = hmac_bytes(password, u);
      for (std::size_t j = 0; j < t.size(); ++j) t[j] = static_cast<char>(t[j] ^ u[j]);
    }
    result += to_hex(reinterpret_cast<const std::uint8_t*>(t.data()), t.size());
    ++block_index;
  }
  result.resize(out_bytes * 2);
  return result;
}

std::string hash_password(const std::string& password) {
  constexpr int kIterations = 10000;
  const std::string salt = random_hex(16);
  const std::string digest = pbkdf2_sha256_hex(password, salt, kIterations);
  return "pbkdf2_sha256$" + std::to_string(kIterations) + "$" + salt + "$" + digest;
}

bool verify_password(const std::string& password, const std::string& stored) {
  const std::string prefix = "pbkdf2_sha256$";
  if (stored.rfind(prefix, 0) != 0) return false;
  const std::size_t first = stored.find('$', prefix.size());
  if (first == std::string::npos) return false;
  const std::size_t second = stored.find('$', first + 1);
  if (second == std::string::npos) return false;
  const int iterations = std::stoi(stored.substr(prefix.size(), first - prefix.size()));
  const std::string salt = stored.substr(first + 1, second - first - 1);
  const std::string expected = stored.substr(second + 1);
  if (expected.size() % 2 != 0) return false;
  const std::string actual = pbkdf2_sha256_hex(password, salt, iterations, expected.size() / 2);
  if (actual.size() != expected.size()) return false;
  unsigned diff = 0;
  for (std::size_t i = 0; i < actual.size(); ++i) {
    diff |= static_cast<unsigned>(actual[i] ^ expected[i]);
  }
  return diff == 0;
}

}  // namespace ledger
