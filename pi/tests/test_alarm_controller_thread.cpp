// L1 tests for AlarmControllerThread: only what the thread adds on top of AlarmLogic
// (test_alarm_logic.cpp) and QueueThread<T> (test_queue_thread.cpp): the boot wake-up, the
// wake-up rule with both deadlines, the command order, the pending status and the clean
// stop. AlarmLogic and AlarmOutputs are the real classes; only the hardware is faked.
//
// Not tested here, by design:
//  - outputs applied before the CommQueue push (decision 3): not observable across two
//    objects without a test-only API; checked by reading process();
//  - real SCHED_FIFO 80: the laptop runs without root (realtime() is false); kPriority is
//    checked, the real policy only on the Pi.
//
// kMaxWait is the approved 1 s (DEC-020 choice 8), so a few tests take up to about 1 s.
// Timing checks use wide tolerances so they pass on a loaded laptop and under
// ThreadSanitizer.
#include <gtest/gtest.h>

#include <chrono>
#include <cstddef>
#include <mutex>
#include <optional>
#include <thread>
#include <variant>
#include <vector>

#include "vigil/core/BlockingQueue.hpp"
#include "vigil/core/CommCommand.hpp"
#include "vigil/core/Event.hpp"
#include "vigil/hw/IGpioOutput.hpp"
#include "vigil/hw/IPwm.hpp"
#include "vigil/logic/AlarmLogic.hpp"
#include "vigil/logic/PinHasher.hpp"
#include "vigil/outputs/AlarmOutputs.hpp"
#include "vigil/outputs/Tones.hpp"
#include "vigil/threads/AlarmControllerThread.hpp"

using namespace vigil;
using namespace std::chrono_literals;

namespace {

template <typename Pred>
bool eventually(Pred pred, Duration timeout = 2000ms) {
    const Time end = Clock::now() + timeout;
    while (Clock::now() < end) {
        if (pred()) {
            return true;
        }
        std::this_thread::sleep_for(1ms);
    }
    return pred();
}

long ms(Clock::duration d) {
    return static_cast<long>(std::chrono::duration_cast<std::chrono::milliseconds>(d).count());
}

bool sameSequence(const PwmSequence& a, const PwmSequence& b) {
    if (a.count != b.count || a.repeat != b.repeat) {
        return false;
    }
    for (std::size_t i = 0; i < a.count; ++i) {
        const PwmStep& x = a.steps[i];
        const PwmStep& y = b.steps[i];
        if (x.frequency_hz != y.frequency_hz || x.duty_percent != y.duty_percent ||
            x.duration_ms != y.duration_ms) {
            return false;
        }
    }
    return true;
}

// One play() or stop() call, as the driver would receive it. stop() is stored as an empty
// sequence (count 0), which is also what the driver treats as "stop".
struct PwmCall {
    PwmChannel channel;
    PwmSequence sequence;
    Time at;
};

// Written by the controller thread, read by the test thread: every access is locked.
class FakePwm final : public IPwm {
public:
    bool play(PwmChannel channel, const PwmSequence& sequence) override {
        std::lock_guard<std::mutex> lock(m_);
        calls_.push_back({channel, sequence, Clock::now()});
        return !refuse_;
    }
    void stop(PwmChannel channel) override {
        std::lock_guard<std::mutex> lock(m_);
        calls_.push_back({channel, PwmSequence{}, Clock::now()});
    }

    // Set before the thread starts: every play() is refused, as by a broken driver.
    void refuseEverything() { refuse_ = true; }

