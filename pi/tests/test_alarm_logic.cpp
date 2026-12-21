// L1 tests for AlarmLogic. Time is injected.
// Intrusion transitions are covered by test_intrusion_fsm.cpp; these tests cover only what
// AlarmLogic adds on top: the status snapshot (when it is published, and in which order),
// the outputs for each state, the deadline it reports, and the door-to-tone scenario.
#include <gtest/gtest.h>

#include <cstddef>
#include <initializer_list>
#include <string>
#include <utility>

#include "vigil/logic/AlarmLogic.hpp"
#include "vigil/logic/PinHasher.hpp"

using namespace vigil;

namespace {

const Time T0{};
Time at(long ms) { return T0 + Duration{ms}; }

constexpr Duration kExit{60000};
constexpr Duration kEntry{30000};

Event ev(EventType type, EventSource src = EventSource::NONE) { return Event{type, src, T0}; }
const Event kTick = ev(EventType::EVT_TICK);
const Event kButton = ev(EventType::EVT_BUTTON_PRESS);
const Event kRemoteArm = ev(EventType::EVT_REMOTE_ARM, EventSource::REMOTE);
const Event kIr1 = ev(EventType::EVT_MOTION_DETECTED, EventSource::IR1);
// PINs (slice 4): producers send the digits; AlarmLogic checks them against testPin().
PinDigits digits(const char* d) {
    PinDigits p;
    p.assign(d, std::char_traits<char>::length(d));
    return p;
}
// The PIN in use in every test: "1234". Hashed once (20 000 iterations, a few ms).
const PinHash& testPin() {
    static const PinHash h = PinHasher::hash(digits("1234"));
    return h;
}
Event withPin(EventType type, EventSource src, const char* d) {
    Event e = ev(type, src);
    e.pin = digits(d);
    return e;
}
Event changePin(const char* current, const char* next) {
    Event e = withPin(EventType::EVT_CHANGE_PIN, EventSource::REMOTE, current);
    e.newPin = digits(next);
    return e;
}
const Event kPinLocal = withPin(EventType::EVT_PIN_SUBMITTED, EventSource::LOCAL, "1234");
const Event kPinRemote = withPin(EventType::EVT_REMOTE_DISARM, EventSource::REMOTE, "1234");
const Event kWrongLocal = withPin(EventType::EVT_PIN_SUBMITTED, EventSource::LOCAL, "9999");
const Event kSmoke = ev(EventType::EVT_SMOKE_DETECTED, EventSource::MQ2);

constexpr Duration kSilence{600000};

// Builds an AlarmLogic already in the requested state (time base T0), reached through
// handle() as in the real system. The boot status is discarded, so the next handle()
// in a test shows only what that call produces.
AlarmLogic makeLogicIn(IntrusionState s) {
    const bool armedSide = s == IntrusionState::ARMED || s == IntrusionState::ENTRY_DELAY ||
                           s == IntrusionState::INTRUSION_ALARM;
    AlarmLogic logic{AlarmLogicConfig{},
                     armedSide ? IntrusionState::ARMED : IntrusionState::DISARMED, testPin()};
    logic.handle(kTick, T0);  // boot status

    switch (s) {
        case IntrusionState::DISARMED:
        case IntrusionState::ARMED:
            break;
        case IntrusionState::EXIT_DELAY:
            logic.handle(kButton, T0);
            break;
        case IntrusionState::ENTRY_DELAY:
            logic.handle(kIr1, T0);
            break;
        case IntrusionState::INTRUSION_ALARM:
            logic.handle(kIr1, T0);
            logic.handle(kTick, T0 + kEntry);
            break;
    }
    return logic;
}

// Checks the commands and their order. ASSERT on the count: a wrong count would make the
// loop read unused slots.
void expectComm(const AlarmActions& a, std::initializer_list<CommCommand> expected) {
    ASSERT_EQ(a.commCount, expected.size());
    std::size_t i = 0;
    for (const CommCommand& e : expected) {
        EXPECT_TRUE(a.comm[i] == e) << "comm[" << i << "] differs";
        ++i;
    }
}

void expectBeep(const AlarmActions& a, Beep expected) {
    ASSERT_TRUE(a.outputs.beep.has_value());
    EXPECT_EQ(*a.outputs.beep, expected);
}

}  // namespace

// ---- boot status ------------------------------------------------------------

TEST(AlarmLogic, FirstTickPublishesDisarmedStatus) {
    AlarmLogic logic{AlarmLogicConfig{}, IntrusionState::DISARMED, testPin()};
    const AlarmActions a = logic.handle(kTick, T0);
    expectComm(a, {PublishStatus{ArmedStatus::DISARMED, FireStatus::NORMAL, PowerStatus::GRID}});
}

TEST(AlarmLogic, FirstTickPublishesArmedWhenRestoredArmed) {
    AlarmLogic logic{AlarmLogicConfig{}, IntrusionState::ARMED, testPin()};
    const AlarmActions a = logic.handle(kTick, T0);
    expectComm(a, {PublishStatus{ArmedStatus::ARMED}});
}

