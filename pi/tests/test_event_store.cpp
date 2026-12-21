// L1 tests for EventStore: the stored rows, the start-up query, the outbox queries, and
// that no public function throws when SQLite fails. Writes are made to fail with
// PRAGMA query_only (the same "readonly database" error as a read-only disk, at execution
// time); reads are made to fail by dropping the table.
#include <gtest/gtest.h>

#include <SQLiteCpp/Database.h>

#include <chrono>
#include <cstdint>
#include <optional>
#include <regex>
#include <string>
#include <utility>
#include <vector>

#include "vigil/core/IsoTime.hpp"
#include "vigil/storage/Database.hpp"
#include "vigil/storage/EventStore.hpp"

using namespace vigil;

namespace {

class EventStoreTest : public ::testing::Test {
protected:
    // Column `column` of the row with this id, or "NULL".
    std::string field(std::int64_t id, const std::string& column) {
        SQLite::Database& c = db.connection();
        const std::string sql =
            "SELECT IFNULL(" + column + ", 'NULL') FROM EVENT_LOG WHERE id = " +
            std::to_string(id);
        return c.execAndGet(sql).getString();
    }

    std::int64_t lastId() { return db.connection().getLastInsertRowid(); }

    Database db{":memory:"};
    EventStore store{db};
};

bool isIsoUtc(const std::string& text) {
    static const std::regex form(R"(^\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2}Z$)");
    return std::regex_match(text, form);
}

}  // namespace

// ---- append -------------------------------------------------------------------------------

TEST_F(EventStoreTest, AppendStoresAPendingRowWithItsTexts) {
    ASSERT_TRUE(store.append(EventLogType::ARMED, EventLogDetail::LOCAL));
    const std::int64_t id = lastId();
    EXPECT_EQ(field(id, "event_type"), "ARMED");
    EXPECT_EQ(field(id, "details"), "LOCAL");
    EXPECT_EQ(field(id, "status"), "PENDING");
    EXPECT_EQ(field(id, "sent_at"), "NULL");
}

TEST_F(EventStoreTest, AppendStoresTheComponentOfAFault) {
    const std::vector<std::pair<EventLogDetail, std::string>> components{
        {EventLogDetail::IR1, "IR1"},         {EventLogDetail::IR2, "IR2"},
        {EventLogDetail::MQ2, "MQ2"},         {EventLogDetail::KEYPAD, "KEYPAD"},
        {EventLogDetail::SPEAKER, "SPEAKER"}, {EventLogDetail::POWER_MONITOR, "POWER_MONITOR"},
        {EventLogDetail::DATABASE, "DATABASE"}};
    for (const auto& [detail, text] : components) {
        ASSERT_TRUE(store.append(EventLogType::FAULT, detail));
        EXPECT_EQ(field(lastId(), "event_type"), "FAULT");
        EXPECT_EQ(field(lastId(), "details"), text);
    }
}

TEST_F(EventStoreTest, AppendWithoutDetailStoresNull) {
    ASSERT_TRUE(store.append(EventLogType::HAZARD_CLEARED));
    EXPECT_EQ(field(lastId(), "details"), "NULL");
}

TEST_F(EventStoreTest, AppendStampsTheCurrentTimeInIsoUtc) {
    const std::string before = formatIsoUtc(std::chrono::system_clock::now());
    ASSERT_TRUE(store.append(EventLogType::DISARMED, EventLogDetail::REMOTE));
    const std::string after = formatIsoUtc(std::chrono::system_clock::now());

    const std::string stamp = field(lastId(), "timestamp");
    EXPECT_TRUE(isIsoUtc(stamp)) << stamp;
    // ISO 8601 text in one fixed form sorts like the time it shows.
    EXPECT_LE(before, stamp);
    EXPECT_LE(stamp, after);
}

TEST_F(EventStoreTest, AppendRefusesAValueThatIsNotAnEventType) {
    const auto notAType = static_cast<EventLogType>(200);
    bool ok = true;
    EXPECT_NO_THROW(ok = store.append(notAType));
    EXPECT_FALSE(ok);
    EXPECT_TRUE(store.pending(10).empty());
}

// ---- lastArmEvent -------------------------------------------------------------------------

TEST_F(EventStoreTest, LastArmEventIsEmptyWithoutEvents) {
    EXPECT_EQ(store.lastArmEvent(), std::nullopt);
}

TEST_F(EventStoreTest, LastArmEventReturnsTheLatestOfArmedAndDisarmed) {
    ASSERT_TRUE(store.append(EventLogType::ARMED, EventLogDetail::LOCAL));
    ASSERT_TRUE(store.append(EventLogType::DISARMED, EventLogDetail::REMOTE));
    EXPECT_EQ(store.lastArmEvent(), EventLogType::DISARMED);

    ASSERT_TRUE(store.append(EventLogType::ARMED, EventLogDetail::REMOTE));
    EXPECT_EQ(store.lastArmEvent(), EventLogType::ARMED);
}

