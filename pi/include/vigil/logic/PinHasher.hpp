#pragma once
// PinHasher: PBKDF2-HMAC-SHA256 for PINs (Master Context §E.4, DEC-023 C2).
//
// Pure computation, no state. OpenSSL is used only in PinHasher.cpp; this header does not
// include it, so changing the library touches one file.
//
// Cost: one hash or verification takes ≈ 20-50 ms on the Pi with 20 000 iterations (to be
// measured, N-8). It runs in AlarmControllerThread (DEC-023 C1); PinGuard's lockout bounds
// how many can run in a row.
//
// Stored form (§E.4): "pbkdf2_sha256$<iterations>$<32 hex: salt>$<64 hex: hash>".

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include "vigil/core/PinDigits.hpp"
#include "vigil/core/PinHash.hpp"

namespace vigil {

class PinHasher {
public:
    static constexpr std::uint32_t kIterations = 20000;      // §E.4; to be measured (N-8)
    static constexpr std::uint32_t kMaxIterations = 1000000; // parse() refuses more: a corrupt
                                                             // row must not block FIFO 80 for minutes

    // New hash with a fresh 16-byte salt from the kernel (getrandom).
    // Throws std::system_error if no random bytes can be read, std::runtime_error if OpenSSL fails.
    static PinHash hash(const PinDigits& pin, std::uint32_t iterations = kIterations);

    // The PBKDF2 itself, with a given salt (used by hash() and by the reference test).
    static PinHash derive(const PinDigits& pin, const std::array<std::uint8_t, 16>& salt,
                          std::uint32_t iterations);

    // True if pin matches stored. Uses stored.iterations; compares in constant time.
    static bool verify(const PinDigits& pin, const PinHash& stored);

    // Text form for the database, and back. parse() returns nullopt if the text is malformed.
    // Not for the real-time path: format() allocates a std::string.
    static std::string format(const PinHash& h);
    static std::optional<PinHash> parse(std::string_view text);
};

}  // namespace vigil