TEST(AlarmLogic, SecondTickPublishesNothing) {
    AlarmLogic logic = makeLogicIn(IntrusionState::DISARMED);
    const AlarmActions a = logic.handle(kTick, at(1000));
    expectComm(a, {});
}

// ---- status only on a change the app can see --------------------------------

TEST(AlarmLogic, ButtonStartsExitDelayWithoutStatus) {
    AlarmLogic logic = makeLogicIn(IntrusionState::DISARMED);
    const AlarmActions a = logic.handle(kButton, at(1000));
    EXPECT_EQ(logic.intrusionState(), IntrusionState::EXIT_DELAY);
    expectComm(a, {});  // the app still sees DISARMED
    expectBeep(a, Beep::KEY);
    EXPECT_EQ(a.outputs.speaker, SpeakerBase::OFF);  // the exit delay has no tone
    EXPECT_EQ(a.outputs.redLed, RedLedMode::ON);
}

TEST(AlarmLogic, ExitDeadlineArmsLocallyThenPublishes) {
    AlarmLogic logic = makeLogicIn(IntrusionState::EXIT_DELAY);
    const AlarmActions a = logic.handle(kTick, T0 + kExit);
    EXPECT_EQ(logic.intrusionState(), IntrusionState::ARMED);
    expectComm(a, {RecordEvent{EventLogType::ARMED, EventLogDetail::LOCAL},
                   PublishStatus{ArmedStatus::ARMED}});
}

TEST(AlarmLogic, MotionInArmedStartsEntryDelayWithoutComm) {
    AlarmLogic logic = makeLogicIn(IntrusionState::ARMED);
    const AlarmActions a = logic.handle(kIr1, at(1000));
    EXPECT_EQ(logic.intrusionState(), IntrusionState::ENTRY_DELAY);
    expectComm(a, {});  // no alert, no log, and the app still sees ARMED
    EXPECT_EQ(a.outputs.speaker, SpeakerBase::ENTRY_WARNING);
    EXPECT_EQ(logic.nextDeadline(), at(1000) + kEntry);
}

TEST(AlarmLogic, PinInExitDelayDisarmsWithoutStatus) {
    AlarmLogic logic = makeLogicIn(IntrusionState::EXIT_DELAY);
    const AlarmActions a = logic.handle(kPinLocal, at(1000));
    EXPECT_EQ(logic.intrusionState(), IntrusionState::DISARMED);
    // Logged, but the status was already DISARMED for the app.
    expectComm(a, {RecordEvent{EventLogType::DISARMED, EventLogDetail::LOCAL}});
}

TEST(AlarmLogic, RemoteArmRecordsAndPublishesWithoutReply) {
    AlarmLogic logic = makeLogicIn(IntrusionState::DISARMED);
    const AlarmActions a = logic.handle(kRemoteArm, at(1000));
    EXPECT_EQ(logic.intrusionState(), IntrusionState::ARMED);
    expectComm(a, {RecordEvent{EventLogType::ARMED, EventLogDetail::REMOTE},
                   PublishStatus{ArmedStatus::ARMED}});
}

// ---- outputs ----------------------------------------------------------------

TEST(AlarmLogic, ButtonInEntryDelayPlaysErrorBeepOverWarning) {
    AlarmLogic logic = makeLogicIn(IntrusionState::ENTRY_DELAY);
    const AlarmActions a = logic.handle(kButton, at(1000));
    expectBeep(a, Beep::ERROR);
    EXPECT_EQ(a.outputs.speaker, SpeakerBase::ENTRY_WARNING);
}

TEST(AlarmLogic, ButtonInIntrusionAlarmDropsBeep) {
    AlarmLogic logic = makeLogicIn(IntrusionState::INTRUSION_ALARM);
    const AlarmActions a = logic.handle(kButton, at(40000));
    EXPECT_FALSE(a.outputs.beep.has_value());
    EXPECT_EQ(a.outputs.speaker, SpeakerBase::INTRUSION);
}

TEST(AlarmLogic, IntrusionAlarmOutputs) {
    AlarmLogic logic = makeLogicIn(IntrusionState::ENTRY_DELAY);
    const AlarmActions a = logic.handle(kTick, T0 + kEntry);
    EXPECT_EQ(a.outputs.speaker, SpeakerBase::INTRUSION);
    EXPECT_EQ(a.outputs.redLed, RedLedMode::FLASHING);
}

TEST(AlarmLogic, RgbIsYellowWithMainsAndNoBroker) {
    AlarmLogic logic = makeLogicIn(IntrusionState::DISARMED);
    const AlarmActions a = logic.handle(kTick, at(1000));
    EXPECT_EQ(a.outputs.rgb, RgbColor::YELLOW);  // the network starts lost
}

// ---- deadlines --------------------------------------------------------------

