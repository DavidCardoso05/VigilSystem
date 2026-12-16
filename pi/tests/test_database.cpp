// L1 tests for Database: schema, settings, start-up checks. Most tests use ":memory:"; a
// temporary file is used only where a real file matters (WAL, reopening, a bad file).
#include <gtest/gtest.h>

#include <SQLiteCpp/Database.h>
#include <unistd.h>

#include <cstdio>
#include <fstream>
#include <string>

#include "vigil/storage/Database.hpp"

using namespace vigil;

namespace {

// A database file in the test temporary directory, removed (with its WAL files) at the end.
class TempDbFile {
public:
    explicit TempDbFile(const std::string& name)
        : path_(::testing::TempDir() + "vigil_" + name + "_" + std::to_string(::getpid()) +
                ".db") {
        removeAll();
    }
    ~TempDbFile() { removeAll(); }
    const std::string& path() const { return path_; }

private:
    void removeAll() const {
        std::remove(path_.c_str());
        std::remove((path_ + "-wal").c_str());
        std::remove((path_ + "-shm").c_str());
    }
    std::string path_;
};

}  // namespace

TEST(Database, CreatesTheTablesAndTheIndex) {
    Database db(":memory:");
    SQLite::Database& c = db.connection();
    EXPECT_TRUE(c.tableExists("EVENT_LOG"));
    EXPECT_TRUE(c.tableExists("PIN_CONFIG"));
    EXPECT_EQ(c.execAndGet("SELECT COUNT(*) FROM sqlite_master "
                           "WHERE type = 'index' AND name = 'idx_event_status'")
                  .getInt(),
              1);
}

TEST(Database, ReopeningAFileKeepsItsData) {
    TempDbFile file("reopen");
    {
        Database db(file.path());
        db.connection().exec("INSERT INTO EVENT_LOG (event_type, timestamp, status) "
                             "VALUES ('ARMED', '2026-12-15T10:00:00Z', 'PENDING')");
    }
    Database again(file.path());  // CREATE ... IF NOT EXISTS must not touch the old rows
    EXPECT_EQ(again.connection().execAndGet("SELECT COUNT(*) FROM EVENT_LOG").getInt(), 1);
}

TEST(Database, AFileUsesWal) {
    TempDbFile file("wal");
    Database db(file.path());
    EXPECT_EQ(db.connection().execAndGet("PRAGMA journal_mode").getString(), "wal");
}

TEST(Database, AnImpossiblePathThrows) {
    EXPECT_ANY_THROW(Database("/nonexistent-vigil-dir/vigil.db"));
}

TEST(Database, QuickCheckIsTrueForAHealthyDatabase) {
    Database db(":memory:");
    EXPECT_TRUE(db.quickCheck());
}

TEST(Database, AFileThatIsNotADatabaseThrows) {
    TempDbFile file("garbage");
    {
        std::ofstream out(file.path(), std::ios::binary);
        out << std::string(200, 'x');  // longer than the 100-byte SQLite header
    }
    // The first statement (PRAGMA journal_mode) fails with "file is not a database", so
    // start-up sees it as a corrupt database.
    EXPECT_ANY_THROW(Database{file.path()});
}
