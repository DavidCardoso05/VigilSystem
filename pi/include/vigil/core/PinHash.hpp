#pragma once

#include <array>
#include <cstdint>

namespace vigil {

struct PinHash {
    std::uint32_t iterations = 0;
    std::array<std::uint8_t, 16> salt{};
    std::array<std::uint8_t, 32> key{};
};

} //namespace vigil