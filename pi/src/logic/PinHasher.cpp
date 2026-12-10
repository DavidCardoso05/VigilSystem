#include "vigil/logic/PinHasher.hpp"

#include <openssl/crypto.h>  // CRYPTO_memcmp
#include <openssl/evp.h>     // PKCS5_PBKDF2_HMAC, EVP_sha256
#include <sys/random.h>      // getrandom

#include <cerrno>
#include <cstddef>
#include <stdexcept>
#include <system_error>

namespace vigil {

namespace {

constexpr std::string_view kPrefix = "pbkdf2_sha256$";
constexpr char kHex[] = "0123456789abcdef";

template <std::size_t N>
void appendHex(std::string& out, const std::array<std::uint8_t, N>& bytes) {
    for (std::uint8_t b : bytes) {
        out.push_back(kHex[b >> 4]);
        out.push_back(kHex[b & 0x0F]);
    }
}

int hexValue(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;  // only lowercase is ever written by format()
}

template <std::size_t N>
bool parseHex(std::string_view text, std::array<std::uint8_t, N>& out) {
    if (text.size() != 2 * N) {
        return false;
    }
    for (std::size_t i = 0; i < N; ++i) {
        const int hi = hexValue(text[2 * i]);
        const int lo = hexValue(text[2 * i + 1]);
        if (hi < 0 || lo < 0) {
            return false;
        }
        out[i] = static_cast<std::uint8_t>((hi << 4) | lo);
    }
    return true;
}

}  // namespace

PinHash PinHasher::hash(const PinDigits& pin, std::uint32_t iterations) {
    std::array<std::uint8_t, 16> salt{};
    std::size_t got = 0;
    while (got < salt.size()) {
        const ssize_t n = getrandom(salt.data() + got, salt.size() - got, 0);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            throw std::system_error(errno, std::generic_category(), "PinHasher: getrandom");
        }
        got += static_cast<std::size_t>(n);
    }
    return derive(pin, salt, iterations);
}

PinHash PinHasher::derive(const PinDigits& pin, const std::array<std::uint8_t, 16>& salt,
                          std::uint32_t iterations) {
    PinHash h;
    h.iterations = iterations;
    h.salt = salt;
    const int ok = PKCS5_PBKDF2_HMAC(pin.data(), static_cast<int>(pin.size()), salt.data(),
                                     static_cast<int>(salt.size()), static_cast<int>(iterations),
                                     EVP_sha256(), static_cast<int>(h.key.size()), h.key.data());
    if (ok != 1) {
        throw std::runtime_error("PinHasher: PBKDF2 failed");
    }
    return h;
}

bool PinHasher::verify(const PinDigits& pin, const PinHash& stored) {
    const PinHash candidate = derive(pin, stored.salt, stored.iterations);
    return CRYPTO_memcmp(candidate.key.data(), stored.key.data(), stored.key.size()) == 0;
}

std::string PinHasher::format(const PinHash& h) {
    std::string out(kPrefix);
    out += std::to_string(h.iterations);
    out.push_back('$');
    appendHex(out, h.salt);
    out.push_back('$');
    appendHex(out, h.key);
    return out;
}

std::optional<PinHash> PinHasher::parse(std::string_view text) {
    if (text.substr(0, kPrefix.size()) != kPrefix) {
        return std::nullopt;
    }
    text.remove_prefix(kPrefix.size());

    const std::size_t d1 = text.find('$');
    if (d1 == std::string_view::npos || d1 == 0 || d1 > 7) {  // at most 7 digits (≤ 1 000 000)
        return std::nullopt;
    }
    std::uint32_t iterations = 0;
    for (char c : text.substr(0, d1)) {
        if (c < '0' || c > '9') {
            return std::nullopt;
        }
        iterations = iterations * 10 + static_cast<std::uint32_t>(c - '0');
    }
    if (iterations == 0 || iterations > kMaxIterations) {
        return std::nullopt;
    }
    text.remove_prefix(d1 + 1);

    const std::size_t d2 = text.find('$');
    if (d2 == std::string_view::npos) {
        return std::nullopt;
    }
    PinHash h;
    h.iterations = iterations;
    if (!parseHex(text.substr(0, d2), h.salt) || !parseHex(text.substr(d2 + 1), h.key)) {
        return std::nullopt;
    }
    return h;
}

}  // namespace vigil
