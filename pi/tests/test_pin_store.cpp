// L1 tests for PinStore: the single PIN row and that no public function throws when SQLite
// fails. The hashes are made by hand (no PBKDF2 needed to test storage).
#include <gtest/gtest.h>

#include <SQLiteCpp/Database.h>

#include <cstdint>
#include <optional>
#include <regex>
#include <string>

#include "vigil/core/PinHash.hpp"
#include "vigil/storage/Database.hpp"
#include "vigil/storage/PinStore.hpp"

using namespace vigil;

namespace {

PinHash sampleHash(std::uint8_t seed) {
    PinHash h;
    h.iterations = 20000;
    for (std::size_t i = 0; i < h.salt.size(); ++i) {
        h.salt[i] = static_cast<std::uint8_t>(seed + i);
    }
    for (std::size_t i = 0; i < h.key.size(); ++i) {
        h.key[i] = static_cast<std::uint8_t>(seed * 3 + i);
    }
    return h;
}

void expectSameHash(const PinHash& a, const PinHash& b) {
    EXPECT_EQ(a.iterations, b.iterations);
    EXPECT_EQ(a.salt, b.salt);
    EXPECT_EQ(a.key, b.key);
}

class PinStoreTest : public ::testing::Test {
protected:
    Database db{":memory:"};
    PinStore store{db};
};

}  // namespace

TEST_F(PinStoreTest, LoadIsEmptyWithoutARow) {
    EXPECT_EQ(store.load(), std::nullopt);
}

TEST_F(PinStoreTest, SaveThenLoadGivesTheSameHash) {
    const PinHash saved = sampleHash(1);
    ASSERT_TRUE(store.save(saved));

    const std::optional<PinHash> loaded = store.load();
    ASSERT_TRUE(loaded.has_value());
    expectSameHash(*loaded, saved);

    const std::string updated =
        db.connection().execAndGet("SELECT updated_at FROM PIN_CONFIG").getString();
    EXPECT_TRUE(std::regex_match(updated, std::regex(R"(^\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2}Z$)")))
        << updated;
}

TEST_F(PinStoreTest, ASecondSaveReplacesTheFirst) {
    ASSERT_TRUE(store.save(sampleHash(1)));
    ASSERT_TRUE(store.save(sampleHash(7)));

    EXPECT_EQ(db.connection().execAndGet("SELECT COUNT(*) FROM PIN_CONFIG").getInt(), 1);
    const std::optional<PinHash> loaded = store.load();
    ASSERT_TRUE(loaded.has_value());
    expectSameHash(*loaded, sampleHash(7));
}

TEST_F(PinStoreTest, AMalformedRowLoadsAsEmpty) {
    db.connection().exec("INSERT INTO PIN_CONFIG (id, pin_hash, updated_at) "
                         "VALUES (1, 'not a hash', '2026-12-15T10:00:00Z')");
    std::optional<PinHash> loaded = sampleHash(1);
    EXPECT_NO_THROW(loaded = store.load());
    EXPECT_EQ(loaded, std::nullopt);
}

TEST_F(PinStoreTest, SaveFailsWithoutThrowingWhenWritesAreRefused) {
    db.connection().exec("PRAGMA query_only = ON");
    bool ok = true;
    EXPECT_NO_THROW(ok = store.save(sampleHash(1)));
    EXPECT_FALSE(ok);
}

TEST_F(PinStoreTest, LoadFailsWithoutThrowingWhenTheTableIsMissing) {
    db.connection().exec("DROP TABLE PIN_CONFIG");
    std::optional<PinHash> loaded = sampleHash(1);
    EXPECT_NO_THROW(loaded = store.load());
    EXPECT_EQ(loaded, std::nullopt);
}
