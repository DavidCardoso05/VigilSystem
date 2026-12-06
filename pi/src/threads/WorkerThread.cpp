#include "vigil/threads/WorkerThread.hpp"

#include <sched.h>
#include <syslog.h>

#include <cerrno>
#include <cstddef>
#include <cstdlib>
#include <exception>
#include <stdexcept>
#include <system_error>
#include <utility>

namespace vigil {

namespace {

constexpr std::size_t kMaxNameLength = 15;  // pthread_setname_np: 16 bytes including '\0'

// The WorkerThread whose run() executes on the calling thread, or nullptr.
// Lets join() detect a call from its own thread without reading owner-only state.
thread_local const WorkerThread* tCurrent = nullptr;

void check(int rc, const char* what) {
    if (rc != 0) {
        throw std::system_error(rc, std::generic_category(), what);
    }
}

int nativePolicy(SchedPolicy policy) {
    return policy == SchedPolicy::FIFO ? SCHED_FIFO : SCHED_OTHER;
}

void validate(const WorkerConfig& c) {
    if (c.name.empty() || c.name.size() > kMaxNameLength) {
        throw std::invalid_argument("WorkerThread: name must have 1 to 15 characters");
    }
    if (c.heartbeatTimeout <= Duration{0}) {
        throw std::invalid_argument("WorkerThread: heartbeatTimeout must be > 0");
    }
    if (c.policy == SchedPolicy::OTHER) {
        if (c.priority != 0) {
            throw std::invalid_argument("WorkerThread: SCHED_OTHER needs priority 0");
        }
    } else if (c.priority < sched_get_priority_min(SCHED_FIFO) ||
               c.priority > sched_get_priority_max(SCHED_FIFO)) {
        throw std::invalid_argument("WorkerThread: SCHED_FIFO priority out of range");
    }
}

// RAII owner of the pthread attributes: destroyed on every exit path.
class ThreadAttr {
public:
    ThreadAttr(SchedPolicy policy, int priority) {
        check(pthread_attr_init(&attr_), "WorkerThread: attr init");
        // Without PTHREAD_EXPLICIT_SCHED the new thread inherits the policy of its creator
        // (main, SCHED_OTHER) and the two settings below are silently ignored.
        int rc = pthread_attr_setinheritsched(&attr_, PTHREAD_EXPLICIT_SCHED);
        if (rc == 0) {
            rc = pthread_attr_setschedpolicy(&attr_, nativePolicy(policy));
        }
        if (rc == 0) {
            sched_param sp{};
            sp.sched_priority = priority;
            rc = pthread_attr_setschedparam(&attr_, &sp);
        }
        if (rc != 0) {
            pthread_attr_destroy(&attr_);  // the destructor will not run
            check(rc, "WorkerThread: scheduling attributes");
        }
    }
    ~ThreadAttr() { pthread_attr_destroy(&attr_); }

    ThreadAttr(const ThreadAttr&) = delete;
    ThreadAttr& operator=(const ThreadAttr&) = delete;

    const pthread_attr_t* get() const { return &attr_; }

private:
    pthread_attr_t attr_{};
};

}  // namespace

WorkerThread::WorkerThread(WorkerConfig config) : config_(std::move(config)) {
    validate(config_);
}

WorkerThread::~WorkerThread() {
    if (started_ && !joined_) {
        // The derived parts are already destroyed while the thread may still call step():
        // joining here would be undefined behaviour. Fail loudly instead.
        syslog(LOG_CRIT, "%s: destroyed while its thread is running (stop() missing in the "
                         "subclass destructor)", config_.name.c_str());
        std::abort();
    }
}

void WorkerThread::start() {
    if (started_) {
        throw std::logic_error("WorkerThread: start() called twice");
    }
    beatAt(Clock::now());

    int rc = 0;
    {
        const ThreadAttr attr(config_.policy, config_.priority);
        rc = pthread_create(&thread_, attr.get(), &WorkerThread::entry, this);
    }
    if (rc == 0) {
        realtime_.store(config_.policy == SchedPolicy::FIFO, std::memory_order_release);
    } else if (rc == EPERM && config_.policy == SchedPolicy::FIFO) {
        // No privilege for SCHED_FIFO (laptop, not root): run without real-time guarantees.
        syslog(LOG_WARNING, "%s: no permission for SCHED_FIFO %d; running as SCHED_OTHER",
               config_.name.c_str(), config_.priority);
        const ThreadAttr fallback(SchedPolicy::OTHER, 0);
        rc = pthread_create(&thread_, fallback.get(), &WorkerThread::entry, this);
    }
    check(rc, "WorkerThread: pthread_create");
    started_ = true;
}

void WorkerThread::requestStop() {
    stopRequested_.store(true, std::memory_order_release);
}

void WorkerThread::join() {
    if (tCurrent == this) {
        // pthread_join on itself would fail with EDEADLK: a programming error.
        throw std::logic_error("WorkerThread: join() called from its own thread");
    }
    if (!started_ || joined_) {
        return;
    }
    check(pthread_join(thread_, nullptr), "WorkerThread: pthread_join");
    joined_ = true;
}

void WorkerThread::stop() {
    requestStop();
    join();
}

Time WorkerThread::lastHeartbeat() const {
    // relaxed: the heartbeat publishes no other data, it only has to be read whole.
    return Time{Clock::duration{heartbeat_.load(std::memory_order_relaxed)}};
}

void* WorkerThread::entry(void* self) {
    static_cast<WorkerThread*>(self)->run();
    return nullptr;
}

// noexcept: an exception must never cross the C boundary of pthread_create
// (it would call std::terminate and end the whole process).
void WorkerThread::run() noexcept {
    tCurrent = this;

    const int rc = pthread_setname_np(pthread_self(), config_.name.c_str());
    if (rc != 0) {
        syslog(LOG_WARNING, "%s: could not set the thread name (%d)", config_.name.c_str(), rc);
    }

    try {
        onStart();
        while (!stopRequested()) {
            step();
            beatAt(Clock::now());
        }
        onStop();
    } catch (const std::exception& e) {
        syslog(LOG_ERR, "%s: unexpected error: %s", config_.name.c_str(), e.what());
        failed_.store(true, std::memory_order_release);
    } catch (...) {
        syslog(LOG_ERR, "%s: unexpected error: unknown exception", config_.name.c_str());
        failed_.store(true, std::memory_order_release);
    }

    tCurrent = nullptr;
}

void WorkerThread::beatAt(Time t) {
    heartbeat_.store(t.time_since_epoch().count(), std::memory_order_relaxed);
}

}  // namespace vigil
