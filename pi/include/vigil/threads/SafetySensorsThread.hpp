#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>

#include "vigil/core/BlockingQueue.hpp"
#include "vigil/core/Event.hpp"
#include "vigil/core/Time.hpp"
#include "vigil/devices/DebouncedInput.hpp"
#include "vigil/threads/PeriodicThread.hpp"

namespace vigil {

class SafetySensorsThread final : public PeriodicThread {
public:
    // Approved values, held by the thread itself.
    static constexpr const char* kName = "vigil-safety";
    static constexpr int kPriority = 80;                // SCHED_FIFO
    static constexpr Duration kPeriod{100};
    static constexpr Duration kHeartbeatTimeout{1000};

    // Room for two full ticks of events (at most 3 per tick).
    static constexpr std::size_t kPendingCapacity = 6;

    // All four objects must outlive the thread.
    SafetySensorsThread(DebouncedInput& ir1, DebouncedInput& ir2, DebouncedInput& mq2,
                        BlockingQueue<Event>& events);
    ~SafetySensorsThread() override { stop(); }

    // Events dropped because the waiting buffer was full, since start(). Safe from any
    // thread.
    std::uint64_t dropped() const { return dropped_.load(std::memory_order_relaxed); }

private:
    void tick(Time now) override;

    void sampleIr(DebouncedInput& input, EventSource source, Time now);
    void sampleMq2(Time now);
    void enqueue(const Event& ev);
    void flush();

    DebouncedInput& ir1_;
    DebouncedInput& ir2_;
    DebouncedInput& mq2_;
    BlockingQueue<Event>& events_;

    // Events waiting to be pushed, oldest first. Used only by the thread itself.
    std::array<Event, kPendingCapacity> pending_{};
    std::size_t pendingCount_ = 0;
    std::atomic<std::uint64_t> dropped_{0};
};

}  // namespace vigil