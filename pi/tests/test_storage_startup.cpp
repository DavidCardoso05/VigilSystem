// L1 tests for openStorage(): every start-up case gives a usable database and PIN, and no good
// data is ever moved or overwritten. Real files, in a directory of their own per test.
#include <gtest/gtest.h>

#include <SQLiteCpp/Database.h>
#include <unistd.h>

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "vigil/logic/PinHasher.hpp"
#include "vigil/storage/EventStore.hpp"
#include "vigil/storage/PinStore.hpp"
#include "vigil/storage/StorageStartup.hpp"

using namespace vigil;
namespace fs = std::filesystem;

namespace {

PinDigits digits(const char* d) {
    PinDigits p;
    p.assign(d, std::char_traits<char>::length(d));
    return p;
}
const PinDigits kDefault = digits("1234");
const PinDigits kOther = digits("5678");

class StorageStartup : public ::testing::Test {
protected:
    void SetUp() override {
        const auto* info = ::testing::UnitTest::GetInstance()->current_test_info();
        dir = fs::path(::testing::TempDir()) /
              ("vigil_storage_" + std::to_string(::getpid()) + "_" + info->name());
        fs::create_directories(dir);
        path = (dir / "data" / "vigil.db").string();
    }
    void TearDown() override {
        std::error_code ec;
        fs::permissions(dir, fs::perms::owner_all, ec);
        fs::remove_all(dir, ec);
    }

    void writeFile(const std::string& name, const std::string& content) {
        fs::create_directories(fs::path(name).parent_path());
        std::ofstream(name, std::ios::binary) << content;
    }
    static std::string readFile(const std::string& name) {
        std::ifstream f(name, std::ios::binary);
        return {std::istreambuf_iterator<char>(f), {}};
    }
    // Files next to the database that were moved aside (without -wal / -shm).
    std::vector<std::string> kept() const {
        std::vector<std::string> out;
        for (const auto& e : fs::directory_iterator(fs::path(path).parent_path())) {
            const std::string n = e.path().string();
            const bool companion = n.size() > 4 && (n.substr(n.size() - 4) == "-wal" ||
                                                    n.substr(n.size() - 4) == "-shm");
            if (n.find(".corrupt-") != std::string::npos && !companion) {
                out.push_back(n);
            }
        }
        return out;
    }

    fs::path dir;
    std::string path;
};

}  // namespace

TEST_F(StorageStartup, FirstBootCreatesEverythingWithoutAFault) {
    const Storage s = openStorage(path, kDefault);
    EXPECT_FALSE(s.fault);
    EXPECT_FALSE(s.armed);
    EXPECT_TRUE(PinHasher::verify(kDefault, s.pin));
    EXPECT_TRUE(fs::exists(path));
    EXPECT_EQ(fs::status(fs::path(path).parent_path()).permissions(), fs::perms::owner_all);
    ASSERT_TRUE(PinStore{*s.db}.load());  // stored, not only in memory
}

TEST_F(StorageStartup, RestoresTheArmedStateAndTheChangedPin) {
    {
        const Storage first = openStorage(path, kDefault);
        ASSERT_TRUE(PinStore{*first.db}.save(PinHasher::hash(kOther)));
        ASSERT_TRUE(EventStore{*first.db}.append(EventLogType::ARMED, EventLogDetail::LOCAL));
        ASSERT_TRUE(EventStore{*first.db}.append(EventLogType::INTRUSION_ALARM, EventLogDetail::IR1));
    }
    const Storage s = openStorage(path, kDefault);
    EXPECT_FALSE(s.fault);
    EXPECT_TRUE(s.armed);
    EXPECT_TRUE(PinHasher::verify(kOther, s.pin));
    EXPECT_FALSE(PinHasher::verify(kDefault, s.pin));
}

