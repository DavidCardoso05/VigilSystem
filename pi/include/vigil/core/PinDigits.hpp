#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace vigil {

class PinDigits{
    public:
        static constexpr std::size_t kMax = 8; //the maximum number of digits in a pin is 8

        PinDigits() = default;

        // Stores n digits. Returns false, and stores nothing, if n > kMax or a character is not
        // '0'..'9'. Whether the length is a valid PIN length (4-6) is decided by AlarmLogic.
        bool assign(const char* digits, std::size_t n);

        std::size_t size() const {return n_; }
        const char* data() const {return d_.data(); }
        bool empty() const {return n_ == 0;}

        // Copies are allowed: BlockingQueue::tryPush() copies the Event into its slot.
        PinDigits (const PinDigits&) = default;
        PinDigits& operator = (const PinDigits&) = default;

        // Copy then wipe the source
        PinDigits (PinDigits&& other) noexcept;
        PinDigits& operator = (PinDigits&& other) noexcept;

        ~PinDigits();
    
    private: 
        void wipe() noexcept;

        std::array<char, kMax> d_{};
        std::uint8_t n_ = 0;
};
} //namespace vigil