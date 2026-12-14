#include "vigil/threads/SafetySensorsThread.hpp"

#include <utility>

#include "vigil/threads/WorkerThread.hpp"

namespace vigil {

SafetySensorsThread::SafetySensorsThread(DebouncedInput& ir1, DebouncedInput& ir2, DebouncedInput& mq2, BlockingQueue<Event>& events)
    : PeriodicThread(WorkerConfig{kName, SchedPolicy::FIFO, kPriority, kHeartbeatTimeout},kPeriod),
      ir1_(ir1),
      ir2_(ir2),
      mq2_(mq2),
      events_(events) {}

void SafetySensorsThread::tick(Time now) {
    sampleIr(ir1_, EventSource::IR1, now);
    sampleIr(ir2_, EventSource::IR2, now);
    sampleMq2(now);
    flush();
}

void SafetySensorsThread::sampleIr(DebouncedInput& input, EventSource source, Time now) {
    if (input.sample(now) == InputEdge::ACTIVATED) {
        enqueue(Event{EventType::EVT_MOTION_DETECTED, source, now});
    }
}

void SafetySensorsThread::sampleMq2(Time now) {
    switch (mq2_.sample(now)) {
    case InputEdge::ACTIVATED:
        enqueue(Event{EventType::EVT_SMOKE_DETECTED, EventSource::MQ2, now});
        break;
    case InputEdge::DEACTIVATED:
        enqueue(Event{EventType::EVT_SMOKE_CLEARED, EventSource::MQ2, now});
        break;
    case InputEdge::NONE:
        break;
    }
}

void SafetySensorsThread::enqueue(const Event& ev) {
    if (pendingCount_ == kPendingCapacity) {
        // The controller has taken nothing for two ticks: it is stuck, and the watchdog
        // will reset the Pi. Keep the older events, which are first in line.
        dropped_.fetch_add(1, std::memory_order_relaxed);
        return;
    }
    pending_[pendingCount_] = ev;
    ++pendingCount_;
}

void SafetySensorsThread::flush() {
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