TEST(AlarmLogic, NextDeadlineFollowsIntrusionFsm) {
    EXPECT_FALSE(makeLogicIn(IntrusionState::DISARMED).nextDeadline().has_value());
    EXPECT_FALSE(makeLogicIn(IntrusionState::ARMED).nextDeadline().has_value());
    EXPECT_EQ(makeLogicIn(IntrusionState::EXIT_DELAY).nextDeadline(), T0 + kExit);
    EXPECT_EQ(makeLogicIn(IntrusionState::ENTRY_DELAY).nextDeadline(), T0 + kEntry);
    EXPECT_FALSE(makeLogicIn(IntrusionState::INTRUSION_ALARM).nextDeadline().has_value());
}

// ---- end to end (slice 1 integration point) ---------------------------------

TEST(AlarmLogic, DoorOpensWhileArmedEndsInIntrusionTone) {
    AlarmLogic logic{AlarmLogicConfig{}, IntrusionState::ARMED, testPin()};
    logic.handle(kTick, T0);  // boot status

    const AlarmActions entry = logic.handle(kIr1, at(1000));
    expectComm(entry, {});
    EXPECT_EQ(entry.outputs.speaker, SpeakerBase::ENTRY_WARNING);

    const AlarmActions alarm = logic.handle(kTick, at(1000) + kEntry);
    EXPECT_EQ(alarm.outputs.speaker, SpeakerBase::INTRUSION);
    expectComm(alarm, {RecordEvent{EventLogType::INTRUSION_ALARM, EventLogDetail::IR1},
                       PublishStatus{ArmedStatus::INTRUSION_ALARM}});
}

TEST(AlarmLogic, PinDuringIntrusionStopsEverything) {
    AlarmLogic logic = makeLogicIn(IntrusionState::INTRUSION_ALARM);
    const AlarmActions a = logic.handle(kPinLocal, at(40000));
    EXPECT_EQ(logic.intrusionState(), IntrusionState::DISARMED);
    expectComm(a, {RecordEvent{EventLogType::DISARMED, EventLogDetail::LOCAL},
                   PublishStatus{ArmedStatus::DISARMED}});
    EXPECT_EQ(a.outputs.speaker, SpeakerBase::OFF);
    EXPECT_EQ(a.outputs.redLed, RedLedMode::OFF);
    EXPECT_FALSE(logic.nextDeadline().has_value());
}

// ---- fire (slice 3): only what the combination of both FSMs produces ----------
// Fire transitions themselves are covered by test_fire_fsm.cpp.

TEST(AlarmLogic, SmokeRaisesFireStatusToneAndFlashingLed) {
    AlarmLogic logic = makeLogicIn(IntrusionState::DISARMED);
    const AlarmActions a = logic.handle(kSmoke, at(1000));
    EXPECT_EQ(logic.fireState(), FireState::FIRE_ALARM);
    // The record comes before the status that reflects it (toFireStatus, N-15).
    expectComm(a, {RecordEvent{EventLogType::FIRE_ALARM, EventLogDetail::DETECTED},
                   PublishStatus{ArmedStatus::DISARMED, FireStatus::FIRE_ALARM}});
    EXPECT_EQ(a.outputs.speaker, SpeakerBase::FIRE);
    EXPECT_EQ(a.outputs.redLed, RedLedMode::FLASHING);
}

TEST(AlarmLogic, FireToneHasPriorityOverIntrusionTone) {
    AlarmLogic logic = makeLogicIn(IntrusionState::INTRUSION_ALARM);
    const AlarmActions a = logic.handle(kSmoke, at(40000));
    EXPECT_EQ(logic.intrusionState(), IntrusionState::INTRUSION_ALARM);  // both alarms stand
    expectComm(a, {RecordEvent{EventLogType::FIRE_ALARM, EventLogDetail::DETECTED},
                   PublishStatus{ArmedStatus::INTRUSION_ALARM, FireStatus::FIRE_ALARM}});
    EXPECT_EQ(a.outputs.speaker, SpeakerBase::FIRE);
}

TEST(AlarmLogic, KeypadPinDuringFireSilencesAndDisarms) {
    AlarmLogic logic = makeLogicIn(IntrusionState::ARMED);
    logic.handle(kSmoke, at(1000));
    const AlarmActions a = logic.handle(kPinLocal, at(2000));
    EXPECT_EQ(logic.fireState(), FireState::SILENCED);
    EXPECT_EQ(logic.intrusionState(), IntrusionState::DISARMED);
    // One event, both FSMs: fire record, intrusion record, then one status with both changes.
    expectComm(a, {RecordEvent{EventLogType::ALARM_SILENCED, EventLogDetail::FIRE},
                   RecordEvent{EventLogType::DISARMED, EventLogDetail::LOCAL},
                   PublishStatus{ArmedStatus::DISARMED, FireStatus::SILENCED}});
    EXPECT_EQ(a.outputs.speaker, SpeakerBase::OFF);
    EXPECT_EQ(a.outputs.redLed, RedLedMode::OFF);
}

