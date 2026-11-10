#include "hashing.h"

#include <array>
#include <cstdint>
#include <vector>

#include <openssl/crypto.h>
#include <openssl/rand.h>
#include <openssl/sha.h>

namespace fam {

namespace {

constexpr char kHexDigits[] = "0123456789abcdef";

std::string to_hex(const unsigned char* data, std::size_t length)
{
    std::string out;
    out.resize(length * 2);
    for (std::size_t i = 0; i < length; ++i) {
        out[i * 2] = kHexDigits[data[i] >> 4];
        out[(i * 2) + 1] = kHexDigits[data[i] & 0x0F];
    }
    return out;
}

} // namespace

std::string sha256_hex(std::string_view data)
{
    std::array<unsigned char, SHA256_DIGEST_LENGTH> digest{};
    SHA256(reinterpret_cast<const unsigned char*>(data.data()),
           data.size(),
           digest.data());
    return to_hex(digest.data(), digest.size());
}

std::string install_id_hash(std::string_view salt, std::string_view installId)
{
    // The NUL separator matters: without it, salt "ab" + id "cd" and
    // salt "a" + id "bcd" would hash identically, and neither part has a
    // fixed length by contract.
    std::string input;
    input.reserve(salt.size() + 1 + installId.size());
    input.append(salt);
    input.push_back('\0');
    input.append(installId);
    return sha256_hex(input);
}

std::optional<std::string> random_hex(std::size_t bytes)
{
    std::vector<unsigned char> buffer(bytes);
    if (RAND_bytes(buffer.data(), static_cast<int>(bytes)) != 1) {
        return std::nullopt;
    }
    return to_hex(buffer.data(), buffer.size());
}

bool constant_time_equals(std::string_view lhs, std::string_view rhs)
{
    if (lhs.size() != rhs.size()) {
        return false;
    }
    return CRYPTO_memcmp(lhs.data(), rhs.data(), lhs.size()) == 0;
}

} // namespace fam
