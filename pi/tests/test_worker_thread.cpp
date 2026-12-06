// L1 tests for WorkerThread: life cycle, heartbeat, error policy, stop and configuration.
//
// The tests run as a normal user on the laptop, so SCHED_FIFO is refused and every thread
// runs as SCHED_OTHER (the EPERM fallback). Not testable here: real SCHED_FIFO scheduling,
// which is checked on the Pi (L3).
// Probe derives from WorkerThread directly to test the base on its own; concrete threads
// derive from PeriodicThread or QueueThread<T>.
#include <gtest/gtest.h>

#include <sys/resource.h>
#include <unistd.h>

#include <atomic>
#include <chrono>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>

#include "vigil/threads/WorkerThread.hpp"

using namespace vigil;
using namespace std::chrono_literals;

namespace {

WorkerConfig config(SchedPolicy policy = SchedPolicy::OTHER, int priority = 0) {
    return WorkerConfig{"test", policy, priority, 1000ms};
}

// Polls until pred() is true or the timeout passes; returns pred().
template <typename Pred>
bool eventually(Pred pred, Duration timeout = 2000ms) {
    const Time end = Clock::now() + timeout;
    while (Clock::now() < end) {
        if (pred()) {
            return true;
        }
        std::this_thread::sleep_for(1ms);
    }
    return pred();
}

enum class Fault { NONE, IN_START, IN_STEP, NON_STD_IN_STEP, IN_STOP, JOIN_SELF };

class Probe final : public WorkerThread {
public:
    explicit Probe(WorkerConfig c = config(), Fault fault = Fault::NONE)
        : WorkerThread(std::move(c)), fault_(fault) {}
    ~Probe() override { stop(); }

    std::atomic<int> starts{0};
    std::atomic<int> steps{0};
    std::atomic<int> stops{0};

protected:
    void onStart() override {
        ++starts;
        if (fault_ == Fault::IN_START) {
            throw std::runtime_error("fault in onStart");
        }
    }
    void step() override {
        const int n = ++steps;
        if (fault_ == Fault::IN_STEP && n == 3) {
            throw std::runtime_error("fault in step");
        }
        if (fault_ == Fault::NON_STD_IN_STEP && n == 3) {
            throw 42;
        }
        if (fault_ == Fault::JOIN_SELF) {
            join();
        }
        std::this_thread::sleep_for(1ms);  // a real step waits; keeps the loop from spinning
    }
    void onStop() override {
        ++stops;
        if (fault_ == Fault::IN_STOP) {
            throw std::runtime_error("fault in onStop");
        }
    }

private:
    Fault fault_;
};

// Breaks the rule on purpose: no stop() in its destructor.
class Leaky final : public WorkerThread {
public:
    Leaky() : WorkerThread(config()) {}

protected:
    void step() override { std::this_thread::sleep_for(1ms); }
};

}  // namespace

// ---- life cycle ---------------------------------------------------------------------

TEST(WorkerThread, RunsOnStartStepsAndOnStop) {
    Probe p;
    p.start();
    ASSERT_TRUE(eventually([&] { return p.steps >= 5; }));
    p.stop();
    EXPECT_EQ(p.starts, 1);
    EXPECT_EQ(p.stops, 1);
    EXPECT_FALSE(p.failed());
}

TEST(WorkerThread, StopIsIdempotentAndSafeWithoutStart) {
    Probe neverStarted;
    neverStarted.stop();
    neverStarted.stop();

    Probe p;
    p.start();
    p.stop();
    p.stop();
    EXPECT_EQ(p.stops, 1);
    EXPECT_FALSE(p.failed());
}

TEST(WorkerThread, StartTwiceThrows) {
    Probe p;
    p.start();
    EXPECT_THROW(p.start(), std::logic_error);
}

TEST(WorkerThread, NoStepAfterStopReturns) {
    Probe p;
    p.start();
    ASSERT_TRUE(eventually([&] { return p.steps >= 1; }));
    p.stop();
    const int steps = p.steps;
    std::this_thread::sleep_for(20ms);
    EXPECT_EQ(p.steps, steps);
}

// ---- heartbeat ----------------------------------------------------------------------

TEST(WorkerThread, HeartbeatIsSetByStartAndAdvances) {
    Probe p;
    const Time before = Clock::now();
    p.start();
    const Time first = p.lastHeartbeat();
    EXPECT_GE(first, before);
    EXPECT_TRUE(eventually([&] { return p.lastHeartbeat() > first; }));
}

// ---- error policy: log, mark failed, end the thread ---------------------------------

