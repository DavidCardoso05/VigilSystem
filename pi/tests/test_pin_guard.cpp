// L1 tests for PinGuard (§E.4, DEC-023 C3). Time is injected.
#include <gtest/gtest.h>

#include <variant>

#include "vigil/logic/PinGuard.hpp"

using namespace vigil;

namespace {

const Time T0{};
Time at(long ms) { return T0 + Duration{ms}; }
constexpr Duration kLockout{300000};

void expectRecords(const FsmActions& a, std::initializer_list<RecordEvent> expected) {
    ASSERT_EQ(a.commCount, expected.size());
    std::size_t i = 0;
    for (const RecordEvent& e : expected) {
        ASSERT_TRUE(std::holds_alternative<RecordEvent>(a.comm[i]));
        EXPECT_TRUE(std::get<RecordEvent>(a.comm[i]) == e) << "record " << i << " differs";
        ++i;
    }
}

// Four wrong PINs from the keypad, at T0.
PinGuard withFourFailures() {
    PinGuard g{PinGuardConfig{}};
    for (int i = 0; i < 4; ++i) {
        g.onWrong(EventSource::LOCAL, T0);
    }
    return g;
}

}  // namespace

// G1 ---------------------------------------------------------------------------
TEST(PinGuard, StartsUnlocked) {
    PinGuard g{PinGuardConfig{}};
    EXPECT_FALSE(g.lockedOut(T0));
    EXPECT_FALSE(g.nextDeadline().has_value());
}

// G2 ---------------------------------------------------------------------------
TEST(PinGuard, WrongPinIsRecordedWithItsSource) {
    PinGuard g{PinGuardConfig{}};
    expectRecords(g.onWrong(EventSource::LOCAL, T0),
                  {RecordEvent{EventLogType::WRONG_PIN, EventLogDetail::LOCAL}});
    expectRecords(g.onWrong(EventSource::REMOTE, T0),
                  {RecordEvent{EventLogType::WRONG_PIN, EventLogDetail::REMOTE}});
    EXPECT_FALSE(g.lockedOut(T0));
}

// G3 ---------------------------------------------------------------------------
TEST(PinGuard, FifthWrongLocksAndAlerts) {
    PinGuard g = withFourFailures();
    const FsmActions a = g.onWrong(EventSource::LOCAL, at(1000));
    // The attempt first, then its consequence.
    expectRecords(a, {RecordEvent{EventLogType::WRONG_PIN, EventLogDetail::LOCAL},
                      RecordEvent{EventLogType::PIN_LOCKOUT, EventLogDetail::LOCAL}});
    EXPECT_TRUE(g.lockedOut(at(1000)));
    EXPECT_EQ(g.nextDeadline(), at(1000) + kLockout);
}

// G4 ---------------------------------------------------------------------------
TEST(PinGuard, CorrectPinResetsTheCounter) {
    PinGuard g = withFourFailures();
    g.onCorrect();
    for (int i = 0; i < 4; ++i) {
        g.onWrong(EventSource::LOCAL, at(1));
    }
    EXPECT_FALSE(g.lockedOut(at(1)));  // 4 after the reset: still below 5
}

// G5 ---------------------------------------------------------------------------
TEST(PinGuard, CounterIsSharedByKeypadAndApp) {
    PinGuard g{PinGuardConfig{}};
    g.onWrong(EventSource::LOCAL, T0);
    g.onWrong(EventSource::REMOTE, T0);
    g.onWrong(EventSource::LOCAL, T0);
    g.onWrong(EventSource::REMOTE, T0);
    const FsmActions a = g.onWrong(EventSource::REMOTE, T0);
    // The alert carries the source of the 5th attempt.
    expectRecords(a, {RecordEvent{EventLogType::WRONG_PIN, EventLogDetail::REMOTE},
                      RecordEvent{EventLogType::PIN_LOCKOUT, EventLogDetail::REMOTE}});
    EXPECT_TRUE(g.lockedOut(T0));
}

// G6 ---------------------------------------------------------------------------
TEST(PinGuard, StaysLockedUntilTheDeadline) {
    PinGuard g = withFourFailures();
    g.onWrong(EventSource::LOCAL, T0);
    g.onTick(T0 + kLockout - Duration{1});
    EXPECT_TRUE(g.lockedOut(T0 + kLockout - Duration{1}));
    EXPECT_FALSE(g.lockedOut(T0 + kLockout));  // ends exactly at the deadline
}

// G7 ---------------------------------------------------------------------------
TEST(PinGuard, LockoutEndResetsTheCounterSilently) {
    PinGuard g = withFourFailures();
    g.onWrong(EventSource::LOCAL, T0);
    g.onTick(T0 + kLockout);  // logs nothing: onTick returns no actions at all
    EXPECT_FALSE(g.lockedOut(T0 + kLockout));
    EXPECT_FALSE(g.nextDeadline().has_value());
    // A fresh count: one more wrong PIN does not lock again.
    expectRecords(g.onWrong(EventSource::LOCAL, T0 + kLockout),
                  {RecordEvent{EventLogType::WRONG_PIN, EventLogDetail::LOCAL}});
    EXPECT_FALSE(g.lockedOut(T0 + kLockout));
}
