#include "vigil/storage/StorageStartup.hpp"

#include <SQLiteCpp/Exception.h>
#include <sqlite3.h>
#include <syslog.h>

#include <chrono>
#include <exception>
#include <filesystem>
#include <optional>
#include <system_error>

#include "vigil/core/IsoTime.hpp"
#include "vigil/logic/PinHasher.hpp"
#include "vigil/storage/EventStore.hpp"
#include "vigil/storage/PinStore.hpp"

namespace vigil {

namespace fs = std::filesystem;

namespace {

enum class OpenResult { OK, BAD_CONTENTS, NOT_ACCESSIBLE };

OpenResult tryOpen(const std::string& path, std::unique_ptr<Database>& db) {
    try {
        db = std::make_unique<Database>(path);
        if (db->quickCheck()) {
            return OpenResult::OK;
        }
        db.reset();  // closed before anyone moves the file
        return OpenResult::BAD_CONTENTS;
    } catch (const SQLite::Exception& e) {
        syslog(LOG_ERR, "database: cannot open %s: %s", path.c_str(), e.what());
        switch (e.getErrorCode() & 0xff) {  // the primary code
            case SQLITE_CORRUPT:
            case SQLITE_NOTADB:
            case SQLITE_ERROR:  // e.g. a table with our name and other columns
                return OpenResult::BAD_CONTENTS;
            default:            // cannot open, read-only, full, I/O error, busy
                return OpenResult::NOT_ACCESSIBLE;
        }
    } catch (const std::exception& e) {
        syslog(LOG_ERR, "database: cannot open %s: %s", path.c_str(), e.what());
        return OpenResult::NOT_ACCESSIBLE;
    }
}

void createParent(const std::string& path) {
    const fs::path parent = fs::path(path).parent_path();
    std::error_code ec;
    if (parent.empty() || !fs::create_directories(parent, ec)) {
        return;  // already there, or not possible: opening the database reports it
    }
    fs::permissions(parent, fs::perms::owner_all, ec);
}

// Moves the file and SQLite's two companions. A -wal left behind would be applied to the new
// database. False if the main file is still in place.
bool moveAside(const std::string& path) {
    const std::string base =
        path + ".corrupt-" + formatIsoUtc(std::chrono::system_clock::now());
    std::error_code ec;
    std::string target = base;
    // The Pi has no clock of its own before NTP: the same time can come up twice.
    for (int n = 2; fs::exists(target, ec); ++n) {
        target = base + "-" + std::to_string(n);
    }
    for (const char* suffix : {"-wal", "-shm"}) {
        if (fs::exists(path + suffix, ec)) {
            fs::rename(path + suffix, target + suffix, ec);
            if (ec) {
                return false;
            }
        }
    }
    fs::rename(path, target, ec);
    if (ec) {
        return false;
    }
    syslog(LOG_ERR, "database: corrupt; kept as %s", target.c_str());
    return true;
}

}  // namespace

Storage openStorage(const std::string& path, const PinDigits& defaultPin) {
    Storage s;
    createParent(path);

    OpenResult r = tryOpen(path, s.db);
    if (r != OpenResult::OK) {
        s.fault = true;
        if (r == OpenResult::BAD_CONTENTS && moveAside(path)) {
            r = tryOpen(path, s.db);
        }
        if (r != OpenResult::OK) {
            syslog(LOG_ERR, "database: using a temporary one in memory; events and PIN "
                            "changes are lost at the next restart");
            s.db = std::make_unique<Database>(":memory:");
        }
    }

    PinStore pins{*s.db};
    if (const std::optional<PinHash> stored = pins.load()) {
        s.pin = *stored;
    } else {
        s.pin = PinHasher::hash(defaultPin);
        pins.save(s.pin);  // a failure is logged there; the PIN in memory works anyway
    }
    if (PinHasher::verify(defaultPin, s.pin)) {
        syslog(LOG_WARNING, "the default PIN is in use: change it from the app");
    }

    s.armed = EventStore{*s.db}.lastArmEvent() == EventLogType::ARMED;
    return s;
}

}  // namespace vigil
