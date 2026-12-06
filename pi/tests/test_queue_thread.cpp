// L1 tests for QueueThread<T>: delivery order, bounded wait, wakeAt, clean stop on close.
//
// Timing checks use wide tolerances so they pass on a loaded laptop (and under
// ThreadSanitizer).
#include <gtest/gtest.h>

#include <chrono>
#include <cstddef>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <thread>
#include <utility>
#include <vector>

#include "vigil/core/BlockingQueue.hpp"
#include "vigil/core/Event.hpp"
#include "vigil/threads/QueueThread.hpp"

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

WorkerConfig config() {
    return WorkerConfig{"consumer", SchedPolicy::OTHER, 0, 1000ms};
}

struct Wake {
    std::optional<int> item;
    Time at;
};

// Records every wake-up. With wakeIn set, asks to be woken that long after each wait starts.
class Consumer final : public QueueThread<int> {
public:
    Consumer(BlockingQueue<int>& q, Duration maxWait, std::optional<Duration> wakeIn = {})
        : QueueThread<int>(config(), q, maxWait), wakeIn_(wakeIn) {}
    ~Consumer() override { stop(); }

    std::vector<Wake> wakes() const {
        std::lock_guard<std::mutex> lock(m_);
        return wakes_;
    }
    std::size_t wakeCount() const {
        std::lock_guard<std::mutex> lock(m_);
        return wakes_.size();
    }
    int stops() const {
        std::lock_guard<std::mutex> lock(m_);
        return stops_;
    }

protected:
    Time wakeAt(Time now) override {
        return wakeIn_ ? now + *wakeIn_ : QueueThread<int>::wakeAt(now);
    }
    void onWake(std::optional<int> item, Time now) override {
        std::lock_guard<std::mutex> lock(m_);
        wakes_.push_back(Wake{item, now});
    }
    void onStop() override {
        std::lock_guard<std::mutex> lock(m_);
        ++stops_;
    }

private:
    mutable std::mutex m_;
    std::vector<Wake> wakes_;
    int stops_ = 0;
    std::optional<Duration> wakeIn_;
};

class EventConsumer final : public QueueThread<Event> {
public:
    explicit EventConsumer(BlockingQueue<Event>& q) : QueueThread<Event>(config(), q, 500ms) {}
    ~EventConsumer() override { stop(); }

    std::optional<EventType> lastType() const {
        std::lock_guard<std::mutex> lock(m_);
        return last_;
    }

protected:
    void onWake(std::optional<Event> ev, Time) override {
        if (ev) {
            std::lock_guard<std::mutex> lock(m_);
            last_ = ev->type;
        }
    }

private:
    mutable std::mutex m_;
    std::optional<EventType> last_;
};

}  // namespace

TEST(QueueThread, DeliversItemsInOrder) {
    BlockingQueue<int> q{8};
    q.tryPush(1);
    q.tryPush(2);
    q.tryPush(3);
    Consumer c{q, 500ms};
    c.start();
    ASSERT_TRUE(eventually([&] { return c.wakeCount() >= 3; }));
    const std::vector<Wake> w = c.wakes();
    EXPECT_EQ(w[0].item, 1);
    EXPECT_EQ(w[1].item, 2);
    EXPECT_EQ(w[2].item, 3);
}

TEST(QueueThread, ItemPushedWhileWaitingWakesAtOnce) {
    BlockingQueue<int> q{8};
    Consumer c{q, 500ms};
    c.start();
    std::this_thread::sleep_for(20ms);
    const Time pushed = Clock::now();
    q.tryPush(7);
    ASSERT_TRUE(eventually([&] { return c.wakeCount() >= 1; }));
    const Wake w = c.wakes()[0];
    EXPECT_EQ(w.item, 7);
    EXPECT_LT(ms(w.at - pushed), 100);  // long before maxWait
}

TEST(QueueThread, TimeoutWakesWithNothingAfterMaxWait) {
    BlockingQueue<int> q{8};
    Consumer c{q, 50ms};
    const Time before = Clock::now();
    c.start();
    ASSERT_TRUE(eventually([&] { return c.wakeCount() >= 1; }));
    const Wake w = c.wakes()[0];
    EXPECT_FALSE(w.item.has_value());
    EXPECT_GE(ms(w.at - before), 45);
    EXPECT_LT(ms(w.at - before), 250);
}

TEST(QueueThread, EarlierWakeAtIsHonoured) {
    BlockingQueue<int> q{8};
    Consumer c{q, 500ms, 30ms};
    const Time before = Clock::now();
    c.start();
    ASSERT_TRUE(eventually([&] { return c.wakeCount() >= 1; }));
    const Wake w = c.wakes()[0];
    EXPECT_FALSE(w.item.has_value());
    EXPECT_LT(ms(w.at - before), 250);  // woke at wakeAt, not at maxWait
}

TEST(QueueThread, LaterWakeAtIsCappedByMaxWait) {
    BlockingQueue<int> q{8};
    Consumer c{q, 50ms, 5000ms};
    const Time before = Clock::now();
    c.start();
    ASSERT_TRUE(eventually([&] { return c.wakeCount() >= 1; }));
    EXPECT_LT(ms(c.wakes()[0].at - before), 250);  // the heartbeat is never late
}

TEST(QueueThread, CloseDeliversEveryQueuedItemThenStops) {
    BlockingQueue<int> q{8};
    for (int i = 1; i <= 5; ++i) {
        q.tryPush(i);
    }
    q.close();
    Consumer c{q, 500ms};
    c.start();
    ASSERT_TRUE(eventually([&] { return c.stops() == 1; }));  // ended by itself
    const std::vector<Wake> w = c.wakes();
    ASSERT_EQ(w.size(), 5u);  // no timeout wake-up, nothing lost
    for (int i = 0; i < 5; ++i) {
        EXPECT_EQ(w[static_cast<std::size_t>(i)].item, i + 1);
    }
    EXPECT_FALSE(c.failed());
}

TEST(QueueThread, CloseWhileWaitingStopsAtOnce) {
    BlockingQueue<int> q{8};
    Consumer c{q, 500ms};
    c.start();
    std::this_thread::sleep_for(20ms);
    const Time before = Clock::now();
    q.close();
    ASSERT_TRUE(eventually([&] { return c.stops() == 1; }));
    EXPECT_LT(ms(Clock::now() - before), 200);  // close() wakes the waiter
    EXPECT_EQ(c.wakeCount(), 0u);
}

TEST(QueueThread, RequestStopWhileWaitingEndsWithinMaxWait) {
    BlockingQueue<int> q{8};
    Consumer c{q, 200ms};
    c.start();
    std::this_thread::sleep_for(10ms);
    const Time before = Clock::now();
    c.stop();
    EXPECT_LT(ms(Clock::now() - before), 400);
    EXPECT_EQ(c.wakeCount(), 0u);  // the timeout after the stop request is not delivered
    EXPECT_EQ(c.stops(), 1);
}

TEST(QueueThread, WorksWithEvents) {
    BlockingQueue<Event> q{4};
    EventConsumer c{q};
    c.start();
    q.tryPush(Event{EventType::EVT_MOTION_DETECTED, EventSource::IR1, Clock::now()});
    EXPECT_TRUE(eventually([&] { return c.lastType() == EventType::EVT_MOTION_DETECTED; }));
}

TEST(QueueThread, InvalidMaxWaitThrows) {
    BlockingQueue<int> q{8};
    EXPECT_THROW(Consumer(q, 0ms), std::invalid_argument);
    EXPECT_THROW(Consumer(q, 1000ms), std::invalid_argument);  // equal to the heartbeat timeout
}