TEST(AlarmLogic, ExitDeadlineAtSmokeInstantDoesNotArm) {
    AlarmLogic logic = makeLogicIn(IntrusionState::EXIT_DELAY);
    // The exit delay ends at the same instant smoke is detected: the intrusion side sees
    // the fire state after the fire step, so the house is not armed during a fire.
    const AlarmActions a = logic.handle(kSmoke, T0 + kExit);
    EXPECT_EQ(logic.fireState(), FireState::FIRE_ALARM);
    EXPECT_EQ(logic.intrusionState(), IntrusionState::EXIT_DELAY);
    expectComm(a, {RecordEvent{EventLogType::FIRE_ALARM, EventLogDetail::DETECTED},
                   PublishStatus{ArmedStatus::DISARMED, FireStatus::FIRE_ALARM}});
}

TEST(AlarmLogic, RemoteDisarmDuringFireLeavesEverything) {
    AlarmLogic logic = makeLogicIn(IntrusionState::ARMED);
    logic.handle(kSmoke, at(1000));
    const AlarmActions a = logic.handle(kPinRemote, at(2000));
    EXPECT_EQ(logic.fireState(), FireState::FIRE_ALARM);
    EXPECT_EQ(logic.intrusionState(), IntrusionState::ARMED);
    expectComm(a, {});
    EXPECT_EQ(a.outputs.speaker, SpeakerBase::FIRE);
}

TEST(AlarmLogic, NextDeadlineIsEarliestOfBoth) {
    AlarmLogic logic = makeLogicIn(IntrusionState::DISARMED);
    logic.handle(kSmoke, at(1000));
    logic.handle(kPinLocal, at(2000));  // silence until 2000 + 10 min
    EXPECT_EQ(logic.nextDeadline(), at(2000) + kSilence);

    logic.handle(kButton, at(3000));    // allowed while SILENCED: exit delay until 63000
    EXPECT_EQ(logic.intrusionState(), IntrusionState::EXIT_DELAY);
    EXPECT_EQ(logic.nextDeadline(), at(3000) + kExit);  // the intrusion one is earlier

    logic.handle(kPinLocal, at(4000));  // cancels the exit delay; the silence remains
    EXPECT_EQ(logic.nextDeadline(), at(2000) + kSilence);
}

TEST(AlarmLogic, SilenceExpiryWithSmokePublishesFireAgain) {
    AlarmLogic logic = makeLogicIn(IntrusionState::DISARMED);
    logic.handle(kSmoke, at(1000));
    logic.handle(kPinLocal, at(2000));
    const AlarmActions a = logic.handle(kTick, at(2000) + kSilence);
    EXPECT_EQ(logic.fireState(), FireState::FIRE_ALARM);
    expectComm(a, {RecordEvent{EventLogType::FIRE_ALARM, EventLogDetail::REACTIVATED},
                   PublishStatus{ArmedStatus::DISARMED, FireStatus::FIRE_ALARM}});
    EXPECT_EQ(a.outputs.speaker, SpeakerBase::FIRE);
}

TEST(AlarmLogic, ButtonDuringFireBeepIsDropped) {
    AlarmLogic logic = makeLogicIn(IntrusionState::DISARMED);
    logic.handle(kSmoke, at(1000));
    const AlarmActions a = logic.handle(kButton, at(2000));
    EXPECT_EQ(logic.intrusionState(), IntrusionState::DISARMED);  // guard: no arming in a fire
    expectComm(a, {});
    EXPECT_FALSE(a.outputs.beep.has_value());  // error beep dropped under the fire tone
    EXPECT_EQ(a.outputs.speaker, SpeakerBase::FIRE);
}

// ---- PIN (slice 4): the check sequence in AlarmLogic --------------------------
// PinHasher and PinGuard are tested on their own; these tests cover the order of the checks
// (§E.4) and what reaches the FSMs.

namespace {
// Five wrong keypad PINs at `when`: the 5th starts the lockout.
void lockOut(AlarmLogic& logic, Time when) {
    for (int i = 0; i < 5; ++i) {
        logic.handle(kWrongLocal, when);
    }
}
}  // namespace

TEST(AlarmLogic, KeypadCorrectPinDisarms) {
    AlarmLogic logic = makeLogicIn(IntrusionState::ARMED);
    const AlarmActions a = logic.handle(kPinLocal, at(1000));
    EXPECT_EQ(logic.intrusionState(), IntrusionState::DISARMED);
    expectComm(a, {RecordEvent{EventLogType::DISARMED, EventLogDetail::LOCAL},
                   PublishStatus{ArmedStatus::DISARMED}});
    expectBeep(a, Beep::KEY);
}

TEST(AlarmLogic, KeypadWrongPinCountsAndBlinks) {
    AlarmLogic logic = makeLogicIn(IntrusionState::ARMED);
    const AlarmActions a = logic.handle(kWrongLocal, at(1000));
    EXPECT_EQ(logic.intrusionState(), IntrusionState::ARMED);
    expectComm(a, {RecordEvent{EventLogType::WRONG_PIN, EventLogDetail::LOCAL}});
    EXPECT_TRUE(a.outputs.redErrorBlink);
}