    // Time of the n-th call (0 = first) that sent `sequence` to `channel`, if it happened.
    std::optional<Time> sentAt(PwmChannel channel, const PwmSequence& sequence,
                               std::size_t n = 0) const {
        std::lock_guard<std::mutex> lock(m_);
        for (const PwmCall& c : calls_) {
            if (c.channel == channel && sameSequence(c.sequence, sequence)) {
                if (n == 0) {
                    return c.at;
                }
                --n;
            }
        }
        return std::nullopt;
    }

private:
    mutable std::mutex m_;
    std::vector<PwmCall> calls_;
    bool refuse_ = false;
};

class FakeGpioOutput final : public IGpioOutput {
public:
    void write(Level level) override {
        std::lock_guard<std::mutex> lock(m_);
        level_ = level;
    }
    std::optional<Level> level() const {
        std::lock_guard<std::mutex> lock(m_);
        return level_;
    }

private:
    mutable std::mutex m_;
    std::optional<Level> level_;  // empty: never written
};

Event ev(EventType type, EventSource src = EventSource::NONE) {
    return Event{type, src, Clock::now()};
}

PinDigits digits(const char* d) {
    PinDigits p;
    p.assign(d, std::char_traits<char>::length(d));
    return p;
}
// The PIN in use: "1234", hashed once.
const PinHash& testPin() {
    static const PinHash h = PinHasher::hash(digits("1234"));
    return h;
}
// Keypad '#' after typing the test PIN.
Event keypadPin() {
    Event e = ev(EventType::EVT_PIN_SUBMITTED, EventSource::LOCAL);
    e.pin = digits("1234");
    return e;
}
Event changePin(const char* current, const char* next) {
    Event e = ev(EventType::EVT_CHANGE_PIN, EventSource::REMOTE);
    e.pin = digits(current);
    e.newPin = digits(next);
    return e;
}
AlarmLogicConfig configWith(IntrusionConfig intrusion) {
    AlarmLogicConfig c;
    c.intrusion = intrusion;
    return c;
}

// Everything the controller needs, built as main will build it. The thread is declared
// last, so it is destroyed (and joined) first.
struct Rig {
    Rig(IntrusionState initial, std::size_t commCapacity = 16,
        IntrusionConfig cfg = IntrusionConfig{})
        : comm(commCapacity), logic(configWith(cfg), initial, testPin()) {}

    FakePwm pwm;
    FakeGpioOutput red, green, blue;
    AlarmOutputs outputs{pwm, red, green, blue};
    BlockingQueue<Event> events{16};
    BlockingQueue<CommCommand> comm;
    AlarmLogic logic;
    AlarmControllerThread controller{logic, outputs, events, comm};

    std::optional<CommCommand> popComm(Duration timeout = 2000ms) {
        return comm.popUntil(Clock::now() + timeout);
    }
};

bool isStatus(const std::optional<CommCommand>& c, ArmedStatus armed) {
    return c && *c == CommCommand{PublishStatus{armed}};
}

}  // namespace

// 1 ---------------------------------------------------------------------------
TEST(AlarmControllerThread, BootPublishesStatusAndShowsOutputsAtOnce) {
    Rig rig{IntrusionState::ARMED};
    const Time t0 = Clock::now();
    rig.controller.start();

    // Well before the first 1 s wait would end: onStart() processed a tick.
    EXPECT_TRUE(isStatus(rig.popComm(500ms), ArmedStatus::ARMED));
    ASSERT_TRUE(eventually(
        [&] { return rig.pwm.sentAt(PwmChannel::RED_LED, tones::kLedOn).has_value(); }, 500ms));
    EXPECT_LT(ms(*rig.pwm.sentAt(PwmChannel::RED_LED, tones::kLedOn) - t0), 500);

    // Mains and no broker yet: yellow = red + green.
    EXPECT_EQ(rig.red.level(), Level::HIGH);
    EXPECT_EQ(rig.green.level(), Level::HIGH);
    EXPECT_EQ(rig.blue.level(), Level::LOW);
}

