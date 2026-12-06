#pragma once
// WorkerThread: abstract base of the five application threads.
//
// Template Method: the life cycle is fixed here; the work is in the subclasses:
//
//     start()                      heartbeat = now, then pthread_create
//     onStart()                    once, inside the new thread
//     loop until stop requested:
//         step()                   PeriodicThread: sleep to the next release, tick()
//                                  QueueThread<T>: wait on the queue, onWake()
//         heartbeat = now
//     onStop()                     once, only after a normal end (never after a failure)
//
// Concrete threads derive from PeriodicThread or QueueThread<T>, never from this class
// directly: both implement step() as final.
//
// Error policy, the same for every thread: an exception escaping
// onStart(), step() or onStop() is logged to syslog with the thread name, failed() becomes
// true and the thread ends. It sends no more heartbeats, so main stops feeding the watchdog
// and the Pi resets in the restored state. There are no thread restarts. Expected device
// errors never reach this point: they are reported as FAULT events, once per component.
//
// Scheduling: SCHED_FIFO is requested with PTHREAD_EXPLICIT_SCHED. Without the privilege
// (laptop, not root) pthread_create returns EPERM: the thread is then created as
// SCHED_OTHER, a warning goes to syslog and realtime() is false. The system never refuses
// to start: an alarm without real-time guarantees is better than no alarm.
//
// Ownership and destruction: start(), join() and stop() are called by the owner only.
// A concrete thread must be final and call stop() in its own destructor, so the thread is
// joined before the members used by step() are destroyed. Destroying a WorkerThread whose
// thread was started and not joined is a bug: it is logged and the process aborts, like a
// joinable std::thread.

#include <pthread.h>

#include <atomic>
#include <cstdint>
#include <string>

#include "vigil/core/Time.hpp"

namespace vigil {

enum class SchedPolicy : std::uint8_t { OTHER, FIFO };

// Checked by the constructor (std::invalid_argument):
//  - name: 1 to 15 characters (the pthread_setname_np limit);
//  - OTHER: priority 0; FIFO: priority within sched_get_priority_min/max (1..99 on Linux);
//  - heartbeatTimeout > 0.
struct WorkerConfig {
    std::string name;
    SchedPolicy policy = SchedPolicy::OTHER;
    int priority = 0;
    Duration heartbeatTimeout{0};  // read by HealthMonitor in main (slice 7)
};

class WorkerThread {
public:
    explicit WorkerThread(WorkerConfig config);
    virtual ~WorkerThread();

    WorkerThread(const WorkerThread&) = delete;
    WorkerThread& operator=(const WorkerThread&) = delete;

    // Sets the heartbeat to now (the thread gets one full timeout for onStart() and its
    // first step) and creates the thread. Throws std::logic_error if called twice and
    // std::system_error if the thread cannot be created at all.
    void start();

    // Asks the loop to end after the current step. Never waits. Safe from any thread.
    void requestStop();

    // Waits until the thread has ended. Does nothing if it was never started or is already
    // joined. Throws std::logic_error when called from the thread itself.
    void join();

    // requestStop() + join(). Idempotent; safe if the thread was never started.
    void stop();

    // Read by main from another thread.
    Time lastHeartbeat() const;
    const std::string& name() const { return config_.name; }
    Duration heartbeatTimeout() const { return config_.heartbeatTimeout; }
    bool failed() const { return failed_.load(std::memory_order_acquire); }
    bool realtime() const { return realtime_.load(std::memory_order_acquire); }

protected:
    // Called once inside the new thread, before the first step. Default: nothing.
    virtual void onStart() {}

    // One iteration of the loop. Implemented (final) by PeriodicThread and QueueThread<T>.
    virtual void step() = 0;

    // Called once inside the thread when the loop ends normally, never after a failure.
    // Only for cleanup local to the thread: main owns the global stop order.
    virtual void onStop() {}

    bool stopRequested() const { return stopRequested_.load(std::memory_order_acquire); }

private:
    static void* entry(void* self);
    void run() noexcept;
    void beatAt(Time t);

    WorkerConfig config_;
    pthread_t thread_{};
    bool started_ = false;  // touched only by the owner (start/join/destructor)
    bool joined_ = false;

    std::atomic<bool> stopRequested_{false};
    std::atomic<bool> failed_{false};
    std::atomic<bool> realtime_{false};

    // Monotonic time of the last heartbeat, as steady_clock ticks. A plain integer, so the
    // atomic is lock-free: a hidden lock would be shared by a SCHED_FIFO thread and main
    // without priority inheritance.
    std::atomic<Clock::rep> heartbeat_{0};
    static_assert(std::atomic<Clock::rep>::is_always_lock_free,
                  "the heartbeat must be lock-free");
};

}  // namespace vigil
