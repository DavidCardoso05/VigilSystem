#include "vigil/devices/PinEntry.hpp"

#include <algorithm>

namespace vigil {

PinEntry::PinEntry(PinEntryConfig config) : config_(config) {}

void PinEntry::wipe() {
    // The digits are a secret: overwrite them before releasing the memory.
    std::fill(digits_.begin(), digits_.end(), '\0');
    digits_.clear();
}

bool PinEntry::expire(Time now) {
    if (!digits_.empty() && now - lastKey_ >= config_.timeout) {
        wipe();
        return true;
    }
    return false;
}

KeyEffect PinEntry::press(char key, Time now) {
    const bool expired = expire(now);

    if (key == '*') {
        wipe();
        lastKey_ = now;
        return KeyEffect::CLEARED;
    }

    if (key == '#') {
        lastKey_ = now;
        return digits_.empty() ? KeyEffect::IGNORED : KeyEffect::SUBMITTED;
    }

    if (key >= '0' && key <= '9') {
        lastKey_ = now;
        if (digits_.size() >= config_.maxDigits) {
            return KeyEffect::IGNORED;
        }
        digits_.push_back(key);
        return KeyEffect::DIGIT_ADDED;
    }
    if (digits_.size() >= config_.maxDigits) {
        return KeyEffect::BUFFER_FULL;
    }

    return expired ? KeyEffect::CLEARED : KeyEffect::IGNORED;
            
}

std::string PinEntry::takePin() {
    std::string pin = digits_;
    wipe();
    return pin;
}

}  // namespace vigil