// 2 ---------------------------------------------------------------------------
TEST(AlarmControllerThread, EventDrivesOutputsAndComm) {
    Rig rig{IntrusionState::DISARMED};
    rig.controller.start();
    ASSERT_TRUE(isStatus(rig.popComm(), ArmedStatus::DISARMED));  // boot status

    ASSERT_TRUE(rig.events.tryPush(ev(EventType::EVT_REMOTE_ARM, EventSource::REMOTE)));

    const CommCommand armedRecord{RecordEvent{EventLogType::ARMED, EventLogDetail::REMOTE}};
    const std::optional<CommCommand> first = rig.popComm();
    ASSERT_TRUE(first);
    EXPECT_TRUE(*first == armedRecord);
    EXPECT_TRUE(isStatus(rig.popComm(), ArmedStatus::ARMED));  // the status comes last
    EXPECT_TRUE(eventually(
        [&] { return rig.pwm.sentAt(PwmChannel::RED_LED, tones::kLedOn).has_value(); }));
}

// 3 ---------------------------------------------------------------------------
TEST(AlarmControllerThread, WakesAtLogicDeadline) {
    IntrusionConfig cfg;
    cfg.entryDelay = 100ms;
    Rig rig{IntrusionState::ARMED, 16, cfg};
    rig.controller.start();
    ASSERT_TRUE(isStatus(rig.popComm(), ArmedStatus::ARMED));

    ASSERT_TRUE(rig.events.tryPush(ev(EventType::EVT_MOTION_DETECTED, EventSource::IR1)));

    ASSERT_TRUE(eventually(
        [&] { return rig.pwm.sentAt(PwmChannel::SPEAKER, tones::kIntrusion).has_value(); }));
    const Time warning = *rig.pwm.sentAt(PwmChannel::SPEAKER, tones::kEntryWarning);
    const Time alarm = *rig.pwm.sentAt(PwmChannel::SPEAKER, tones::kIntrusion);
    // Woken by nextDeadline(), not by the 1 s limit.
    EXPECT_GE(ms(alarm - warning), 90);
    EXPECT_LT(ms(alarm - warning), 600);
}

// 4 ---------------------------------------------------------------------------
TEST(AlarmControllerThread, WakesAtOutputRestore) {
    IntrusionConfig cfg;
    cfg.entryDelay = 10000ms;  // stays in ENTRY_DELAY for the whole test
    Rig rig{IntrusionState::ARMED, 16, cfg};
    rig.controller.start();
    ASSERT_TRUE(isStatus(rig.popComm(), ArmedStatus::ARMED));

    ASSERT_TRUE(rig.events.tryPush(ev(EventType::EVT_MOTION_DETECTED, EventSource::IR1)));
    ASSERT_TRUE(eventually(
        [&] { return rig.pwm.sentAt(PwmChannel::SPEAKER, tones::kEntryWarning).has_value(); }));

    // Button outside DISARMED: error beep played over the warning.
    ASSERT_TRUE(rig.events.tryPush(ev(EventType::EVT_BUTTON_PRESS)));
    ASSERT_TRUE(eventually([&] {
        return rig.pwm.sentAt(PwmChannel::SPEAKER, tones::kEntryWarning, 1).has_value();
    }));
    const Time beep = *rig.pwm.sentAt(PwmChannel::SPEAKER, tones::kErrorBeep);
    const Time restored = *rig.pwm.sentAt(PwmChannel::SPEAKER, tones::kEntryWarning, 1);
    // Woken by nextRestore() when the 300 ms beep ends, not by the 1 s limit.
    const long beepMs = ms(tones::beepDuration(Beep::ERROR));
    EXPECT_GE(ms(restored - beep), beepMs - 10);
    EXPECT_LT(ms(restored - beep), beepMs + 500);
}

// 5 ---------------------------------------------------------------------------
TEST(AlarmControllerThread, RefusedStatusIsDeliveredLater) {
    Rig rig{IntrusionState::DISARMED, 1};
    rig.controller.start();
    ASSERT_TRUE(eventually([&] { return rig.comm.highWater() == 1; }));  // boot status fills it

    ASSERT_TRUE(rig.events.tryPush(ev(EventType::EVT_REMOTE_ARM, EventSource::REMOTE)));
    ASSERT_TRUE(eventually([&] { return rig.comm.rejected() >= 2; }));  // record + status

    ASSERT_TRUE(isStatus(rig.comm.tryPop(), ArmedStatus::DISARMED));  // make room
    // Retried at the next wake-up: the 1 s tick, as no event arrives.
    EXPECT_TRUE(isStatus(rig.popComm(), ArmedStatus::ARMED));
}

