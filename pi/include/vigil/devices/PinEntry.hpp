#pragma once

#include <cstddef>
#include <string>

#include "vigil/core/Time.hpp"

namespace vigil {

struct PinEntryConfig {
    // More digits than a PIN can have so that the user can type a few extra digits and then backspace to correct mistakes.
    std::size_t maxDigits = 8;
    Duration timeout = std::chrono::seconds(10); // Time without a key after which a half-typed PIN is thrown away.
};

enum class KeyEffect {
    IGNORED,      // nothing changed 
    DIGIT_ADDED,
    CLEARED,      // '*' pressed, or the entry had timed out
    SUBMITTED,    // '#' digits are ready for takePin()
    BUFFER_FULL,  // a digit arrived with the buffer full: not stored, the caller plays the error beep
};

// Collects the keys of one PIN attempt. It only checks the size not the content.
class PinEntry {
public:
    explicit PinEntry(PinEntryConfig config = {});

    // Feed one confirmed key. An entry that has been idle for longer than the timeout is
    // dropped before the key is looked at, so an old half-typed PIN never joins a new one.
    KeyEffect press(char key, Time now);

    // True when a half-typed PIN was waiting and has now expired (and was discarded).
    bool expire(Time now);

    // Hands out the digits after SUBMITTED and wipes the buffer.
    std::string takePin();

    bool empty() const { return digits_.empty(); }

private:
    void wipe();

    PinEntryConfig config_;
    std::string digits_;
    Time lastKey_{};
};

}  // namespace vigil