TEST_F(EventStoreTest, LastArmEventIgnoresOtherTypesAfterIt) {
    ASSERT_TRUE(store.append(EventLogType::ARMED, EventLogDetail::LOCAL));
    ASSERT_TRUE(store.append(EventLogType::WRONG_PIN, EventLogDetail::LOCAL));
    ASSERT_TRUE(store.append(EventLogType::INTRUSION_ALARM, EventLogDetail::IR1));
    EXPECT_EQ(store.lastArmEvent(), EventLogType::ARMED);
}

// ---- pending / markSent -------------------------------------------------------------------

TEST_F(EventStoreTest, PendingReturnsTheRowsInIdOrder) {
    ASSERT_TRUE(store.append(EventLogType::ARMED, EventLogDetail::LOCAL));
    ASSERT_TRUE(store.append(EventLogType::FIRE_ALARM, EventLogDetail::DETECTED));
    ASSERT_TRUE(store.append(EventLogType::HAZARD_CLEARED));

    const std::vector<StoredEvent> rows = store.pending(10);
    ASSERT_EQ(rows.size(), 3u);
    EXPECT_LT(rows[0].id, rows[1].id);
    EXPECT_LT(rows[1].id, rows[2].id);
    EXPECT_EQ(rows[0].type, "ARMED");
    EXPECT_EQ(rows[0].details, std::optional<std::string>{"LOCAL"});
    EXPECT_EQ(rows[1].type, "FIRE_ALARM");
    EXPECT_EQ(rows[1].details, std::optional<std::string>{"DETECTED"});
    EXPECT_EQ(rows[2].type, "HAZARD_CLEARED");
    EXPECT_EQ(rows[2].details, std::nullopt);
    EXPECT_TRUE(isIsoUtc(rows[2].timestamp)) << rows[2].timestamp;
}

TEST_F(EventStoreTest, PendingRespectsTheLimit) {
    for (int i = 0; i < 5; ++i) {
        ASSERT_TRUE(store.append(EventLogType::WRONG_PIN, EventLogDetail::LOCAL));
    }
    const std::vector<StoredEvent> rows = store.pending(2);
    ASSERT_EQ(rows.size(), 2u);
    EXPECT_EQ(rows[0].id, 1);  // the oldest ones
    EXPECT_EQ(rows[1].id, 2);
}

TEST_F(EventStoreTest, MarkSentUpdatesTheRowAndRemovesItFromPending) {
    ASSERT_TRUE(store.append(EventLogType::ARMED, EventLogDetail::LOCAL));
    const std::int64_t first = lastId();
    ASSERT_TRUE(store.append(EventLogType::DISARMED, EventLogDetail::LOCAL));
    const std::int64_t second = lastId();

    EXPECT_TRUE(store.markSent(first));
    EXPECT_EQ(field(first, "status"), "SENT");
    EXPECT_TRUE(isIsoUtc(field(first, "sent_at")));

    const std::vector<StoredEvent> rows = store.pending(10);
    ASSERT_EQ(rows.size(), 1u);
    EXPECT_EQ(rows[0].id, second);
}

TEST_F(EventStoreTest, MarkSentOfAnUnknownIdIsFalse) {
    EXPECT_FALSE(store.markSent(42));
}

// ---- failures: false / empty, never an exception ------------------------------------------

TEST_F(EventStoreTest, AppendFailsWithoutThrowingWhenWritesAreRefused) {
    db.connection().exec("PRAGMA query_only = ON");
    bool ok = true;
    EXPECT_NO_THROW(ok = store.append(EventLogType::ARMED, EventLogDetail::LOCAL));
    EXPECT_FALSE(ok);
}

TEST_F(EventStoreTest, MarkSentFailsWithoutThrowingWhenWritesAreRefused) {
    ASSERT_TRUE(store.append(EventLogType::ARMED, EventLogDetail::LOCAL));
    const std::int64_t id = lastId();
    db.connection().exec("PRAGMA query_only = ON");
    bool ok = true;
    EXPECT_NO_THROW(ok = store.markSent(id));
    EXPECT_FALSE(ok);
}

TEST_F(EventStoreTest, LastArmEventFailsWithoutThrowingWhenTheTableIsMissing) {
    db.connection().exec("DROP TABLE EVENT_LOG");
    std::optional<EventLogType> last = EventLogType::ARMED;
    EXPECT_NO_THROW(last = store.lastArmEvent());
    EXPECT_EQ(last, std::nullopt);
}

TEST_F(EventStoreTest, PendingFailsWithoutThrowingWhenTheTableIsMissing) {
    db.connection().exec("DROP TABLE EVENT_LOG");
    std::vector<StoredEvent> rows(1);
    EXPECT_NO_THROW(rows = store.pending(10));
    EXPECT_TRUE(rows.empty());
}
