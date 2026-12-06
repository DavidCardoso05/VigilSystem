#include "vigil/threads/PeriodicThread.hpp"

#include <time.h>

#include <cerrno>
#include <stdexcept>
#include <system_error>
#include <utility>

#include "vigil/core/PosixTime.hpp"

namespace vigil {

PeriodicThread::PeriodicThread(WorkerConfig config, Duration period)
    : WorkerThread(std::move(config)), period_(period) {
    if (period_ <= Duration{0} || period_ >= heartbeatTimeout()) {
        throw std::invalid_argument("PeriodicThread: period must be > 0 and < heartbeatTimeout");
    }
}

void PeriodicThread::step() {
    if (!phaseSet_) {
        next_ = Clock::now();  // t0: the first tick runs at once
        phaseSet_ = true;
    } else {
        const Clock::duration p = period_;
        Time candidate = next_ + p;
        const Time now = Clock::now();
        if (candidate < now) {
            // The last tick ran past `candidate` (and maybe later releases): skip to the
            // first release not yet passed, keeping the phase of t0.
            const auto late = (now - candidate).count();
            const auto missed = (late + p.count() - 1) / p.count();  // ceil(late / p)
            candidate += missed * p;
            overruns_.fetch_add(static_cast<std::uint64_t>(missed), std::memory_order_relaxed);
        }
        next_ = candidate;
        sleepUntil(next_);
        if (stopRequested()) {
            return;  // stop requested while asleep: end without one more tick
        }
    }
    tick(Clock::now());
}

void PeriodicThread::sleepUntil(Time t) {
    const timespec ts = toTimespec(t);
    int rc = 0;
    // clock_nanosleep returns the error code (it does not set errno). After a signal
    // (EINTR) the same absolute time is simply requested again.
    do {
        rc = clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &ts, nullptr);
    } while (rc == EINTR);
    if (rc != 0) {
        throw std::system_error(rc, std::generic_category(), "PeriodicThread: clock_nanosleep");
    }
}

}  // namespace vigil