TEST(AlarmLogic, KeypadPinDuringLockoutIsNotChecked) {
    AlarmLogic logic = makeLogicIn(IntrusionState::ARMED);
    lockOut(logic, at(1000));
    const AlarmActions a = logic.handle(kPinLocal, at(2000));  // the right PIN
    EXPECT_EQ(logic.intrusionState(), IntrusionState::ARMED);   // not even checked
    expectComm(a, {});
    expectBeep(a, Beep::ERROR);
}

TEST(AlarmLogic, ImpossibleLengthCountsAsWrong) {
    AlarmLogic logic = makeLogicIn(IntrusionState::ARMED);
    for (const char* d : {"123", "1234000"}) {  // 3 and 7 digits can never be a PIN
        const AlarmActions a =
            logic.handle(withPin(EventType::EVT_PIN_SUBMITTED, EventSource::LOCAL, d), at(1000));
        expectComm(a, {RecordEvent{EventLogType::WRONG_PIN, EventLogDetail::LOCAL}});
    }
    EXPECT_EQ(logic.intrusionState(), IntrusionState::ARMED);
}

TEST(AlarmLogic, RemoteDisarmWithCorrectPinDisarms) {
    AlarmLogic logic = makeLogicIn(IntrusionState::ARMED);
    const AlarmActions a = logic.handle(kPinRemote, at(1000));
    EXPECT_EQ(logic.intrusionState(), IntrusionState::DISARMED);
    expectComm(a, {RecordEvent{EventLogType::DISARMED, EventLogDetail::REMOTE},
                   PublishStatus{ArmedStatus::DISARMED}});
}

TEST(AlarmLogic, RemoteDisarmDuringFireIsNotChecked) {
    AlarmLogic logic = makeLogicIn(IntrusionState::ARMED);
    for (int i = 0; i < 4; ++i) {
        logic.handle(kWrongLocal, at(1000));
    }
    logic.handle(kSmoke, at(2000));
    const AlarmActions a =
        logic.handle(withPin(EventType::EVT_REMOTE_DISARM, EventSource::REMOTE, "9999"), at(3000));
    expectComm(a, {});  // fire first: no hash, not counted (DEC-022 4)
    // The next wrong PIN is the 5th, not the 6th: the remote attempt was not counted.
    const AlarmActions fifth = logic.handle(kWrongLocal, at(4000));
    expectComm(fifth, {RecordEvent{EventLogType::WRONG_PIN, EventLogDetail::LOCAL},
                       RecordEvent{EventLogType::PIN_LOCKOUT, EventLogDetail::LOCAL}});
}

TEST(AlarmLogic, RemoteDisarmWhenDisarmedIsNotChecked) {
    AlarmLogic logic = makeLogicIn(IntrusionState::DISARMED);
    for (int i = 0; i < 4; ++i) {
        logic.handle(kWrongLocal, at(1000));
    }
    const AlarmActions a =
        logic.handle(withPin(EventType::EVT_REMOTE_DISARM, EventSource::REMOTE, "9999"), at(2000));
    expectComm(a, {});  // ALREADY_DISARMED comes before the PIN (§E.4)
    const AlarmActions fifth = logic.handle(kWrongLocal, at(3000));
    expectComm(fifth, {RecordEvent{EventLogType::WRONG_PIN, EventLogDetail::LOCAL},
                       RecordEvent{EventLogType::PIN_LOCKOUT, EventLogDetail::LOCAL}});
}

TEST(AlarmLogic, InjectedPinCorrectIsIgnored) {
    AlarmLogic logic = makeLogicIn(IntrusionState::ARMED);
    // A producer must never be able to disarm by sending the internal "verified" event.
    for (EventSource src : {EventSource::LOCAL, EventSource::REMOTE}) {
        const AlarmActions a = logic.handle(ev(EventType::EVT_PIN_CORRECT, src), at(1000));
        expectComm(a, {});
    }
    EXPECT_EQ(logic.intrusionState(), IntrusionState::ARMED);
}

TEST(AlarmLogic, ChangePinSendsSavePinAndKeepsTheOldPin) {
    AlarmLogic logic = makeLogicIn(IntrusionState::ARMED);
    const AlarmActions a = logic.handle(changePin("1234", "5678"), at(1000));
    ASSERT_EQ(a.commCount, 1u);
    ASSERT_TRUE(std::holds_alternative<SavePin>(a.comm[0]));
    EXPECT_TRUE(PinHasher::verify(digits("5678"), std::get<SavePin>(a.comm[0]).hash));
    // Not saved yet: the old PIN is still the one in use (§E.4).
    logic.handle(kPinLocal, at(2000));
    EXPECT_EQ(logic.intrusionState(), IntrusionState::DISARMED);
}

