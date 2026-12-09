// L1 tests for FireFsm (Master Context §E.4). Time is injected.
// What only AlarmLogic does with the fire side (priority over intrusion, status, outputs)
// is tested in test_alarm_logic.cpp.
#include <gtest/gtest.h>

#include <variant>

#include "vigil/logic/FireFsm.hpp"

using namespace vigil;

namespace {

const Time T0{};
Time at(long ms) { return T0 + Duration{ms}; }

constexpr Duration kSilence{600000};

Event ev(EventType type, EventSource src = EventSource::NONE) { return Event{type, src, T0}; }
const Event kTick = ev(EventType::EVT_TICK);
const Event kSmoke = ev(EventType::EVT_SMOKE_DETECTED, EventSource::MQ2);
const Event kClear = ev(EventType::EVT_SMOKE_CLEARED, EventSource::MQ2);
const Event kPinLocal = ev(EventType::EVT_PIN_CORRECT, EventSource::LOCAL);
const Event kPinRemote = ev(EventType::EVT_PIN_CORRECT, EventSource::REMOTE);

void expectNoComm(const FsmActions& a) { EXPECT_EQ(a.commCount, 0u); }

void expectSingleRecord(const FsmActions& a, EventLogType type, EventLogDetail detail) {
    ASSERT_EQ(a.commCount, 1u);
    ASSERT_TRUE(std::holds_alternative<RecordEvent>(a.comm[0]));
    const auto& rec = std::get<RecordEvent>(a.comm[0]);
    EXPECT_EQ(rec.type, type);
    EXPECT_EQ(rec.detail, detail);
}

// FIRE_ALARM since T0 (smoke present).
FireFsm inAlarm() {
    FireFsm f{FireConfig{}};
    f.onEvent(kSmoke, T0);
    return f;
}

// SILENCED since T0, smoke still present; the silence ends at T0 + kSilence.
FireFsm silenced() {
    FireFsm f = inAlarm();
    f.onEvent(kPinLocal, T0);
    return f;
}

}  // namespace

// F1 ---------------------------------------------------------------------------
TEST(FireFsm, StartsNormalWithoutDeadline) {
    FireFsm f{FireConfig{}};
    EXPECT_EQ(f.state(), FireState::NORMAL);
    EXPECT_FALSE(f.nextDeadline().has_value());
    expectNoComm(f.onEvent(kTick, at(1)));
}

// F2 ---------------------------------------------------------------------------
TEST(FireFsm, SmokeInNormalStartsAlarm) {
    FireFsm f{FireConfig{}};
    const auto a = f.onEvent(kSmoke, at(1));
    EXPECT_EQ(f.state(), FireState::FIRE_ALARM);
    EXPECT_FALSE(f.nextDeadline().has_value());
    EXPECT_EQ(a.feedback, Feedback::NONE);
    expectSingleRecord(a, EventLogType::FIRE_ALARM, EventLogDetail::DETECTED);
}

// F3 ---------------------------------------------------------------------------
TEST(FireFsm, FurtherSmokeInAlarmIsIgnored) {
    FireFsm f = inAlarm();
    expectNoComm(f.onEvent(kSmoke, at(1)));
    EXPECT_EQ(f.state(), FireState::FIRE_ALARM);
}

// F4 ---------------------------------------------------------------------------
TEST(FireFsm, SmokeClearedInAlarmStaysAlarm) {
    FireFsm f = inAlarm();
    expectNoComm(f.onEvent(kClear, at(1)));
    EXPECT_EQ(f.state(), FireState::FIRE_ALARM);  // fail-loud: only the keypad PIN stops it
}

// F5 ---------------------------------------------------------------------------
TEST(FireFsm, KeypadPinInAlarmSilences) {
    FireFsm f = inAlarm();
    const auto a = f.onEvent(kPinLocal, at(1000));
    EXPECT_EQ(f.state(), FireState::SILENCED);
    EXPECT_EQ(f.nextDeadline(), at(1000) + kSilence);
    expectSingleRecord(a, EventLogType::ALARM_SILENCED, EventLogDetail::FIRE);
}

