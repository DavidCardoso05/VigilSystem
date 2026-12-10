#include "vigil/core/PinDigits.hpp"

#include <string.h>  // explicit_bzero (glibc >= 2.25)

namespace vigil {

bool PinDigits::assign(const char* digits, std::size_t n) {
    if (n > kMax) {
        return false;
    }
    for (std::size_t i = 0; i < n; ++i) {
        if (digits[i] < '0' || digits[i] > '9') {
            return false;
        }
    }
    wipe();
    for (std::size_t i = 0; i < n; ++i) {
        d_[i] = digits[i];
    }
    n_ = static_cast<std::uint8_t>(n);
    return true;
}

PinDigits::PinDigits(PinDigits&& other) noexcept : d_(other.d_), n_(other.n_) {
    other.wipe();
}

PinDigits& PinDigits::operator=(PinDigits&& other) noexcept {
    if (this != &other) {
        d_ = other.d_;
        n_ = other.n_;
        other.wipe();
    }
    return *this;
}

PinDigits::~PinDigits() { wipe(); }

void PinDigits::wipe() noexcept {
    explicit_bzero(d_.data(), d_.size());
    n_ = 0;
}

}  // namespace vigil
