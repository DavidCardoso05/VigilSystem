// L1 tests for PeriodicThread: first tick, period, overruns with phase kept, stop latency.
//
// Timing checks use wide tolerances so they pass on a loaded laptop (and under
// ThreadSanitizer); the precise real-time figures are measured on the Pi.
#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <cstddef>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <vector>

#include "vigil/threads/PeriodicThread.hpp"

using namespace vigil;
using namespace std::chrono_literals;

namespace {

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

long ms(Clock::duration d) {
    return static_cast<long>(std::chrono::duration_cast<std::chrono::milliseconds>(d).count());
}

// Records the time of every tick. Tick number `slowAt` (0-based) takes `slowFor`.
class Ticker final : public PeriodicThread {
public:
    explicit Ticker(Duration period, int slowAt = -1, Duration slowFor = 0ms)
        : PeriodicThread(WorkerConfig{"ticker", SchedPolicy::OTHER, 0, 1000ms}, period),
          slowAt_(slowAt), slowFor_(slowFor) {}
    ~Ticker() override { stop(); }

    std::size_t count() const {
        std::lock_guard<std::mutex> lock(m_);
        return ticks_.size();
    }
    std::vector<Time> ticks() const {
        std::lock_guard<std::mutex> lock(m_);
        return ticks_;
    }

protected:
    void tick(Time now) override {
        int n = 0;
        {
            std::lock_guard<std::mutex> lock(m_);
            n = static_cast<int>(ticks_.size());
            ticks_.push_back(now);
        }
        if (n == slowAt_) {
            std::this_thread::sleep_for(slowFor_);
        }
    }

private:
    mutable std::mutex m_;
    std::vector<Time> ticks_;
    int slowAt_;
    Duration slowFor_;
};

}  // namespace

TEST(PeriodicThread, FirstTickIsImmediate) {
    Ticker t{200ms};
    const Time before = Clock::now();
    t.start();
    ASSERT_TRUE(eventually([&] { return t.count() >= 1; }));
    EXPECT_LT(ms(t.ticks()[0] - before), 100);  // well before one period
}

TEST(PeriodicThread, TicksAtThePeriod) {
    Ticker t{10ms};
    t.start();
    std::this_thread::sleep_for(300ms);
    t.stop();
    const std::size_t n = t.count();
    EXPECT_GE(n, 15u);  // about 31 expected (one at once + one every 10 ms)
    EXPECT_LE(n, 32u);  // never more: missed releases are skipped, not caught up
    EXPECT_FALSE(t.failed());
}

TEST(PeriodicThread, SlowTickCountsOverrunsAndKeepsThePhase) {
    // Releases every 20 ms; tick 1 (at 20 ms) takes 70 ms and ends at about 90 ms, so the
    // releases at 40, 60 and 80 ms are skipped and the next tick runs at 100 ms.
    Ticker t{20ms, 1, 70ms};
    t.start();
    ASSERT_TRUE(eventually([&] { return t.count() >= 3; }));
    t.stop();

    EXPECT_GE(t.overruns(), 3u);
    EXPECT_LE(t.overruns(), 5u);  // a loaded laptop may add a late wake-up

    const std::vector<Time> ticks = t.ticks();
    const long offset = ms(ticks[2] - ticks[0]) % 20;  // phase relative to t0
    EXPECT_LE(offset, 8);  // aligned on the 20 ms grid, apart from the wake-up latency
}

TEST(PeriodicThread, StopDuringSleepEndsWithoutAnotherTick) {
    Ticker t{200ms};
    t.start();
    ASSERT_TRUE(eventually([&] { return t.count() >= 1; }));
    const Time before = Clock::now();
    t.stop();
    EXPECT_LT(ms(Clock::now() - before), 300);  // at most about one period
    EXPECT_EQ(t.count(), 1u);
    EXPECT_FALSE(t.failed());
}

TEST(PeriodicThread, InvalidPeriodThrows) {
    EXPECT_THROW(Ticker{0ms}, std::invalid_argument);
    EXPECT_THROW(Ticker{1000ms}, std::invalid_argument);  // equal to the heartbeat timeout
    EXPECT_THROW(Ticker{1500ms}, std::invalid_argument);
}