TEST(AlarmLogic, PinSavedSwitchesThePinAndLogs) {
    AlarmLogic logic = makeLogicIn(IntrusionState::ARMED);
    logic.handle(changePin("1234", "5678"), at(1000));
    const AlarmActions saved = logic.handle(ev(EventType::EVT_PIN_SAVED), at(1100));
    expectComm(saved, {RecordEvent{EventLogType::PIN_CHANGED}});

    const AlarmActions old = logic.handle(kPinLocal, at(2000));  // "1234" is no longer valid
    expectComm(old, {RecordEvent{EventLogType::WRONG_PIN, EventLogDetail::LOCAL}});
    logic.handle(withPin(EventType::EVT_PIN_SUBMITTED, EventSource::LOCAL, "5678"), at(3000));
    EXPECT_EQ(logic.intrusionState(), IntrusionState::DISARMED);
}

TEST(AlarmLogic, PinSaveFailedKeepsTheOldPin) {
    AlarmLogic logic = makeLogicIn(IntrusionState::ARMED);
    logic.handle(changePin("1234", "5678"), at(1000));
    expectComm(logic.handle(ev(EventType::EVT_PIN_SAVE_FAILED), at(1100)), {});
    // A late EVT_PIN_SAVED with nothing pending changes nothing.
    expectComm(logic.handle(ev(EventType::EVT_PIN_SAVED), at(1200)), {});
    logic.handle(kPinLocal, at(2000));
    EXPECT_EQ(logic.intrusionState(), IntrusionState::DISARMED);
}

TEST(AlarmLogic, ChangePinWhilePendingIsBusy) {
    AlarmLogic logic = makeLogicIn(IntrusionState::DISARMED);
    ASSERT_EQ(logic.handle(changePin("1234", "5678"), at(1000)).commCount, 1u);  // SavePin
    const AlarmActions busy = logic.handle(changePin("1234", "8765"), at(1100));
    expectComm(busy, {});  // BUSY: no second SavePin while one is pending
}

TEST(AlarmLogic, ChangePinWithInvalidNewPinDoesNotCount) {
    AlarmLogic logic = makeLogicIn(IntrusionState::DISARMED);
    for (int i = 0; i < 4; ++i) {
        logic.handle(kWrongLocal, at(1000));
    }
    expectComm(logic.handle(changePin("1234", "12"), at(2000)), {});  // INVALID_NEW_PIN
    // The current PIN was right, so the counter went back to 0: one wrong PIN does not lock.
    expectComm(logic.handle(kWrongLocal, at(3000)),
               {RecordEvent{EventLogType::WRONG_PIN, EventLogDetail::LOCAL}});
}

TEST(AlarmLogic, ChangePinDuringLockoutIsNotChecked) {
    AlarmLogic logic = makeLogicIn(IntrusionState::DISARMED);
    lockOut(logic, at(1000));
    expectComm(logic.handle(changePin("1234", "5678"), at(2000)), {});  // LOCKED_OUT
}

TEST(AlarmLogic, NextDeadlineIncludesTheLockout) {
    AlarmLogic logic = makeLogicIn(IntrusionState::DISARMED);
    lockOut(logic, at(1000));
    EXPECT_EQ(logic.nextDeadline(), at(1000) + Duration{300000});
    logic.handle(kTick, at(1000) + Duration{300000});  // lockout over
    EXPECT_FALSE(logic.nextDeadline().has_value());
    logic.handle(kPinLocal, at(400000));  // checked again
}

// ---- replies to the app (slice 6) ---------------------------------------------------------
// The checks themselves are covered above; these tests prove the Reply each path gives, its
// place in front of the other commands (§I.5), and the minutes of LOCKED_OUT.

namespace {
// A remote command with CommThread's request number.
Event withRef(Event e, std::uint32_t ref) {
    e.requestRef = ref;
    return e;
}
Reply reply(std::uint32_t ref, ReplyResult r, std::uint8_t minutes = 0) {
    return Reply{ref, r, minutes};
}
}  // namespace

TEST(AlarmLogic, RemoteArmRepliesBeforeTheRecordAndTheStatus) {
    AlarmLogic logic = makeLogicIn(IntrusionState::DISARMED);
    const AlarmActions a = logic.handle(withRef(kRemoteArm, 7), at(1000));
    expectComm(a, {reply(7, ReplyResult::OK),
                   RecordEvent{EventLogType::ARMED, EventLogDetail::REMOTE},
                   PublishStatus{ArmedStatus::ARMED}});
}

TEST(AlarmLogic, RemoteArmFromExitDelayIsOk) {
    AlarmLogic logic = makeLogicIn(IntrusionState::EXIT_DELAY);
    const AlarmActions a = logic.handle(withRef(kRemoteArm, 7), at(1000));
    EXPECT_EQ(logic.intrusionState(), IntrusionState::ARMED);
    ASSERT_GE(a.commCount, 1u);
    EXPECT_TRUE(a.comm[0] == CommCommand{reply(7, ReplyResult::OK)});
}

