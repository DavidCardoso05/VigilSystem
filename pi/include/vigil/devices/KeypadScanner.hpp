#pragma once

#include <array>
#include <optional>

#include "vigil/hw/IGpioInput.hpp"
#include "vigil/hw/IGpioOutput.hpp"

namespace vigil {

constexpr int kKeypadRows = 4;
constexpr int kKeypadColumns = 3;

struct KeypadConfig {
    // Consecutive scans that must agree before a key press (or release).
    // At the 15 ms scan period, 2 scans filter contact bounce without feeling slow.
    int confirmScans = 2;
};

// Scans a 3x4 matrix keypad. Rows are inputs with pull-ups columns are open-drain outputs. Releasing
// instead of driving HIGH means two keys pressed together can never short a HIGH column to a LOW one.
class KeypadScanner {
public:
    KeypadScanner(const std::array<IGpioInput*, kKeypadRows>& rows, const std::array<IGpioOutput*, kKeypadColumns>& columns, KeypadConfig config = {});
    // Call once per scan period. Returns the key only on the scan that confirms the press, so
    // holding a key down produces one key, not a stream of repeats.
    std::optional<char> scan();

private:
    // One raw pass over the matrix. Empty when no key is down or when several are.
    std::optional<char> readRaw();

    std::array<IGpioInput*, kKeypadRows> rows_;
    std::array<IGpioOutput*, kKeypadColumns> columns_;
    KeypadConfig config_;

    std::optional<char> candidate_;  // what the last scans have been showing
    int candidateScans_ = 0;
    std::optional<char> stable_;  // what has been confirmed (key held, or nothing)
};

}  // namespace vigil