// L1 tests for formatIsoUtc.
#include <gtest/gtest.h>

#include <chrono>

#include "vigil/core/IsoTime.hpp"

using namespace vigil;
using std::chrono::system_clock;

namespace {

system_clock::time_point at(long long secondsSinceEpoch) {
    return system_clock::time_point{std::chrono::seconds{secondsSinceEpoch}};
}

}  // namespace

TEST(IsoTime, EpochIsMidnightJanuaryFirst1970) {
    EXPECT_EQ(formatIsoUtc(at(0)), "1970-01-01T00:00:00Z");
}

TEST(IsoTime, KnownDateIsExact) {
    EXPECT_EQ(formatIsoUtc(at(1797328800)), "2026-12-15T10:00:00Z");  // date -u -d ... +%s
}

TEST(IsoTime, FractionsOfASecondAreDropped) {
    const auto t = at(1797328800) + std::chrono::milliseconds{999};
    EXPECT_EQ(formatIsoUtc(t), "2026-12-15T10:00:00Z");  // never rounded up to :01
}
