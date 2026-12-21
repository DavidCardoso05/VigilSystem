#pragma once
// HealthMonitor: are all the threads alive? main asks once per second and feeds the watchdog
// only when the answer is yes (Master Context §E.7, DEC-004).
//
// A thread is unhealthy when it failed (WorkerThread::failed(), permanent) or when its last
// heartbeat is older than its own timeout. A late thread that comes back is healthy again: if
// that happens before the watchdog expires, there is no reset.
//
// No clock and no logging: the time is injected and main writes the log.

#include <optional>
#include <string>
#include <vector>

#include "vigil/core/Time.hpp"
#include "vigil/threads/WorkerThread.hpp"

namespace vigil {

class HealthMonitor {
public:
    struct Problem {
        std::string thread;
        bool failed = false;  // true: ended by an error; false: no recent heartbeat
    };

    // Call after thread.start(), which sets the first heartbeat. The thread must outlive the
    // monitor.
    void watch(const WorkerThread& thread) { threads_.push_back(&thread); }

    // nullopt: every thread is healthy. Otherwise the first failed thread or, if none failed,
    // the first late one, in watch() order.
    std::optional<Problem> check(Time now) const;

private:
    std::vector<const WorkerThread*> threads_;
};

}  // namespace vigil
