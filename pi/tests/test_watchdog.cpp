// L1 tests for Watchdog, with an ordinary file in place of the device: what is written is what
// the driver would receive. The real reset is AT-18, on the Pi.
#include <gtest/gtest.h>
#include <unistd.h>

#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

#include "vigil/core/Watchdog.hpp"

using vigil::Watchdog;

namespace {

class WatchdogTest : public ::testing::Test {
protected:
    void SetUp() override { std::ofstream{path}; }
    void TearDown() override { std::remove(path.c_str()); }
    std::string written() const {
        std::ifstream f(path);
        return {std::istreambuf_iterator<char>(f), {}};
    }
    const std::string path =
        ::testing::TempDir() + "vigil_watchdog_" + std::to_string(::getpid()) + "_" +
        ::testing::UnitTest::GetInstance()->current_test_info()->name();
};

}  // namespace

TEST_F(WatchdogTest, FeedsAndDisablesWithTheMagicCharacter) {
    Watchdog w{path};
    ASSERT_TRUE(w.active());
    w.feed();
    w.feed();
    w.disable();
    EXPECT_FALSE(w.active());
    w.feed();  // nothing after disable()
    EXPECT_EQ(written(), "kkV");
}

TEST_F(WatchdogTest, DestructionWithoutDisableLeavesItArmed) {
    { Watchdog w{path}; w.feed(); }
    EXPECT_EQ(written(), "k");  // no 'V': the Pi would reset
}

TEST_F(WatchdogTest, WithoutADeviceItDoesNothing) {
    for (const std::string& p : {std::string{}, std::string{"/nonexistent/watchdog"}}) {
        Watchdog w{p};
        EXPECT_FALSE(w.active());
        w.feed();
        w.disable();
    }
}
