// L1 tests for OutboxPublisher with a fake transport and an in-memory database: order, one
// event at a time, pacing, what each PUBACK outcome does, and a lost link. Time is injected.
#include <gtest/gtest.h>

#include <SQLiteCpp/Database.h>

#include <chrono>
#include <cstdint>
#include <string>
#include <vector>

#include "fakes/FakeTransport.hpp"
#include "vigil/net/OutboxPublisher.hpp"
#include "vigil/net/Protocol.hpp"
#include "vigil/storage/Database.hpp"
#include "vigil/storage/EventStore.hpp"

using namespace vigil;
using namespace std::chrono_literals;
using test::FakeTransport;

namespace {

const Time T0 = Time{} + std::chrono::hours(1);

class OutboxTest : public ::testing::Test {
protected:
    void SetUp() override {
        transport.startConnect();  // the fake connects at once
        outbox.onSessionReady();
    }

    void add(EventLogType type) {
        ASSERT_TRUE(store.append(type, EventLogDetail::LOCAL));
        outbox.notifyNewEvent();
    }

    std::string status(std::int64_t id) {
        return db.connection()
            .execAndGet("SELECT status FROM EVENT_LOG WHERE id = " + std::to_string(id))
            .getString();
    }

    // event_id of the n-th message sent, from its payload.
    std::int64_t sentId(std::size_t n) {
        const std::vector<FakeTransport::Sent> s = transport.sent();
        if (n >= s.size()) {
            return -1;
        }
        const std::string& p = s[n].msg.payload;
        const std::size_t at = p.find("\"event_id\":");
        return at == std::string::npos ? -1 : std::stoll(p.substr(at + 11));
    }

    OpId lastOp() { return transport.sent().back().id; }
    std::size_t sentCount() { return transport.sent().size(); }

    Database db{":memory:"};
    EventStore store{db};
    Protocol protocol{"home1"};
    FakeTransport transport;
    OutboxPublisher outbox{store, protocol, transport};
};

}  // namespace

TEST_F(OutboxTest, OldestFirstAndOneAtATime) {
    add(EventLogType::ARMED);
    add(EventLogType::DISARMED);
    outbox.service(T0);
    ASSERT_EQ(sentCount(), 1u);
    EXPECT_EQ(sentId(0), 1);
    EXPECT_TRUE(transport.sent()[0].tracked);
    outbox.service(T0 + 1s);  // PUBACK not there yet: nothing more
    EXPECT_EQ(sentCount(), 1u);
}

TEST_F(OutboxTest, PubackMarksSentAndTheNextFollowsAfterThePacing) {
    add(EventLogType::ARMED);
    add(EventLogType::DISARMED);
    outbox.service(T0);
    transport.complete(lastOp(), OpResult{OpState::OK, 0});
    outbox.service(T0 + 50ms);  // reads the PUBACK
    EXPECT_EQ(status(1), "SENT");
    outbox.service(T0 + 150ms);  // still inside the 200 ms slot
    EXPECT_EQ(sentCount(), 1u);
    outbox.service(T0 + 200ms);
    ASSERT_EQ(sentCount(), 2u);
    EXPECT_EQ(sentId(1), 2);
}

TEST_F(OutboxTest, NeverMoreThanFivePerSecond) {
    for (int i = 0; i < 10; ++i) {
        add(EventLogType::WRONG_PIN);
    }
    transport.setAutoAck(true);
    for (int ms = 0; ms < 1000; ms += 10) {
        outbox.service(T0 + Duration{ms});
    }
    EXPECT_LE(sentCount(), 5u);
    EXPECT_GE(sentCount(), 4u);
}

TEST_F(OutboxTest, QuotaExceededRetriesTheSameEventAfterOneSecond) {
    add(EventLogType::ARMED);
    add(EventLogType::DISARMED);
    outbox.service(T0);
    transport.complete(lastOp(), OpResult{OpState::FAILED, 0x97});
    outbox.service(T0 + 10ms);
    EXPECT_EQ(status(1), "PENDING");
    outbox.service(T0 + 900ms);
    EXPECT_EQ(sentCount(), 1u);
    outbox.service(T0 + 1010ms);
    ASSERT_EQ(sentCount(), 2u);
    EXPECT_EQ(sentId(1), 1);  // the same event again: the order is kept
}

TEST_F(OutboxTest, OtherRefusalRetriesAfterSixtySeconds) {
    add(EventLogType::FIRE_ALARM);
    outbox.service(T0);
    transport.complete(lastOp(), OpResult{OpState::FAILED, 0x87});
    outbox.service(T0 + 10ms);
    outbox.service(T0 + 59s);
    EXPECT_EQ(sentCount(), 1u);
    outbox.service(T0 + 60s + 10ms);
    ASSERT_EQ(sentCount(), 2u);
    EXPECT_EQ(sentId(1), 1);
}

TEST_F(OutboxTest, LibraryErrorRetriesAtTheNextSlot) {
    add(EventLogType::ARMED);
    outbox.service(T0);
    transport.complete(lastOp(), OpResult{OpState::FAILED, -3});
    outbox.service(T0 + 10ms);
    outbox.service(T0 + 200ms);
    ASSERT_EQ(sentCount(), 2u);
    EXPECT_EQ(sentId(1), 1);
}

TEST_F(OutboxTest, LostLinkForgetsTheEventInFlightAndStartsAgain) {
    add(EventLogType::ARMED);
    outbox.service(T0);
    transport.dropLink();
    outbox.onLinkLost();
    outbox.service(T0 + 1s);
    EXPECT_EQ(sentCount(), 1u);  // no session: nothing sent
    EXPECT_EQ(status(1), "PENDING");

    transport.startConnect();
    outbox.onSessionReady();
    outbox.service(T0 + 2s);
    ASSERT_EQ(sentCount(), 2u);
    EXPECT_EQ(sentId(1), 1);
}

TEST_F(OutboxTest, NoDatabaseReadUntilANewEventIsNotified) {
    outbox.service(T0);  // empty: stops reading
    ASSERT_TRUE(store.append(EventLogType::ARMED));  // stored without notifyNewEvent()
    outbox.service(T0 + 1s);
    EXPECT_EQ(sentCount(), 0u);
    outbox.notifyNewEvent();
    outbox.service(T0 + 2s);
    EXPECT_EQ(sentCount(), 1u);
}

TEST_F(OutboxTest, FailedMarkSentWaitsBeforeSendingAgain) {
    add(EventLogType::ARMED);
    outbox.service(T0);
    db.connection().exec("PRAGMA query_only = ON");  // writes fail as on a read-only disk
    transport.complete(lastOp(), OpResult{OpState::OK, 0});
    outbox.service(T0 + 10ms);
    outbox.service(T0 + 30s);
    EXPECT_EQ(sentCount(), 1u);  // no resend loop while the disk is failing
    outbox.service(T0 + 60s + 20ms);
    EXPECT_EQ(sentCount(), 2u);  // a harmless duplicate: the app drops it
}
