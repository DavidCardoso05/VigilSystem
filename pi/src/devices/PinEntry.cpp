#include "vigil/devices/PinEntry.hpp"

#include <string.h>  // explicit_bzero (glibc >= 2.25)

namespace vigil {

PinEntry::PinEntry(PinEntryConfig config) : config_(config) {
    if (config_.maxDigits > PinDigits::kMax) {
        config_.maxDigits = PinDigits::kMax;
    }
}

PinEntry::~PinEntry() { wipe(); }

void PinEntry::wipe() noexcept {
    // The digits are a secret: explicit_bzero is never optimised away.
    explicit_bzero(digits_.data(), digits_.size());
    count_ = 0;
}

bool PinEntry::expire(Time now) {
    if (count_ != 0 && now - lastKey_ >= config_.timeout) {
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
        return count_ == 0 ? KeyEffect::IGNORED : KeyEffect::SUBMITTED;
    }
    if (key >= '0' && key <= '9') {
        lastKey_ = now;
        if (count_ >= config_.maxDigits) {
            return KeyEffect::BUFFER_FULL;
        }
        digits_[count_] = key;
        ++count_;
        return KeyEffect::DIGIT_ADDED;
    }
    return expired ? KeyEffect::CLEARED : KeyEffect::IGNORED;
}

PinDigits PinEntry::takePin() {
    PinDigits pin;
    pin.assign(digits_.data(), count_);  // only '0'..'9' and at most kMax: always accepted
    wipe();
    return pin;
}

}  // namespace vigil