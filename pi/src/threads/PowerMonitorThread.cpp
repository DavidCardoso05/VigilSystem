#include "vigil/threads/PowerMonitorThread.hpp"

#include <cmath>
#include <optional>
#include <utility>

#include "vigil/threads/WorkerThread.hpp"

namespace vigil {

PowerMonitorThread::PowerMonitorThread(IPowerSensor& sensor, PowerSupplyMonitor& monitor,
                                       BlockingQueue<Event>& events)
    : PeriodicThread(WorkerConfig{kName, SchedPolicy::FIFO, kPriority, kHeartbeatTimeout},
                     kPeriod),
      sensor_(sensor),
      monitor_(monitor),
      events_(events) {}

void PowerMonitorThread::tick(Time now) {
    // An unreadable sample is skipped: it says nothing about the supply.
    const std::optional<PowerSample> reading = sensor_.read();
    if (reading) {
        const std::optional<PowerEvent> fact = monitor_.sample(*reading);
        if (fact) {
            enqueue(toEvent(*fact, now));
        }
    }
    // Every tick, also without a new fact: an event refused before is sent again.
    flush();
}

Event PowerMonitorThread::toEvent(const PowerEvent& fact, Time now) {
    EventType type = EventType::EVT_MAINS_RESTORED;
    switch (fact.fact) {
    case PowerFact::MAINS_LOST:
        type = EventType::EVT_MAINS_LOST;
        break;
    case PowerFact::MAINS_RESTORED:
        type = EventType::EVT_MAINS_RESTORED;
        break;
    case PowerFact::LOW_BATTERY:
        type = EventType::EVT_LOW_BATTERY;
        break;
    case PowerFact::CRITICAL_BATTERY:
        type = EventType::EVT_CRITICAL_BATTERY;
        break;
    }
    Event ev{type, EventSource::NONE, now};
    // The pack is about 6-8.4 V; the clamp only guards against a nonsense reading.
    const double mv = std::round(fact.volts * 1000.0);
    ev.millivolts = mv <= 0.0 ? 0 : (mv >= 65535.0 ? 65535 : static_cast<std::uint16_t>(mv));
    ev.initial = fact.initial;
    return ev;
}

void PowerMonitorThread::enqueue(const Event& ev) {
    if (pendingCount_ == kPendingCapacity) {
        // The controller has taken nothing for four ticks: it is stuck, and the watchdog
        // will reset the Pi. Keep the older events, which are first in line.
        dropped_.fetch_add(1, std::memory_order_relaxed);
        return;
    }
    pending_[pendingCount_] = ev;
    ++pendingCount_;
}

void PowerMonitorThread::flush() {
    // Push oldest first and stop at the first refusal, so the order is never changed.
    std::size_t sent = 0;
    while (sent < pendingCount_ && events_.tryPush(pending_[sent])) {
        ++sent;
    }
    if (sent == 0) {
        return;
    }
    for (std::size_t i = sent; i < pendingCount_; ++i) {
        pending_[i - sent] = std::move(pending_[i]);
    }
    pendingCount_ -= sent;
}

}  // namespace vigil