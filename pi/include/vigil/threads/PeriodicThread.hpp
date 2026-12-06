#pragma once
// PeriodicThread: base of the periodic threads:
// LocalInputThread (15 ms), SafetySensorsThread (100 ms) and PowerMonitorThread (1 s).
//
// Releases at t0, t0 + P, t0 + 2P, ... on CLOCK_MONOTONIC:
//  - the first tick runs at once; t0 is read after onStart(), so a slow onStart() is not
//    counted as an overrun;
//  - sleeping uses clock_nanosleep with an absolute time (TIMER_ABSTIME), so the period
//    never drifts and NTP clock steps do not move it;
//  - a tick that runs past one or more releases keeps the phase: the missed releases are
//    skipped (no burst of back-to-back ticks at high priority) and counted as overruns,
//    which the real-time measurements on the Pi report.
//
// The subclass writes only tick(now). A stop requested during the sleep ends the thread
// at the next release without one more tick.

#include <atomic>
#include <cstdint>

#include "vigil/core/Time.hpp"
#include "vigil/threads/WorkerThread.hpp"

namespace vigil {

class PeriodicThread : public WorkerThread {
public:
    // period must be > 0 and shorter than the heartbeat timeout, otherwise the thread could
    // never send its heartbeat in time (std::invalid_argument).
    PeriodicThread(WorkerConfig config, Duration period);

    Duration period() const { return period_; }

    // Releases skipped because a tick ran past them, since start(). Safe from any thread.
    std::uint64_t overruns() const { return overruns_.load(std::memory_order_relaxed); }

protected:
    // One periodic activation. `now` is read just after waking up, and is the time the
    // components receive (logic classes never read a clock).
    virtual void tick(Time now) = 0;

private:
    void step() final;
    static void sleepUntil(Time t);

    Duration period_;
    Time next_{};           // next release; used only by the thread itself
    bool phaseSet_ = false;
    std::atomic<std::uint64_t> overruns_{0};
};

}  // namespace vigil
