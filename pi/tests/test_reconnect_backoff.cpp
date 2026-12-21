// L1 tests for ReconnectBackoff. Time is injected and the seed fixed, so the waits are
// deterministic; the tests still check bounds, not exact values, so they do not depend on
// how the standard library draws the random numbers.
#include <gtest/gtest.h>

#include <chrono>

#include "vigil/net/ReconnectBackoff.hpp"

using namespace vigil;

namespace {

const Time T0 = Time{} + std::chrono::hours(1);

long waitMs(const ReconnectBackoff& b, Time from) {
    return static_cast<long>(
        std::chrono::duration_cast<std::chrono::milliseconds>(b.nextAttempt() - from).count());
}

}  // namespace

TEST(ReconnectBackoff, FirstAttemptIsImmediate) {
    const ReconnectBackoff b{1};
    EXPECT_LE(b.nextAttempt(), T0);
}

TEST(ReconnectBackoff, BoundDoublesUpToSixtySeconds) {
    ReconnectBackoff b{1};
    const long expected[] = {1000, 2000, 4000, 8000, 16000, 32000, 60000, 60000};
    for (const long bound : expected) {
        EXPECT_EQ(b.bound().count(), bound);
        b.onFailure(T0);
    }
}

TEST(ReconnectBackoff, WaitIsBetweenHalfTheBoundAndTheBound) {
    for (std::uint32_t seed = 1; seed <= 20; ++seed) {
        ReconnectBackoff b{seed};
        for (int i = 0; i < 10; ++i) {
            const long bound = static_cast<long>(b.bound().count());
            b.onFailure(T0);
            const long w = waitMs(b, T0);
            EXPECT_GE(w, bound / 2) << "seed " << seed << " step " << i;
            EXPECT_LE(w, bound) << "seed " << seed << " step " << i;
            EXPECT_LE(w, 60000);
        }
    }
}

TEST(ReconnectBackoff, DifferentSeedsSpreadTheRetries) {
    // Many homes after a broker outage: not every Pi picks the same instant.
    ReconnectBackoff a{1};
    ReconnectBackoff b{2};
    bool differ = false;
    for (int i = 0; i < 6; ++i) {
        a.onFailure(T0);
        b.onFailure(T0);
        differ = differ || a.nextAttempt() != b.nextAttempt();
    }
    EXPECT_TRUE(differ);
}

TEST(ReconnectBackoff, StableSessionResetsTheBound) {
    ReconnectBackoff b{1};
    for (int i = 0; i < 5; ++i) {
        b.onFailure(T0);
    }
    b.onConnected(T0);
    b.onLost(T0 + ReconnectBackoff::kStableSession);
    // Reset to 1 s, then this loss scheduled with it: the next wait is at most 1 s.
    EXPECT_LE(waitMs(b, T0 + ReconnectBackoff::kStableSession), 1000);
    EXPECT_EQ(b.bound().count(), 2000);
}

TEST(ReconnectBackoff, ShortSessionsKeepGrowing) {
    // Accepted and dropped at once (e.g. two Pis with the same client id): no 1 s loop.
    ReconnectBackoff b{1};
    Time t = T0;
    for (int i = 0; i < 8; ++i) {
        b.onConnected(t);
        t += std::chrono::seconds(1);
        b.onLost(t);
        t = b.nextAttempt();
    }
    EXPECT_EQ(b.bound().count(), 60000);
}