TEST(AlarmLogic, RemoteArmWhenArmedRepliesAlreadyArmed) {
    for (IntrusionState s : {IntrusionState::ARMED, IntrusionState::ENTRY_DELAY,
                             IntrusionState::INTRUSION_ALARM}) {
        AlarmLogic logic = makeLogicIn(s);
        // Before the entry deadline (30 s) for ENTRY_DELAY; after it for the alarm.
        const Time when = s == IntrusionState::ENTRY_DELAY ? at(1000) : at(31000);
        expectComm(logic.handle(withRef(kRemoteArm, 3), when),
                   {reply(3, ReplyResult::ALREADY_ARMED)});
    }
}

TEST(AlarmLogic, RemoteArmDuringFireIsRejected) {
    AlarmLogic logic = makeLogicIn(IntrusionState::DISARMED);
    logic.handle(kSmoke, at(1000));
    expectComm(logic.handle(withRef(kRemoteArm, 4), at(2000)),
               {reply(4, ReplyResult::REJECTED_FIRE_ACTIVE)});
    EXPECT_EQ(logic.intrusionState(), IntrusionState::DISARMED);
}

TEST(AlarmLogic, RemoteDisarmRepliesForEachCheck) {
    AlarmLogic disarmed = makeLogicIn(IntrusionState::DISARMED);
    expectComm(disarmed.handle(withRef(kPinRemote, 1), at(1000)),
               {reply(1, ReplyResult::ALREADY_DISARMED)});

    AlarmLogic fire = makeLogicIn(IntrusionState::ARMED);
    fire.handle(kSmoke, at(1000));
    expectComm(fire.handle(withRef(kPinRemote, 2), at(2000)),
               {reply(2, ReplyResult::REJECTED_FIRE_ACTIVE)});

    AlarmLogic armed = makeLogicIn(IntrusionState::ARMED);
    const Event wrong = withPin(EventType::EVT_REMOTE_DISARM, EventSource::REMOTE, "9999");
    expectComm(armed.handle(withRef(wrong, 3), at(1000)),
               {reply(3, ReplyResult::INVALID_PIN),
                RecordEvent{EventLogType::WRONG_PIN, EventLogDetail::REMOTE}});
    expectComm(armed.handle(withRef(kPinRemote, 4), at(2000)),
               {reply(4, ReplyResult::OK),
                RecordEvent{EventLogType::DISARMED, EventLogDetail::REMOTE},
                PublishStatus{ArmedStatus::DISARMED}});
}

TEST(AlarmLogic, FifthWrongRemotePinIsInvalidPinAndStartsTheLockout) {
    AlarmLogic logic = makeLogicIn(IntrusionState::ARMED);
    const Event wrong = withPin(EventType::EVT_REMOTE_DISARM, EventSource::REMOTE, "9999");
    for (std::uint32_t i = 1; i <= 4; ++i) {
        logic.handle(withRef(wrong, i), at(1000));
    }
    expectComm(logic.handle(withRef(wrong, 5), at(1000)),
               {reply(5, ReplyResult::INVALID_PIN),
                RecordEvent{EventLogType::WRONG_PIN, EventLogDetail::REMOTE},
                RecordEvent{EventLogType::PIN_LOCKOUT, EventLogDetail::REMOTE}});
}

TEST(AlarmLogic, LockedOutCarriesTheMinutesLeftRoundedUp) {
    AlarmLogic logic = makeLogicIn(IntrusionState::ARMED);
    lockOut(logic, at(0));  // 5 min lockout: until at(300000)
    expectComm(logic.handle(withRef(kPinRemote, 1), at(1)),
               {reply(1, ReplyResult::LOCKED_OUT, 5)});
    expectComm(logic.handle(withRef(kPinRemote, 2), at(61000)),
               {reply(2, ReplyResult::LOCKED_OUT, 4)});   // 3 min 59 s left
    expectComm(logic.handle(withRef(kPinRemote, 3), at(299000)),
               {reply(3, ReplyResult::LOCKED_OUT, 1)});   // never "0 min" while locked
    expectComm(logic.handle(withRef(changePin("1234", "5678"), 4), at(299500)),
               {reply(4, ReplyResult::LOCKED_OUT, 1)});
}

TEST(AlarmLogic, ChangePinRepliesForItsChecks) {
    AlarmLogic logic = makeLogicIn(IntrusionState::DISARMED);
    expectComm(logic.handle(withRef(changePin("9999", "5678"), 1), at(1000)),
               {reply(1, ReplyResult::INVALID_PIN),
                RecordEvent{EventLogType::WRONG_PIN, EventLogDetail::REMOTE}});
    expectComm(logic.handle(withRef(changePin("1234", "567"), 2), at(2000)),
               {reply(2, ReplyResult::INVALID_NEW_PIN)});
    expectComm(logic.handle(withRef(changePin("1234", ""), 3), at(3000)),  // not digits
               {reply(3, ReplyResult::INVALID_NEW_PIN)});
}

