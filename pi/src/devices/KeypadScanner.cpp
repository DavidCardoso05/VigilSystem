#include "vigil/devices/KeypadScanner.hpp"

namespace vigil {
namespace {

constexpr char kKeymap[kKeypadRows][kKeypadColumns] = {
    {'1', '2', '3'},
    {'4', '5', '6'},
    {'7', '8', '9'},
    {'*', '0', '#'},
};

}  // namespace

KeypadScanner::KeypadScanner(const std::array<IGpioInput*, kKeypadRows>& rows,
                             const std::array<IGpioOutput*, kKeypadColumns>& columns,
                             KeypadConfig config)
    : rows_(rows), columns_(columns), config_(config) {
    for (IGpioOutput* column : columns_) {
        column->write(Level::HIGH);  // released: no column drives the rows
    }
}

std::optional<char> KeypadScanner::readRaw() {
    std::optional<char> found;
    int keysDown = 0;
    for (int column = 0; column < kKeypadColumns; ++column) {
        columns_[column]->write(Level::LOW);
        for (int row = 0; row < kKeypadRows; ++row) {
            if (rows_[row]->read() == Level::LOW) {
                found = kKeymap[row][column];
                ++keysDown;
            }
        }
        columns_[column]->write(Level::HIGH);
    }
    if (keysDown != 1) {
        return std::nullopt;
    }
    return found;
}

std::optional<char> KeypadScanner::scan() {
    const std::optional<char> raw = readRaw();

    if (raw == candidate_) {
        if (candidateScans_ < config_.confirmScans) {
            ++candidateScans_;
        }
    } else {
        candidate_ = raw;
        candidateScans_ = 1;
    }

    if (candidateScans_ >= config_.confirmScans && candidate_ != stable_) {
        stable_ = candidate_;
        return stable_;  // empty when the confirmed change is a release
    }
    return std::nullopt;
}

}  // namespace vigil