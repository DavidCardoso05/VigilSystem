#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>

#include "vigil/core/BlockingQueue.hpp"
#include "vigil/core/Event.hpp"
#include "vigil/core/Time.hpp"
#include "vigil/devices/PowerSupplyMonitor.hpp"
#include "vigil/hw/IPowerSensor.hpp"
#include "vigil/threads/PeriodicThread.hpp"

namespace vigil {

class PowerMonitorThread final : public PeriodicThread {
public:
    // Approved values, held by the thread itself.
    static constexpr const char* kName = "vigil-power";
    static constexpr int kPriority = 50;                // SCHED_FIFO
    static constexpr Duration kPeriod{1000};
    static constexpr Duration kHeartbeatTimeout{3000};

    // At most one fact per tick: four ticks of a stuck controller.
    static constexpr std::size_t kPendingCapacity = 4;

    // All three objects must outlive the thread.
    PowerMonitorThread(IPowerSensor& sensor, PowerSupplyMonitor& monitor,
                       BlockingQueue<Event>& events);
    ~PowerMonitorThread() override { stop(); }

    // Events dropped because the waiting buffer was full, since start(). Safe from any
    // thread.
    std::uint64_t dropped() const { return dropped_.load(std::memory_order_relaxed); }

private:
    void tick(Time now) override;

    static Event toEvent(const PowerEvent& fact, Time now);
    void enqueue(const Event& ev);
    void flush();

    IPowerSensor& sensor_;
    PowerSupplyMonitor& monitor_;
    BlockingQueue<Event>& events_;

    // Events waiting to be pushed, oldest first. Used only by the thread itself.
    std::array<Event, kPendingCapacity> pending_{};
    std::size_t pendingCount_ = 0;
    std::atomic<std::uint64_t> dropped_{0};
};

}  // namespace vigil