TEST(AlarmLogic, ChangePinIsAnsweredOnlyWhenTheSaveIsConfirmed) {
    AlarmLogic logic = makeLogicIn(IntrusionState::DISARMED);
    const AlarmActions start = logic.handle(withRef(changePin("1234", "5678"), 9), at(1000));
    ASSERT_EQ(start.commCount, 1u);  // only the SavePin: no reply yet
    EXPECT_TRUE(std::holds_alternative<SavePin>(start.comm[0]));

    expectComm(logic.handle(withRef(changePin("1234", "4321"), 10), at(1100)),
               {reply(10, ReplyResult::SAVE_BUSY)});

    expectComm(logic.handle(ev(EventType::EVT_PIN_SAVED), at(1200)),
               {reply(9, ReplyResult::OK), RecordEvent{EventLogType::PIN_CHANGED}});
}

TEST(AlarmLogic, FailedSaveAnswersSaveFailed) {
    AlarmLogic logic = makeLogicIn(IntrusionState::DISARMED);
    logic.handle(withRef(changePin("1234", "5678"), 9), at(1000));
    expectComm(logic.handle(ev(EventType::EVT_PIN_SAVE_FAILED), at(1100)),
               {reply(9, ReplyResult::SAVE_FAILED)});
    expectComm(logic.handle(ev(EventType::EVT_PIN_SAVE_FAILED), at(1200)), {});  // only once
}

TEST(AlarmLogic, NoReplyWithoutARequest) {
    // Local events and old producers carry requestRef 0: nothing to answer.
    AlarmLogic logic = makeLogicIn(IntrusionState::DISARMED);
    expectComm(logic.handle(kRemoteArm, at(1000)),
               {RecordEvent{EventLogType::ARMED, EventLogDetail::REMOTE},
                PublishStatus{ArmedStatus::ARMED}});
}

TEST(AlarmLogic, NetworkEventsOnlyChangeTheRgbColour) {
    AlarmLogic logic = makeLogicIn(IntrusionState::DISARMED);
    EXPECT_EQ(logic.handle(kTick, at(1000)).outputs.rgb, RgbColor::YELLOW);  // starts lost
    const AlarmActions up = logic.handle(ev(EventType::EVT_NET_CONNECTED), at(2000));
    EXPECT_EQ(up.outputs.rgb, RgbColor::GREEN);
    expectComm(up, {});
    const AlarmActions down = logic.handle(ev(EventType::EVT_NET_LOST), at(3000));
    EXPECT_EQ(down.outputs.rgb, RgbColor::YELLOW);
    expectComm(down, {});
    EXPECT_EQ(logic.intrusionState(), IntrusionState::DISARMED);
}

// ---- faults (slice 7) ---------------------------------------------------------------------

TEST(AlarmLogicFault, EachComponentIsRecordedWithItsName) {
    const std::initializer_list<std::pair<EventSource, EventLogDetail>> components{
        {EventSource::IR1, EventLogDetail::IR1},
        {EventSource::IR2, EventLogDetail::IR2},
        {EventSource::MQ2, EventLogDetail::MQ2},
        {EventSource::KEYPAD, EventLogDetail::KEYPAD},
        {EventSource::SPEAKER, EventLogDetail::SPEAKER},
        {EventSource::POWER_MONITOR, EventLogDetail::POWER_MONITOR},
        {EventSource::DATABASE, EventLogDetail::DATABASE}};
    AlarmLogic logic = makeLogicIn(IntrusionState::DISARMED);
    for (const auto& [source, detail] : components) {
        const AlarmActions a = logic.handle(ev(EventType::EVT_FAULT, source), T0);
        ASSERT_EQ(a.commCount, 1u);  // the record only: the status does not change
        EXPECT_TRUE((a.comm[0] == CommCommand{RecordEvent{EventLogType::FAULT, detail}}));
    }
}

TEST(AlarmLogicFault, ARepeatedFaultIsReportedOncePerComponent) {
    AlarmLogic logic = makeLogicIn(IntrusionState::DISARMED);
    EXPECT_EQ(logic.handle(ev(EventType::EVT_FAULT, EventSource::KEYPAD), T0).commCount, 1u);
    EXPECT_EQ(logic.handle(ev(EventType::EVT_FAULT, EventSource::KEYPAD), at(5000)).commCount, 0u);
    EXPECT_EQ(logic.handle(ev(EventType::EVT_FAULT, EventSource::IR1), at(6000)).commCount, 1u);
}

TEST(AlarmLogicFault, ASourceThatIsNotAComponentIsIgnored) {
    AlarmLogic logic = makeLogicIn(IntrusionState::DISARMED);
    for (const EventSource s : {EventSource::NONE, EventSource::LOCAL, EventSource::REMOTE}) {
        EXPECT_EQ(logic.handle(ev(EventType::EVT_FAULT, s), T0).commCount, 0u);
    }
}

TEST(AlarmLogicFault, AFaultChangesNoAlarmState) {
    AlarmLogic logic = makeLogicIn(IntrusionState::INTRUSION_ALARM);
    logic.handle(ev(EventType::EVT_FAULT, EventSource::MQ2), T0);
    EXPECT_EQ(logic.intrusionState(), IntrusionState::INTRUSION_ALARM);
    EXPECT_EQ(logic.fireState(), FireState::NORMAL);
}