// 6 ---------------------------------------------------------------------------
TEST(AlarmControllerThread, NewerStatusReplacesPending) {
    Rig rig{IntrusionState::DISARMED, 1};
    rig.controller.start();
    ASSERT_TRUE(eventually([&] { return rig.comm.highWater() == 1; }));

    ASSERT_TRUE(rig.events.tryPush(ev(EventType::EVT_REMOTE_ARM, EventSource::REMOTE)));
    ASSERT_TRUE(rig.events.tryPush(keypadPin()));
    // DISARMED again: the red LED is stopped after it was turned on, so both events have
    // been processed while the CommQueue was still full.
    ASSERT_TRUE(eventually([&] {
        return rig.pwm.sentAt(PwmChannel::RED_LED, tones::kLedOn).has_value() &&
               rig.pwm.sentAt(PwmChannel::RED_LED, tones::kSilence).has_value();
    }));

    ASSERT_TRUE(isStatus(rig.comm.tryPop(), ArmedStatus::DISARMED));  // boot status
    // Until the newest status arrives, nothing may carry the superseded ARMED status.
    std::optional<CommCommand> c;
    do {
        c = rig.popComm();
        ASSERT_TRUE(c) << "the newest status never arrived";
        EXPECT_FALSE(isStatus(c, ArmedStatus::ARMED));
    } while (!isStatus(c, ArmedStatus::DISARMED));
    EXPECT_FALSE(rig.comm.tryPop());
}

// 7 ---------------------------------------------------------------------------
TEST(AlarmControllerThread, RefusedRecordIsCountedByQueue) {
    Rig rig{IntrusionState::DISARMED, 1};
    rig.controller.start();
    ASSERT_TRUE(eventually([&] { return rig.comm.highWater() == 1; }));
    EXPECT_EQ(rig.comm.rejected(), 0u);

    ASSERT_TRUE(rig.events.tryPush(ev(EventType::EVT_REMOTE_ARM, EventSource::REMOTE)));
    ASSERT_TRUE(eventually([&] { return rig.comm.rejected() >= 2; }));  // record + status

    ASSERT_TRUE(rig.comm.tryPop());  // boot status
    // The pending status is the next item: the refused record is lost, never resent.
    EXPECT_TRUE(isStatus(rig.popComm(), ArmedStatus::ARMED));
    EXPECT_FALSE(rig.comm.tryPop());
}

// 8 ---------------------------------------------------------------------------
TEST(AlarmControllerThread, ClosedEventQueueDeliversAllThenStops) {
    Rig rig{IntrusionState::DISARMED};
    rig.controller.start();
    ASSERT_TRUE(isStatus(rig.popComm(), ArmedStatus::DISARMED));

    ASSERT_TRUE(rig.events.tryPush(ev(EventType::EVT_REMOTE_ARM, EventSource::REMOTE)));
    ASSERT_TRUE(rig.events.tryPush(keypadPin()));
    rig.events.close();  // clean stop: producers first

    rig.controller.join();  // ends by itself once the queue is closed and empty
    EXPECT_FALSE(rig.controller.failed());

    const std::vector<CommCommand> expected{
        RecordEvent{EventLogType::ARMED, EventLogDetail::REMOTE},
        PublishStatus{ArmedStatus::ARMED},
        RecordEvent{EventLogType::DISARMED, EventLogDetail::LOCAL},
        PublishStatus{ArmedStatus::DISARMED}};
    for (std::size_t i = 0; i < expected.size(); ++i) {
        const std::optional<CommCommand> c = rig.comm.tryPop();
        ASSERT_TRUE(c) << "missing command " << i;
        EXPECT_TRUE(*c == expected[i]) << "command " << i << " differs";
    }
    EXPECT_FALSE(rig.comm.tryPop());
}

