#pragma once
// EventStore: the EVENT_LOG table, which is both the event history and the outbox. Every
// event is stored PENDING; the publisher sends the pending rows in id order and marks each
// one SENT when the broker acknowledges it.
//
// Errors: no public function throws. A failure is written to syslog and reported by the
// return value; the event is then lost (the local alarm never depends on the disk).
// Not thread-safe: used by one thread at a time, like its Database.

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "vigil/core/CommCommand.hpp"
#include "vigil/storage/Database.hpp"

namespace vigil {

// One EVENT_LOG row as stored (text), ready to be published.
struct StoredEvent {
    std::int64_t id = 0;
    std::string type;                    // "ARMED"
    std::string timestamp;               // "2026-12-15T10:00:00Z"
    std::optional<std::string> details;  // NULL -> nullopt
};

class EventStore {
public:
    // Keeps only the reference; the database must outlive the store.
    explicit EventStore(Database& db) : db_(db) {}

    // Inserts one PENDING row stamped with the current wall-clock time.
    bool append(EventLogType type, EventLogDetail detail = EventLogDetail::NONE) noexcept;

    // The latest ARMED or DISARMED event (by id), to restore the state at start-up.
    // nullopt: there is none, or the read failed (start-up then begins DISARMED).
    std::optional<EventLogType> lastArmEvent() noexcept;

    // At most `limit` PENDING rows, oldest id first. Empty when there are none or on error
    // (the publisher simply tries again later).
    std::vector<StoredEvent> pending(std::size_t limit) noexcept;

    // Marks row `id` SENT with the current time. False if there is no such row or on error.
    bool markSent(std::int64_t id) noexcept;

private:
    Database& db_;
};

}  // namespace vigil
