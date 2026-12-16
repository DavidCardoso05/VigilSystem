#pragma once
// Database: the process's one SQLite connection (RAII), opened with the settings and the
// schema of the alarm database.
//
// SQLiteCpp is used only in storage/*.cpp; this header only declares its Database class, so
// the code that includes this header does not depend on the library and changing it touches
// the storage sources only.
//
// Not thread-safe by design: one owner at a time (main at start-up and shut-down, the
// communication thread while running). The connection is still opened with FULLMUTEX, so a
// misuse from two threads gives wrong values instead of corrupting SQLite's memory.

#include <memory>
#include <string>

namespace SQLite {
class Database;
}  // namespace SQLite

namespace vigil {

class Database {
public:
    // Opens or creates `path` (":memory:" in the tests): read-write, busy timeout 2 s, WAL,
    // synchronous=FULL, then creates the tables and the index if they do not exist.
    // Throws (a std::exception) on any failure: at start-up, main decides what to do (a new
    // database with the default PIN).
    explicit Database(const std::string& path);
    ~Database();  // defined in the .cpp, where SQLite::Database is a complete type

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    // PRAGMA quick_check. True only if SQLite reports "ok"; false on any problem or error.
    bool quickCheck() noexcept;

    // The connection itself, for EventStore and PinStore (and for the tests).
    SQLite::Database& connection() noexcept;

private:
    std::unique_ptr<SQLite::Database> db_;
};

}  // namespace vigil