// 9 ---------------------------------------------------------------------------
TEST(AlarmControllerThread, UsesApprovedSchedulingValues) {
    Rig rig{IntrusionState::DISARMED};
    EXPECT_EQ(rig.controller.name(), "vigil-control");
    EXPECT_EQ(AlarmControllerThread::kPriority, 80);
    EXPECT_EQ(rig.controller.heartbeatTimeout(), Duration{3000});
    EXPECT_EQ(rig.controller.maxWait(), Duration{1000});
}

// 10 --------------------------------------------------------------------------
TEST(AlarmControllerThread, IdleTickKeepsHeartbeatFresh) {
    Rig rig{IntrusionState::DISARMED};
    rig.controller.start();
    const Time started = rig.controller.lastHeartbeat();  // set by start()

    // No events at all: the 1 s tick still refreshes the heartbeat, well inside 3 s.
    EXPECT_TRUE(eventually([&] { return rig.controller.lastHeartbeat() >= started + 900ms; },
                           2500ms));
    EXPECT_FALSE(rig.controller.failed());
}

// C11 --------------------------------------------------------------------------
TEST(AlarmControllerThread, RefusedSavePinIsReportedAsFailure) {
    Rig rig{IntrusionState::DISARMED, 1};
    rig.controller.start();
    ASSERT_TRUE(eventually([&] { return rig.comm.highWater() == 1; }));  // boot status fills it

    ASSERT_TRUE(rig.events.tryPush(changePin("1234", "5678")));
    ASSERT_TRUE(eventually([&] { return rig.comm.rejected() >= 1; }));  // SavePin refused

    ASSERT_TRUE(isStatus(rig.comm.tryPop(), ArmedStatus::DISARMED));  // make room
    // Had the pending PIN stayed (no EVT_PIN_SAVE_FAILED), this would be BUSY and send nothing.
    ASSERT_TRUE(rig.events.tryPush(changePin("1234", "8765")));
    const std::optional<CommCommand> c = rig.popComm();
    ASSERT_TRUE(c);
    ASSERT_TRUE(std::holds_alternative<SavePin>(*c));
    EXPECT_TRUE(PinHasher::verify(digits("8765"), std::get<SavePin>(*c).hash));
}

// S7-1 -------------------------------------------------------------------------
TEST(AlarmControllerThread, RefusedSequenceRaisesOneSpeakerFault) {
    Rig rig{IntrusionState::ARMED};
    rig.pwm.refuseEverything();
    rig.controller.start();

    // The boot step already turns the red LED on, so the driver refuses at once.
    ASSERT_TRUE(isStatus(rig.popComm(), ArmedStatus::ARMED));
    const CommCommand fault{RecordEvent{EventLogType::FAULT, EventLogDetail::SPEAKER}};
    const std::optional<CommCommand> first = rig.popComm();
    ASSERT_TRUE(first);
    EXPECT_TRUE(*first == fault);

    // More refusals, no second FAULT: only the disarm and its status follow.
    ASSERT_TRUE(rig.events.tryPush(ev(EventType::EVT_BUTTON_PRESS)));  // error beep, refused
    ASSERT_TRUE(rig.events.tryPush(keypadPin()));
    rig.events.close();
    rig.controller.join();
    EXPECT_FALSE(rig.controller.failed());
    std::optional<CommCommand> c = rig.comm.tryPop();
    ASSERT_TRUE(c);
    EXPECT_TRUE((*c == CommCommand{RecordEvent{EventLogType::DISARMED, EventLogDetail::LOCAL}}));
    EXPECT_TRUE(isStatus(rig.comm.tryPop(), ArmedStatus::DISARMED));
    EXPECT_FALSE(rig.comm.tryPop());
}