// F6 ---------------------------------------------------------------------------
TEST(FireFsm, RemotePinInAlarmIsIgnored) {
    FireFsm f = inAlarm();
    expectNoComm(f.onEvent(kPinRemote, at(1)));
    EXPECT_EQ(f.state(), FireState::FIRE_ALARM);
    EXPECT_FALSE(f.nextDeadline().has_value());
}

// F7 ---------------------------------------------------------------------------
TEST(FireFsm, PinOutsideAlarmDoesNothing) {
    FireFsm normal{FireConfig{}};
    expectNoComm(normal.onEvent(kPinLocal, at(1)));
    EXPECT_EQ(normal.state(), FireState::NORMAL);

    FireFsm quiet = silenced();
    expectNoComm(quiet.onEvent(kPinLocal, at(1)));
    EXPECT_EQ(quiet.state(), FireState::SILENCED);
    EXPECT_EQ(quiet.nextDeadline(), T0 + kSilence);  // the silence is not restarted
}

// F8 ---------------------------------------------------------------------------
TEST(FireFsm, SilenceEndsWithSmokeReactivates) {
    FireFsm f = silenced();
    const auto a = f.onEvent(kTick, T0 + kSilence);
    EXPECT_EQ(f.state(), FireState::FIRE_ALARM);
    EXPECT_FALSE(f.nextDeadline().has_value());
    expectSingleRecord(a, EventLogType::FIRE_ALARM, EventLogDetail::REACTIVATED);
}

// F9 ---------------------------------------------------------------------------
TEST(FireFsm, SilenceEndsWithoutSmokeClearsHazard) {
    FireFsm f = silenced();
    f.onEvent(kClear, at(1000));
    const auto a = f.onEvent(kTick, T0 + kSilence);
    EXPECT_EQ(f.state(), FireState::NORMAL);
    EXPECT_FALSE(f.nextDeadline().has_value());
    expectSingleRecord(a, EventLogType::HAZARD_CLEARED, EventLogDetail::NONE);
}

// F10 --------------------------------------------------------------------------
TEST(FireFsm, SmokeChangesDuringSilenceAreTracked) {
    FireFsm f = silenced();
    expectNoComm(f.onEvent(kClear, at(1000)));   // no transition while silenced...
    expectNoComm(f.onEvent(kSmoke, at(2000)));   // ...but both changes are remembered
    EXPECT_EQ(f.state(), FireState::SILENCED);
    const auto a = f.onEvent(kTick, T0 + kSilence);
    expectSingleRecord(a, EventLogType::FIRE_ALARM, EventLogDetail::REACTIVATED);
}

// F11 --------------------------------------------------------------------------
TEST(FireFsm, ExpiredDeadlineIsAppliedBeforeTheEvent) {
    FireFsm f = silenced();
    f.onEvent(kClear, at(1000));
    // The silence has ended without smoke (NORMAL), then smoke arrives in the same call:
    // a new alarm, not one ignored as if still silenced.
    const auto a = f.onEvent(kSmoke, T0 + kSilence + Duration{5});
    EXPECT_EQ(f.state(), FireState::FIRE_ALARM);
    ASSERT_EQ(a.commCount, 2u);
    EXPECT_TRUE(a.comm[0] == CommCommand{RecordEvent{EventLogType::HAZARD_CLEARED}});
    const CommCommand detected{RecordEvent{EventLogType::FIRE_ALARM, EventLogDetail::DETECTED}};
    EXPECT_TRUE(a.comm[1] == detected);
}

// F12 --------------------------------------------------------------------------
TEST(FireFsm, DeadlineIsNotAppliedEarly) {
    FireFsm f = silenced();
    expectNoComm(f.onEvent(kTick, T0 + kSilence - Duration{1}));
    EXPECT_EQ(f.state(), FireState::SILENCED);
    EXPECT_EQ(f.nextDeadline(), T0 + kSilence);
}
