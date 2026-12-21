#include "vigil/core/HealthMonitor.hpp"

namespace vigil {

std::optional<HealthMonitor::Problem> HealthMonitor::check(Time now) const {
    for (const WorkerThread* t : threads_) {
        if (t->failed()) {
            return Problem{t->name(), true};
        }
    }
    for (const WorkerThread* t : threads_) {
        if (now - t->lastHeartbeat() > t->heartbeatTimeout()) {
            return Problem{t->name(), false};
        }
    }
    return std::nullopt;
}

}  // namespace vigil
