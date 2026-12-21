#include "Hash.hpp"
#include <bcrypt.h>

namespace Hash {
    std::string hash(std::span<const uint8_t> bytes) {
        if (bytes.size() > (std::numeric_limits<ULONG>::max)())
            throw std::runtime_error("Injection hash input exceeds 32-bit size");
        std::array<uint8_t, 32> digest{};
        auto status = BCryptHash(BCRYPT_SHA256_ALG_HANDLE, nullptr, 0,
            const_cast<PUCHAR>(bytes.data()), static_cast<ULONG>(bytes.size()),
            digest.data(), static_cast<ULONG>(digest.size()));
        if (status < 0)
            throw std::runtime_error("Cannot hash injection input: NTSTATUS " + std::to_string(status));
        constexpr char hex[] = "0123456789abcdef";
        std::string result;
        for (auto b : digest) {
            result += hex[b >> 4];
            result += hex[b & 15];
        }
        return result;
    }
}
