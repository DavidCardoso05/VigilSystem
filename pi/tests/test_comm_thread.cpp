// L1 tests for CommThread: only what the thread adds on top of Protocol, OutboxPublisher,
// ReconnectBackoff and the stores (each tested on its own): the order after a connection,
// the network state and the SavePin answer pushed (and retried) to the controller, the
// request_id ring, and what happens to a status or a reply while offline.
//
// The thread runs for real (SCHED_OTHER) with a fake transport and an in-memory database.
// kMaxWait is the approved 100 ms, so each step takes up to about 100 ms; the timeouts are
// wide so the tests pass on a loaded laptop and under ThreadSanitizer. The database is only
// read by the test after the thread has stopped (one owner at a time).
#include <gtest/gtest.h>

#include <SQLiteCpp/Database.h>

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include "fakes/FakeTransport.hpp"
#include "vigil/core/BlockingQueue.hpp"
#include "vigil/core/CommCommand.hpp"
#include "vigil/core/Event.hpp"
#include "vigil/logic/PinHasher.hpp"
#include "vigil/net/OutboxPublisher.hpp"
#include "vigil/net/Protocol.hpp"
#include "vigil/net/ReconnectBackoff.hpp"
#include "vigil/storage/Database.hpp"
#include "vigil/storage/EventStore.hpp"
#include "vigil/storage/PinStore.hpp"
#include "vigil/threads/CommThread.hpp"

using namespace vigil;
using namespace std::chrono_literals;
using test::FakeTransport;

namespace {

template <typename Pred>
bool eventually(Pred pred, Duration timeout = 3000ms) {
    const Time end = Clock::now() + timeout;
    while (Clock::now() < end) {
        if (pred()) {
            return true;
        }
        std::this_thread::sleep_for(1ms);
    }
    return pred();
}

InMessage command(const std::string& payload) {
    return InMessage{"vigil/home1/cmd", payload, false, true};
}

PinDigits digits(const char* d) {
    PinDigits p;
    p.assign(d, std::char_traits<char>::length(d));
    return p;
}

class CommThreadTest : public ::testing::Test {
protected:
    explicit CommThreadTest(std::size_t eventCapacity = 64) : events(eventCapacity) {
        transport.setAutoAck(true);
    }
    ~CommThreadTest() override { thread.stop(); }

    // Pops events until one of `type` arrives (others are discarded).
    std::optional<Event> waitFor(EventType type, Duration timeout = 3000ms) {
        std::optional<Event> found;
        eventually(
            [&] {
                while (std::optional<Event> e = events.tryPop()) {
                    if (e->type == type) {
                        found = std::move(e);
                        return true;
                    }
                }
                return false;
            },
            timeout);
        return found;
    }

    bool connected() {
        return eventually([&] { return !transport.sentOn("vigil/home1/connection").empty(); });
    }

    std::vector<FakeTransport::Sent> responses() {
        return transport.sentOn("vigil/home1/response");
    }

    BlockingQueue<CommCommand> comm{16};
    BlockingQueue<Event> events;
    FakeTransport transport;
    Database db{":memory:"};
    EventStore store{db};
    PinStore pins{db};
    Protocol protocol{"home1"};
    OutboxPublisher outbox{store, protocol, transport};
    ReconnectBackoff backoff{1};
    CommThread thread{comm, events, transport, protocol, store, pins, outbox, backoff};
};

class SmallEventQueueTest : public CommThreadTest {
protected:
    SmallEventQueueTest() : CommThreadTest(1) {}
};

}  // namespace

// ---- connection ---------------------------------------------------------------------------

TEST_F(CommThreadTest, AfterConnectingSendsOnlineThenStatusThenEvents) {
    ASSERT_TRUE(comm.tryPush(PublishStatus{ArmedStatus::ARMED}));
    ASSERT_TRUE(comm.tryPush(RecordEvent{EventLogType::ARMED, EventLogDetail::LOCAL}));
    thread.start();
    ASSERT_TRUE(eventually([&] { return transport.sent().size() >= 3; }));
    const std::vector<FakeTransport::Sent> s = transport.sent();
    EXPECT_EQ(s[0].msg.topic, "vigil/home1/connection");
    EXPECT_NE(s[0].msg.payload.find("online"), std::string::npos);
    EXPECT_EQ(s[1].msg.topic, "vigil/home1/status");
    EXPECT_NE(s[1].msg.payload.find("\"armed_state\":\"ARMED\""), std::string::npos);
    EXPECT_EQ(s[2].msg.topic, "vigil/home1/event");
    EXPECT_TRUE(s[2].tracked);
}

TEST_F(CommThreadTest, ReportsTheNetworkStateToTheController) {
    thread.start();
    ASSERT_TRUE(waitFor(EventType::EVT_NET_CONNECTED).has_value());
    transport.dropLink();
    EXPECT_TRUE(waitFor(EventType::EVT_NET_LOST).has_value());
}

