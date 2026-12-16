#include "vigil/storage/Database.hpp"

#include <SQLiteCpp/Database.h>
#include <SQLiteCpp/Statement.h>
#include <syslog.h>

#include <exception>

namespace vigil {

namespace {

constexpr int kBusyTimeoutMs = 2000;

// Every event is stored PENDING and marked SENT when the broker acknowledges it (outbox).
// AUTOINCREMENT: an id is never reused, so the app never sees two events with one id.
// The CHECK lists make SQLite refuse an unknown type or status.
constexpr const char* kSchema = R"sql(
CREATE TABLE IF NOT EXISTS EVENT_LOG (
    id          INTEGER PRIMARY KEY AUTOINCREMENT,
    event_type  TEXT NOT NULL CHECK (event_type IN (
                    'ARMED','DISARMED','WRONG_PIN','PIN_CHANGED','PIN_LOCKOUT','ALARM_SILENCED',
                    'INTRUSION_ALARM','FIRE_ALARM','HAZARD_CLEARED','POWER_LOST','POWER_RESTORED',
                    'LOW_BATTERY','SHUTDOWN','FAULT')),
    timestamp   TEXT NOT NULL,
    details     TEXT NULL,
    status      TEXT NOT NULL CHECK (status IN ('PENDING','SENT')),
    sent_at     TEXT NULL
);
CREATE INDEX IF NOT EXISTS idx_event_status ON EVENT_LOG(status, id);
CREATE TABLE IF NOT EXISTS PIN_CONFIG (
    id          INTEGER PRIMARY KEY CHECK (id = 1),
    pin_hash    TEXT NOT NULL,
    updated_at  TEXT NOT NULL
);
)sql";

}  // namespace

Database::Database(const std::string& path)
    : db_(std::make_unique<SQLite::Database>(
          path, SQLite::OPEN_READWRITE | SQLite::OPEN_CREATE | SQLite::OPEN_FULLMUTEX,
          kBusyTimeoutMs)) {
    // WAL: a crash never leaves a half-written page in the main file. synchronous=FULL: a
    // committed event survives a power cut. (A ":memory:" database ignores both.)
    db_->exec("PRAGMA journal_mode=WAL");
    db_->exec("PRAGMA synchronous=FULL");
    db_->exec(kSchema);
}

Database::~Database() = default;

SQLite::Database& Database::connection() noexcept {
    return *db_;
}

bool Database::quickCheck() noexcept
try {
    SQLite::Statement check(*db_, "PRAGMA quick_check");
    // One row "ok" when nothing is wrong; otherwise one row per problem found.
    return check.executeStep() && check.getColumn(0).getString() == "ok";
} catch (const std::exception& e) {
    syslog(LOG_ERR, "Database::quickCheck failed: %s", e.what());
    return false;
} catch (...) {
    syslog(LOG_ERR, "Database::quickCheck failed: unknown error");
    return false;
}

}  // namespace vigil
