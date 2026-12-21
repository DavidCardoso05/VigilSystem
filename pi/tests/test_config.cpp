// L1 tests for the configuration files: defaults, one bad value never affects another, MQTT is
// given up when incomplete, and no issue line contains a value.
#include <gtest/gtest.h>
#include <unistd.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "vigil/core/Config.hpp"

using namespace vigil;
using namespace std::chrono_literals;
namespace fs = std::filesystem;

namespace {

class ConfigTest : public ::testing::Test {
protected:
    void SetUp() override { fs::create_directories(dir); }
    void TearDown() override {
        std::error_code ec;
        fs::remove_all(dir, ec);
    }
    std::string file(const std::string& name, const std::string& content) {
        const std::string p = (dir / name).string();
        std::ofstream(p) << content;
        return p;
    }
    AppConfig app(const std::string& content) {
        return loadAppConfig(file("vigil.conf", content), issues);
    }
    // A complete broker.conf; `extra` lines are added at the end (a later key wins).
    std::string broker(const std::string& extra = "") {
        return file("broker.conf", "[broker]\nhost = broker.test   ; a comment\nport = 8883\n"
                                   "ca_file = " + file("ca.crt", "ca") +
                                   "\nsecret_file = " + file("pass", "s3cret-value\n") +
                                   "\nkeepalive_s = 45\n" + extra);
    }
    bool mentions(const std::string& text) const {
        for (const std::string& i : issues) {
            if (i.find(text) != std::string::npos) {
                return true;
            }
        }
        return false;
    }

    const fs::path dir = fs::path(::testing::TempDir()) /
                         ("vigil_config_" + std::to_string(::getpid()) + "_" +
                          ::testing::UnitTest::GetInstance()->current_test_info()->name());
    std::vector<std::string> issues;
};

}  // namespace

TEST_F(ConfigTest, AMissingFileGivesTheApprovedDefaults) {
    const AppConfig c = loadAppConfig((dir / "none").string(), issues);
    EXPECT_EQ(c.homeId, "home1");
    EXPECT_EQ(c.exitDelay, 60s);
    EXPECT_EQ(c.entryDelay, 30s);
    EXPECT_EQ(c.silencePeriod, 10min);
    EXPECT_EQ(c.mq2Warmup, 60s);
    EXPECT_EQ(c.databasePath, "/var/lib/vigil/vigil.db");
    EXPECT_EQ(issues.size(), 1u);
}

TEST_F(ConfigTest, ReadsEveryKey) {
    const AppConfig c = app("; comment\n[home]\nhome_id = casa-2\n[timing]\nexit_delay_s = 5\n"
                            "entry_delay_s=6   ; inline comment\nsilence_period_s = 7\n"
                            "mq2_warmup_s = 8\n[paths]\ndatabase = ./test.db\n");
    EXPECT_EQ(c.homeId, "casa-2");
    EXPECT_EQ(c.exitDelay, 5s);
    EXPECT_EQ(c.entryDelay, 6s);
    EXPECT_EQ(c.silencePeriod, 7s);
    EXPECT_EQ(c.mq2Warmup, 8s);
    EXPECT_EQ(c.databasePath, "./test.db");
    EXPECT_TRUE(issues.empty());
}

TEST_F(ConfigTest, AnInvalidTimeKeepsOnlyThatDefault) {
    for (const char* bad : {"0", "-5", "abc", "60s", "3601", "1.5", "99999999999", ""}) {
        issues.clear();
        const AppConfig c =
            app(std::string("[timing]\nexit_delay_s = ") + bad + "\nentry_delay_s = 6\n");
        EXPECT_EQ(c.exitDelay, 60s) << bad;
        EXPECT_EQ(c.entryDelay, 6s) << bad;
        EXPECT_TRUE(mentions("timing.exit_delay_s")) << bad;
    }
}

TEST_F(ConfigTest, TheLimitsThemselvesAreValid) {
    const AppConfig c = app("[timing]\nexit_delay_s = 1\nentry_delay_s = 3600\n");
    EXPECT_EQ(c.exitDelay, 1s);
    EXPECT_EQ(c.entryDelay, 3600s);
    EXPECT_TRUE(issues.empty());
}

TEST_F(ConfigTest, AWrongHomeIsNotReplacedByTheDefault) {
    EXPECT_EQ(app("[home]\nhome_id = Bad/Home\n").homeId, "Bad/Home");
}

TEST_F(ConfigTest, UnknownKeysAndBadLinesAreReportedAndTheRestIsUsed) {
    const AppConfig c = app("[timing]\nexit_dealy_s = 5\nnot a valid line\nentry_delay_s = 6\n");
    EXPECT_EQ(c.entryDelay, 6s);
    EXPECT_TRUE(mentions("unknown key timing.exit_dealy_s"));
    EXPECT_TRUE(mentions("line 3"));
}

TEST_F(ConfigTest, ReadsTheBroker) {
    const auto c = loadBrokerConfig(broker(), issues);
    ASSERT_TRUE(c);
    EXPECT_EQ(c->serverUri, "ssl://broker.test:8883");
    EXPECT_EQ(c->password, "s3cret-value");  // without the line ending
    EXPECT_EQ(c->keepAlive, 45s);
    EXPECT_TRUE(issues.empty());
}

TEST_F(ConfigTest, AMissingBrokerFileMeansNoMqtt) {
    EXPECT_FALSE(loadBrokerConfig((dir / "none").string(), issues));
    EXPECT_FALSE(issues.empty());
}

TEST_F(ConfigTest, EachMissingBrokerKeyMeansNoMqtt) {
    const std::string ca = file("ca.crt", "ca"), pass = file("pass", "x");
    const std::vector<std::pair<std::string, std::string>> lines{
        {"host", "host = h\n"}, {"ca_file", "ca_file = " + ca + "\n"},
        {"secret_file", "secret_file = " + pass + "\n"}};
    for (const auto& [missing, unused] : lines) {
        std::string text = "[broker]\n";
        for (const auto& [key, line] : lines) {
            text += key == missing ? "" : line;
        }
        issues.clear();
        EXPECT_FALSE(loadBrokerConfig(file("broker.conf", text), issues)) << missing;
        EXPECT_TRUE(mentions("broker." + missing)) << missing;
    }
}

TEST_F(ConfigTest, AWrongPortOrUnreadableFilesMeanNoMqtt) {
    EXPECT_FALSE(loadBrokerConfig(broker("port = 99999\n"), issues));
    EXPECT_FALSE(loadBrokerConfig(broker("ca_file = /nonexistent\n"), issues));
    EXPECT_FALSE(loadBrokerConfig(broker("secret_file = /nonexistent\n"), issues));
    EXPECT_FALSE(loadBrokerConfig(broker("secret_file = " + file("empty", "\n") + "\n"), issues));
}

TEST_F(ConfigTest, IssuesNeverShowAValue) {
    loadBrokerConfig(broker("port = s3cret-value\nkeepalive_s = s3cret-value\n"
                            "password = s3cret-value\n"), issues);
    app("[timing]\nexit_delay_s = s3cret-value\n");
    EXPECT_FALSE(issues.empty());
    EXPECT_FALSE(mentions("s3cret-value"));
}
