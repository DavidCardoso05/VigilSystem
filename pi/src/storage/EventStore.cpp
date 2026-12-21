#include "vigil/storage/EventStore.hpp"

#include <SQLiteCpp/Column.h>
#include <SQLiteCpp/Statement.h>
#include <syslog.h>

#include <chrono>
#include <exception>
#include <limits>
#include <utility>

#include "vigil/core/IsoTime.hpp"

namespace vigil {

namespace {

// The texts must match the CHECK list of EVENT_LOG. No `default:` in the switches, so the
// compiler warns when an enumerator is added and not converted here.
const char* typeText(EventLogType type) {
    switch (type) {
    case EventLogType::ARMED:           return "ARMED";
    case EventLogType::DISARMED:        return "DISARMED";
    case EventLogType::WRONG_PIN:       return "WRONG_PIN";
    case EventLogType::PIN_CHANGED:     return "PIN_CHANGED";
    case EventLogType::PIN_LOCKOUT:     return "PIN_LOCKOUT";
    case EventLogType::INTRUSION_ALARM: return "INTRUSION_ALARM";
    case EventLogType::ALARM_SILENCED:  return "ALARM_SILENCED";
    case EventLogType::FIRE_ALARM:      return "FIRE_ALARM";
    case EventLogType::HAZARD_CLEARED:  return "HAZARD_CLEARED";
    case EventLogType::POWER_LOST:      return "POWER_LOST";
    case EventLogType::POWER_RESTORED:  return "POWER_RESTORED";
    case EventLogType::LOW_BATTERY:     return "LOW_BATTERY";
    case EventLogType::SHUTDOWN:        return "SHUTDOWN";
    case EventLogType::FAULT:           return "FAULT";
    }
    return nullptr;  // not an enumerator: bound as NULL, so NOT NULL refuses the row
}

// nullptr means "details is NULL".
const char* detailText(EventLogDetail detail) {
    switch (detail) {
    case EventLogDetail::NONE:        return nullptr;
    case EventLogDetail::LOCAL:       return "LOCAL";
    case EventLogDetail::REMOTE:      return "REMOTE";
    case EventLogDetail::IR1:         return "IR1";
    case EventLogDetail::IR2:         return "IR2";
    case EventLogDetail::DETECTED:    return "DETECTED";
    case EventLogDetail::REACTIVATED: return "REACTIVATED";
    case EventLogDetail::FIRE:        return "FIRE";
    case EventLogDetail::MQ2:         return "MQ2";
    case EventLogDetail::KEYPAD:      return "KEYPAD";
    case EventLogDetail::SPEAKER:     return "SPEAKER";
    case EventLogDetail::POWER_MONITOR: return "POWER_MONITOR";
    case EventLogDetail::DATABASE:    return "DATABASE";
    }
    return nullptr;
}

std::string nowText() {
    return formatIsoUtc(std::chrono::system_clock::now());
}

}  // namespace

// Each function is one function-try-block: its whole body is inside the try, so no
// exception (SQLiteCpp, std::bad_alloc, ...) can leave it. Statements are prepared on every
// call, so a failure never leaves one half-used for the next call.

bool EventStore::append(EventLogType type, EventLogDetail detail) noexcept
try {
    SQLite::Statement insert(db_.connection(),
                             "INSERT INTO EVENT_LOG (event_type, timestamp, details, status) "
                             "VALUES (?, ?, ?, 'PENDING')");
    insert.bind(1, typeText(type));
    insert.bind(2, nowText());
    const char* details = detailText(detail);
    if (details != nullptr) {
        insert.bind(3, details);
    } else {
        insert.bind(3);  // NULL
    }
    insert.exec();
    return true;
} catch (const std::exception& e) {
    syslog(LOG_ERR, "EventStore::append failed: %s", e.what());
    return false;
} catch (...) {
    syslog(LOG_ERR, "EventStore::append failed: unknown error");
    return false;
}

std::optional<EventLogType> EventStore::lastArmEvent() noexcept
try {
    SQLite::Statement query(db_.connection(),
                            "SELECT event_type FROM EVENT_LOG "
                            "WHERE event_type IN ('ARMED', 'DISARMED') ORDER BY id DESC LIMIT 1");
    if (!query.executeStep()) {
        return std::nullopt;
    }
    const std::string type = query.getColumn(0).getString();
    if (type == typeText(EventLogType::ARMED)) {
        return EventLogType::ARMED;
    }
    if (type == typeText(EventLogType::DISARMED)) {
        return EventLogType::DISARMED;
    }
    return std::nullopt;
} catch (const std::exception& e) {
    syslog(LOG_ERR, "EventStore::lastArmEvent failed: %s", e.what());
    return std::nullopt;
} catch (...) {
    syslog(LOG_ERR, "EventStore::lastArmEvent failed: unknown error");
    return std::nullopt;
}

std::vector<StoredEvent> EventStore::pending(std::size_t limit) noexcept
try {
    SQLite::Statement query(db_.connection(),
                            "SELECT id, event_type, timestamp, details FROM EVENT_LOG "
                            "WHERE status = 'PENDING' ORDER BY id LIMIT ?");
    // A negative LIMIT means "no limit" in SQLite, so a huge size_t must not wrap around.
    constexpr std::size_t kMaxLimit =
        static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max());
    query.bind(1, static_cast<std::int64_t>(limit < kMaxLimit ? limit : kMaxLimit));

    std::vector<StoredEvent> rows;
    while (query.executeStep()) {
        StoredEvent row;
        row.id = query.getColumn(0).getInt64();
        row.type = query.getColumn(1).getString();
        row.timestamp = query.getColumn(2).getString();
        const SQLite::Column details = query.getColumn(3);
        if (!details.isNull()) {
            row.details = details.getString();
        }
        rows.push_back(std::move(row));
    }
    return rows;
} catch (const std::exception& e) {
    syslog(LOG_ERR, "EventStore::pending failed: %s", e.what());
    return {};
} catch (...) {
    syslog(LOG_ERR, "EventStore::pending failed: unknown error");
    return {};
}

bool EventStore::markSent(std::int64_t id) noexcept
try {
    SQLite::Statement update(db_.connection(),
                             "UPDATE EVENT_LOG SET status = 'SENT', sent_at = ? WHERE id = ?");
    update.bind(1, nowText());
    update.bind(2, id);
    return update.exec() == 1;  // rows changed: 0 when there is no such id
} catch (const std::exception& e) {
    syslog(LOG_ERR, "EventStore::markSent failed: %s", e.what());
    return false;
} catch (...) {
    syslog(LOG_ERR, "EventStore::markSent failed: unknown error");
    return false;
}

}  // namespace vigil