TEST_F(CommThreadTest, FailedAttemptsBackOff) {
    transport.setConnectOutcome(OpResult{OpState::FAILED, 0x86});
    const Time start = Clock::now();
    thread.start();
    ASSERT_TRUE(eventually([&] { return transport.connectCalls() >= 2; }));
    // The first attempt is immediate, the second waits 0.5-1 s (plus up to 100 ms polling).
    EXPECT_GE(Clock::now() - start, 450ms);
    EXPECT_FALSE(waitFor(EventType::EVT_NET_CONNECTED, 200ms).has_value());
}

TEST_F(SmallEventQueueTest, NetworkStateIsRetriedUntilTheQueueAcceptsIt) {
    ASSERT_TRUE(events.tryPush(Event{}));  // the controller is "busy": the queue is full
    thread.start();
    ASSERT_TRUE(connected());
    std::this_thread::sleep_for(300ms);  // several refused tries
    EXPECT_EQ(events.tryPop()->type, EventType::EVT_TICK);
    EXPECT_TRUE(waitFor(EventType::EVT_NET_CONNECTED).has_value());
}

// ---- status -------------------------------------------------------------------------------

TEST_F(CommThreadTest, StatusReceivedOfflineKeepsTheTimeOfTheChange) {
    transport.setConnectOutcome(OpResult{});  // attempt stays in progress: offline
    thread.start();
    ASSERT_TRUE(comm.tryPush(PublishStatus{ArmedStatus::ARMED}));
    std::this_thread::sleep_for(1200ms);  // the wall clock moves at least one second
    transport.finishConnect(OpResult{OpState::OK, 0});
    ASSERT_TRUE(eventually([&] { return !transport.sentOn("vigil/home1/status").empty(); }));
    const std::string online = transport.sentOn("vigil/home1/connection").front().msg.payload;
    const std::string status = transport.sentOn("vigil/home1/status").front().msg.payload;
    const std::string onlineTime = online.substr(online.find("\"timestamp\":") + 13, 20);
    const std::string statusTime = status.substr(status.find("\"timestamp\":") + 13, 20);
    EXPECT_LT(statusTime, onlineTime);  // ISO 8601 UTC text sorts by time
}

// ---- commands and replies -----------------------------------------------------------------

TEST_F(CommThreadTest, CommandBecomesAnEventAndTheReplyCarriesItsRequestId) {
    thread.start();
    ASSERT_TRUE(connected());
    transport.deliver(command(R"({"request_id":"vigil-app-1a2b3c4d-18","type":"disarm","pin":"1234"})"));
    const std::optional<Event> ev = waitFor(EventType::EVT_REMOTE_DISARM);
    ASSERT_TRUE(ev.has_value());
    EXPECT_EQ(ev->source, EventSource::REMOTE);
    EXPECT_NE(ev->requestRef, 0u);
    EXPECT_EQ(std::string(ev->pin.data(), ev->pin.size()), "1234");

    ASSERT_TRUE(comm.tryPush(Reply{ev->requestRef, ReplyResult::INVALID_PIN, 0}));
    ASSERT_TRUE(eventually([&] { return !responses().empty(); }));
    EXPECT_EQ(responses().front().msg.payload,
              R"({"request_id":"vigil-app-1a2b3c4d-18","result":"INVALID_PIN"})");
}

TEST_F(CommThreadTest, ReplyWhoseSlotWasTakenByANewerCommandIsDropped) {
    thread.start();
    ASSERT_TRUE(connected());
    std::vector<std::uint32_t> refs;
    for (int i = 0; i < 17; ++i) {
        transport.deliver(command(R"({"request_id":"r)" + std::to_string(i) + R"(","type":"arm"})"));
    }
    ASSERT_TRUE(eventually([&] {
        while (std::optional<Event> e = events.tryPop()) {
            if (e->type == EventType::EVT_REMOTE_ARM) {
                refs.push_back(e->requestRef);
            }
        }
        return refs.size() == 17;
    }));
    ASSERT_TRUE(comm.tryPush(Reply{refs[0], ReplyResult::OK, 0}));   // slot reused by refs[16]
    ASSERT_TRUE(comm.tryPush(Reply{refs[16], ReplyResult::OK, 0}));
    ASSERT_TRUE(eventually([&] { return !responses().empty(); }));
    std::this_thread::sleep_for(300ms);
    ASSERT_EQ(responses().size(), 1u);
    EXPECT_NE(responses().front().msg.payload.find("\"r16\""), std::string::npos);
}

