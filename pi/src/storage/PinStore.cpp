#include "vigil/storage/PinStore.hpp"

#include <SQLiteCpp/Column.h>
#include <SQLiteCpp/Statement.h>
#include <syslog.h>

#include <chrono>
#include <exception>

#include "vigil/core/IsoTime.hpp"
#include "vigil/logic/PinHasher.hpp"

namespace vigil {

// Same form as EventStore: one function-try-block per function, statements prepared on
// every call. The messages never contain the stored text.

std::optional<PinHash> PinStore::load() noexcept
try {
    SQLite::Statement query(db_.connection(), "SELECT pin_hash FROM PIN_CONFIG WHERE id = 1");
    if (!query.executeStep()) {
        return std::nullopt;
    }
    // getText() points into SQLite's own copy: no extra std::string copy of the hash.
    const std::optional<PinHash> hash = PinHasher::parse(query.getColumn(0).getText());
    if (!hash) {
        syslog(LOG_ERR, "PinStore::load: the stored PIN hash is malformed");
    }
    return hash;
} catch (const std::exception& e) {
    syslog(LOG_ERR, "PinStore::load failed: %s", e.what());
    return std::nullopt;
} catch (...) {
    syslog(LOG_ERR, "PinStore::load failed: unknown error");
    return std::nullopt;
}

bool PinStore::save(const PinHash& hash) noexcept
try {
    // Upsert: one statement for the first PIN and for every change, so there is never a
    // moment without a row.
    SQLite::Statement upsert(db_.connection(),
                             "INSERT INTO PIN_CONFIG (id, pin_hash, updated_at) VALUES (1, ?, ?) "
                             "ON CONFLICT(id) DO UPDATE SET pin_hash = excluded.pin_hash, "
                             "updated_at = excluded.updated_at");
    upsert.bind(1, PinHasher::format(hash));
    upsert.bind(2, formatIsoUtc(std::chrono::system_clock::now()));
    return upsert.exec() == 1;
} catch (const std::exception& e) {
    syslog(LOG_ERR, "PinStore::save failed: %s", e.what());
    return false;
} catch (...) {
    syslog(LOG_ERR, "PinStore::save failed: unknown error");
    return false;
}

}  // namespace vigil