TEST_F(StorageStartup, DisarmedAfterArmedStartsDisarmed) {
    {
        const Storage first = openStorage(path, kDefault);
        ASSERT_TRUE(EventStore{*first.db}.append(EventLogType::ARMED, EventLogDetail::LOCAL));
        ASSERT_TRUE(EventStore{*first.db}.append(EventLogType::DISARMED, EventLogDetail::LOCAL));
    }
    EXPECT_FALSE(openStorage(path, kDefault).armed);
}

TEST_F(StorageStartup, ACorruptFileIsKeptAsideAndReplaced) {
    const std::string garbage(8192, 'x');
    writeFile(path, garbage);
    writeFile(path + "-wal", "old wal");

    const Storage s = openStorage(path, kDefault);
    EXPECT_TRUE(s.fault);
    EXPECT_FALSE(s.armed);
    EXPECT_TRUE(PinHasher::verify(kDefault, s.pin));
    ASSERT_EQ(kept().size(), 1u);
    EXPECT_EQ(readFile(kept().front()), garbage);
    EXPECT_NE(readFile(path + "-wal"), "old wal");  // never applied to the new database
    EXPECT_TRUE(EventStore{*s.db}.append(EventLogType::FAULT, EventLogDetail::DATABASE));
}

TEST_F(StorageStartup, TwoCorruptFilesAreBothKept) {
    writeFile(path, std::string(8192, 'x'));
    openStorage(path, kDefault);
    for (const char* suffix : {"", "-wal", "-shm"}) {
        fs::remove(path + suffix);
    }
    writeFile(path, std::string(8192, 'y'));  // same second: same time in the name
    EXPECT_TRUE(openStorage(path, kDefault).fault);
    EXPECT_EQ(kept().size(), 2u);
}

TEST_F(StorageStartup, DamageInsideAValidDatabaseIsFound) {
    {
        const Storage first = openStorage(path, kDefault);
        EventStore store{*first.db};
        for (int i = 0; i < 400; ++i) {
            ASSERT_TRUE(store.append(EventLogType::ARMED, EventLogDetail::LOCAL));
        }
    }
    // Overwrite pages in the middle; the header stays good, so only quick_check sees it.
    const auto size = fs::file_size(path);
    ASSERT_GT(size, 5 * 4096u);
    std::fstream f(path, std::ios::in | std::ios::out | std::ios::binary);
    f.seekp(static_cast<std::streamoff>(size - 2 * 4096));
    f << std::string(2 * 4096, '\x5a');
    f.close();

    const Storage s = openStorage(path, kDefault);
    EXPECT_TRUE(s.fault);
    EXPECT_FALSE(s.armed);
    EXPECT_EQ(kept().size(), 1u);
}

TEST_F(StorageStartup, WithoutAPlaceToWriteItUsesMemory) {
    writeFile((dir / "data").string(), "a file where the directory should be");
    const Storage s = openStorage(path, kDefault);
    EXPECT_TRUE(s.fault);
    EXPECT_TRUE(PinHasher::verify(kDefault, s.pin));
    EXPECT_TRUE(EventStore{*s.db}.append(EventLogType::ARMED, EventLogDetail::LOCAL));
}

TEST_F(StorageStartup, AGoodFileThatCannotBeOpenedIsNotMoved) {
    if (::geteuid() == 0) {
        GTEST_SKIP() << "root can open any file";
    }
    openStorage(path, kDefault);
    fs::permissions(path, fs::perms::none);
    const Storage s = openStorage(path, kDefault);
    EXPECT_TRUE(s.fault);
    EXPECT_TRUE(fs::exists(path));
    EXPECT_TRUE(kept().empty());
}

TEST_F(StorageStartup, AnInvalidStoredPinFallsBackToTheDefault) {
    {
        const Storage first = openStorage(path, kDefault);
        first.db->connection().exec("UPDATE PIN_CONFIG SET pin_hash = 'garbage'");
    }
    const Storage s = openStorage(path, kDefault);
    EXPECT_FALSE(s.fault);
    EXPECT_TRUE(PinHasher::verify(kDefault, s.pin));
    ASSERT_TRUE(PinStore{*s.db}.load());  // repaired in the database too
}