TEST_F(SmallEventQueueTest, CommandRefusedByTheEventQueueIsDroppedNotRetried) {
    thread.start();
    ASSERT_TRUE(connected());
    ASSERT_TRUE(waitFor(EventType::EVT_NET_CONNECTED).has_value());
    ASSERT_TRUE(events.tryPush(Event{}));  // full
    transport.deliver(command(R"({"request_id":"x","type":"arm"})"));
    ASSERT_TRUE(eventually([&] { return transport.inboxSize() == 0; }));
    std::this_thread::sleep_for(300ms);
    EXPECT_EQ(events.tryPop()->type, EventType::EVT_TICK);
    EXPECT_FALSE(waitFor(EventType::EVT_REMOTE_ARM, 300ms).has_value());
    ASSERT_TRUE(comm.tryPush(Reply{1, ReplyResult::OK, 0}));  // ref 1 was that command
    std::this_thread::sleep_for(300ms);
    EXPECT_TRUE(responses().empty());  // its slot was freed
}

TEST_F(CommThreadTest, ReplyWhileOfflineIsDropped) {
    thread.start();
    ASSERT_TRUE(connected());
    transport.deliver(command(R"({"request_id":"x","type":"arm"})"));
    const std::optional<Event> ev = waitFor(EventType::EVT_REMOTE_ARM);
    ASSERT_TRUE(ev.has_value());
    transport.setConnectOutcome(OpResult{});  // stays offline after the loss
    transport.dropLink();
    ASSERT_TRUE(waitFor(EventType::EVT_NET_LOST).has_value());
    ASSERT_TRUE(comm.tryPush(Reply{ev->requestRef, ReplyResult::OK, 0}));
    std::this_thread::sleep_for(300ms);
    // Finish the reconnection only once its attempt has started (after the backoff).
    ASSERT_TRUE(eventually([&] { return transport.connectCalls() >= 2; }));
    transport.finishConnect(OpResult{OpState::OK, 0});
    ASSERT_TRUE(waitFor(EventType::EVT_NET_CONNECTED).has_value());
    std::this_thread::sleep_for(200ms);
    EXPECT_TRUE(responses().empty());
}

TEST_F(CommThreadTest, AtMostEightMessagesPerWakeUp) {
    for (int i = 0; i < 20; ++i) {
        transport.deliver(InMessage{"vigil/home1/cmd", "{}", true, true});  // ignored: retained
    }
    thread.start();
    ASSERT_TRUE(eventually([&] { return transport.inboxSize() == 0; }));
    // Group the receptions by wake-up: wake-ups are ~100 ms apart, while one wake-up takes
    // its messages within microseconds. Reading the times afterwards does not depend on when
    // the test thread happens to look (it may run in the middle of a wake-up).
    const std::vector<Time> times = transport.receiveTimes();
    ASSERT_EQ(times.size(), 20u);
    std::vector<std::size_t> batches{1};
    for (std::size_t i = 1; i < times.size(); ++i) {
        if (times[i] - times[i - 1] > 50ms) {
            batches.push_back(0);
        }
        ++batches.back();
    }
    EXPECT_GE(batches.size(), 3u);  // 20 messages need at least three wake-ups
    for (const std::size_t b : batches) {
        EXPECT_LE(b, CommThread::kMaxMessagesPerWake);
    }
}

// ---- SavePin ------------------------------------------------------------------------------

TEST_F(SmallEventQueueTest, PinSavedAnswerIsRetriedUntilAccepted) {
    const PinHash hash = PinHasher::hash(digits("4321"));
    ASSERT_TRUE(events.tryPush(Event{}));  // full
    thread.start();
    ASSERT_TRUE(comm.tryPush(SavePin{hash}));
    std::this_thread::sleep_for(300ms);
    EXPECT_EQ(events.tryPop()->type, EventType::EVT_TICK);
    EXPECT_TRUE(waitFor(EventType::EVT_PIN_SAVED).has_value());
    thread.stop();
    const std::optional<PinHash> stored = pins.load();
    ASSERT_TRUE(stored.has_value());
    EXPECT_TRUE(PinHasher::verify(digits("4321"), *stored));
}

TEST_F(CommThreadTest, FailedSaveAnswersSaveFailed) {
    db.connection().exec("PRAGMA query_only = ON");  // writes fail as on a read-only disk
    thread.start();
    ASSERT_TRUE(comm.tryPush(SavePin{PinHasher::hash(digits("4321"))}));
    EXPECT_TRUE(waitFor(EventType::EVT_PIN_SAVE_FAILED).has_value());
}

// ---- RecordEvent --------------------------------------------------------------------------

TEST_F(CommThreadTest, RecordEventIsStoredAndSentAndMarkedSent) {
    thread.start();
    ASSERT_TRUE(connected());
    ASSERT_TRUE(comm.tryPush(RecordEvent{EventLogType::FIRE_ALARM, EventLogDetail::DETECTED}));
    ASSERT_TRUE(eventually([&] { return !transport.sentOn("vigil/home1/alert").empty(); }));
    std::this_thread::sleep_for(300ms);  // the auto-acknowledged PUBACK is read
    thread.stop();
    EXPECT_EQ(db.connection().execAndGet("SELECT status FROM EVENT_LOG WHERE id = 1").getString(),
              "SENT");
}
