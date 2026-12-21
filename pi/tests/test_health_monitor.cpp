// L1 tests for HealthMonitor with real threads; only the time given to check() is invented.
#include <gtest/gtest.h>

#include <chrono>
#include <stdexcept>
#include <thread>

#include "vigil/core/HealthMonitor.hpp"
#include "vigil/threads/PeriodicThread.hpp"

using namespace vigil;
using namespace std::chrono_literals;

namespace {

class TestThread final : public PeriodicThread {
public:
    TestThread(const char* name, Duration timeout, bool fails = false)
        : PeriodicThread(WorkerConfig{name, SchedPolicy::OTHER, 0, timeout}, Duration{5}),
          fails_(fails) {}
    ~TestThread() override { stop(); }

private:
    void tick(Time) override {
        if (fails_) {
            throw std::runtime_error("test failure");
        }
    }
    bool fails_;
};

bool waitFailed(const TestThread& t) {
    for (int i = 0; i < 2000 && !t.failed(); ++i) {
        std::this_thread::sleep_for(1ms);
    }
    return t.failed();
}

}  // namespace

TEST(HealthMonitor, HealthyThreadsGiveNoProblem) {
    TestThread a{"a", 5000ms}, b{"b", 5000ms};
    HealthMonitor m;
    a.start();
    b.start();
    m.watch(a);
    m.watch(b);
    EXPECT_FALSE(m.check(Clock::now()));
}

TEST(HealthMonitor, ALateThreadIsNamedAndEachUsesItsOwnTimeout) {
    TestThread slow{"slow", 60000ms}, fast{"fast", 1000ms};
    HealthMonitor m;
    slow.start();
    fast.start();
    m.watch(slow);
    m.watch(fast);
    const auto p = m.check(Clock::now() + 5000ms);  // too late for one of them only
    ASSERT_TRUE(p);
    EXPECT_EQ(p->thread, "fast");
    EXPECT_FALSE(p->failed);
}

TEST(HealthMonitor, ALateThreadThatComesBackIsHealthyAgain) {
    TestThread t{"t", 1000ms};
    HealthMonitor m;
    t.start();
    m.watch(t);
    EXPECT_TRUE(m.check(Clock::now() + 5000ms));
    EXPECT_FALSE(m.check(Clock::now()));
}

TEST(HealthMonitor, AFailedThreadIsReportedAtOnceAndBeforeALateOne) {
    TestThread late{"late", 1000ms}, bad{"bad", 60000ms, true};
    HealthMonitor m;
    late.start();
    bad.start();
    m.watch(late);
    m.watch(bad);
    ASSERT_TRUE(waitFailed(bad));
    const auto now = m.check(Clock::now());  // its heartbeat is still recent
    ASSERT_TRUE(now);
    EXPECT_EQ(now->thread, "bad");
    EXPECT_TRUE(now->failed);
    EXPECT_EQ(m.check(Clock::now() + 5000ms)->thread, "bad");
}
