#pragma once

#include <array>
#include <cstddef>

#include "vigil/core/PinDigits.hpp"
#include "vigil/core/Time.hpp"

namespace vigil {

struct PinEntryConfig {
    // More digits than a PIN can have so that the user can type a few extra digits and then backspace to correct mistakes.
    // Values above PinDigits::kMax are treated as PinDigits::kMax.
    std::size_t maxDigits = PinDigits::kMax;
    Duration timeout = std::chrono::seconds(10); // Time without a key after which a half-typed PIN is thrown away.
};

enum class KeyEffect {
    IGNORED,      // nothing changed
    DIGIT_ADDED,
    CLEARED,      // '*' pressed, or the entry had timed out
    SUBMITTED,    // '#' digits are ready for takePin()
    BUFFER_FULL,  // a digit arrived with the buffer full: not stored
};

// Collects the keys of one PIN attempt. It only checks the size not the content.
// The digits live in a fixed buffer (no allocation in the 15 ms loop) that is wiped whenever
// it is emptied, and leave only as a PinDigits, which wipes itself.
class PinEntry {
public:
    explicit PinEntry(PinEntryConfig config = {});
    ~PinEntry();

    PinEntry(const PinEntry&) = delete;
    PinEntry& operator=(const PinEntry&) = delete;

    // Feed one confirmed key. An entry that has been idle for longer than the timeout is
    // dropped before the key is looked at, so an old half-typed PIN never joins a new one.
    KeyEffect press(char key, Time now);

    // True when a half-typed PIN was waiting and has now expired (and was discarded).
    bool expire(Time now);

    // Hands out the digits after SUBMITTED and wipes the buffer.
    PinDigits takePin();

    bool empty() const { return count_ == 0; }

private:
    void wipe() noexcept;

    PinEntryConfig config_;
    std::array<char, PinDigits::kMax> digits_{};
    std::size_t count_ = 0;
    Time lastKey_{};
};

}  // namespace vigil