TEST(WorkerThread, ExceptionInStepFailsAndStopsTheHeartbeat) {
    Probe p{config(), Fault::IN_STEP};
    p.start();
    ASSERT_TRUE(eventually([&] { return p.failed(); }));
    const Time last = p.lastHeartbeat();
    std::this_thread::sleep_for(20ms);
    EXPECT_EQ(p.lastHeartbeat(), last);  // no more heartbeats: the watchdog will reset
    EXPECT_EQ(p.steps, 3);               // the thread ended at the failing step
    EXPECT_EQ(p.stops, 0);               // no cleanup after a failure
}

TEST(WorkerThread, ExceptionInOnStartFailsBeforeAnyStep) {
    Probe p{config(), Fault::IN_START};
    p.start();
    ASSERT_TRUE(eventually([&] { return p.failed(); }));
    p.join();
    EXPECT_EQ(p.steps, 0);
    EXPECT_EQ(p.stops, 0);
}

TEST(WorkerThread, NonStandardExceptionAlsoFails) {
    Probe p{config(), Fault::NON_STD_IN_STEP};
    p.start();
    EXPECT_TRUE(eventually([&] { return p.failed(); }));
}

TEST(WorkerThread, ExceptionInOnStopFails) {
    Probe p{config(), Fault::IN_STOP};
    p.start();
    ASSERT_TRUE(eventually([&] { return p.steps >= 1; }));
    p.stop();
    EXPECT_EQ(p.stops, 1);
    EXPECT_TRUE(p.failed());
}

TEST(WorkerThread, JoinFromItsOwnThreadFails) {
    Probe p{config(), Fault::JOIN_SELF};
    p.start();
    EXPECT_TRUE(eventually([&] { return p.failed(); }));
}

// ---- scheduling ---------------------------------------------------------------------

TEST(WorkerThread, OtherPolicyIsNotRealtime) {
    Probe p;
    p.start();
    EXPECT_FALSE(p.realtime());
}

TEST(WorkerThread, FifoWithoutPrivilegeFallsBackToOther) {
    rlimit rl{};
    getrlimit(RLIMIT_RTPRIO, &rl);
    if (geteuid() == 0 || rl.rlim_cur >= 80) {
        GTEST_SKIP() << "this user may use SCHED_FIFO 80: the fallback cannot be tested";
    }
    Probe p{config(SchedPolicy::FIFO, 80)};
    p.start();
    ASSERT_TRUE(eventually([&] { return p.steps >= 1; }));  // it runs anyway: never refuse to start
    EXPECT_FALSE(p.realtime());
    EXPECT_FALSE(p.failed());
}

// ---- configuration ------------------------------------------------------------------

TEST(WorkerThread, InvalidConfigurationThrows) {
    EXPECT_THROW(Probe(WorkerConfig{"", SchedPolicy::OTHER, 0, 1000ms}), std::invalid_argument);
    EXPECT_THROW(Probe(WorkerConfig{std::string(16, 'x'), SchedPolicy::OTHER, 0, 1000ms}),
                 std::invalid_argument);
    EXPECT_THROW(Probe(WorkerConfig{"t", SchedPolicy::OTHER, 5, 1000ms}), std::invalid_argument);
    EXPECT_THROW(Probe(WorkerConfig{"t", SchedPolicy::FIFO, 0, 1000ms}), std::invalid_argument);
    EXPECT_THROW(Probe(WorkerConfig{"t", SchedPolicy::FIFO, 100, 1000ms}), std::invalid_argument);
    EXPECT_THROW(Probe(WorkerConfig{"t", SchedPolicy::OTHER, 0, 0ms}), std::invalid_argument);
}

TEST(WorkerThread, ValidLimitsAreAccepted) {
    EXPECT_NO_THROW(Probe(WorkerConfig{std::string(15, 'x'), SchedPolicy::OTHER, 0, 1000ms}));
    EXPECT_NO_THROW(Probe(WorkerConfig{"t", SchedPolicy::FIFO, 1, 1000ms}));
    EXPECT_NO_THROW(Probe(WorkerConfig{"t", SchedPolicy::FIFO, 99, 1000ms}));
}

// ---- destruction --------------------------------------------------------------------

TEST(WorkerThreadDeathTest, DestroyedWhileRunningAborts) {
    GTEST_FLAG_SET(death_test_style, "threadsafe");  // the child re-runs only this test
    EXPECT_DEATH(
        {
            Leaky leaky;
            leaky.start();
        },
        "");
}
