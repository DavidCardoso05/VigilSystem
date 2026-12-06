#pragma once
// QueueThread<T>: base of the threads that wake up on a BlockingQueue:
// AlarmControllerThread (T = Event, EventQueue) and CommThread (T = CommCommand, CommQueue).
//
// One step:
//
//     wake = min(wakeAt(now), now + maxWait)       maxWait < heartbeat timeout
//     item = queue.popUntil(wake)                  absolute deadline: no drift
//     closed and empty  -> requestStop()           every queued item was delivered first
//     timeout + stop requested -> return           no wake-up needed to end
//     otherwise         -> onWake(item, now)       item, or nullopt on a timeout
//
// The two safety rules of a queue thread live here, once, so no subclass can forget them:
//  1. the wait is bounded, so the heartbeat is always sent in time;
//  2. a closed and empty queue ends the thread, so it can never spin at high priority.
//
// One item per step: when more items are queued, the next popUntil returns at once, so the
// queue is emptied just as fast and every item gets its own heartbeat. The controller
// therefore applies the outputs after each event, and no one-shot beep is lost.
//
// Template: header only, class first and definitions after (as BlockingQueue), because
// template code must be visible where it is used.

#include <optional>
#include <stdexcept>
#include <utility>

#include "vigil/core/BlockingQueue.hpp"
#include "vigil/core/Time.hpp"
#include "vigil/threads/WorkerThread.hpp"

namespace vigil {

template <typename T>
class QueueThread : public WorkerThread {
public:
    // maxWait must be > 0 and shorter than the heartbeat timeout (std::invalid_argument).
    // The queue is shared and must outlive the thread.
    QueueThread(WorkerConfig config, BlockingQueue<T>& queue, Duration maxWait);

    Duration maxWait() const { return maxWait_; }

protected:
    // Latest time the subclass wants to be woken without an item (for example the next
    // AlarmLogic deadline). Default: no deadline of its own, so only maxWait applies.
    // A time in the past means "do not wait".
    virtual Time wakeAt(Time now) {
        (void)now;
        return Time::max();
    }

    // One wake-up: the item taken from the queue, or nullopt when the wait timed out.
    // `now` is read after waking up: it is the processing time, the time AlarmLogic uses.
    virtual void onWake(std::optional<T> item, Time now) = 0;

private:
    void step() final;

    BlockingQueue<T>& queue_;
    Duration maxWait_;
};

// ---- implementation (template: must be visible where it is used) ----------------------

template <typename T>
QueueThread<T>::QueueThread(WorkerConfig config, BlockingQueue<T>& queue, Duration maxWait)
    : WorkerThread(std::move(config)), queue_(queue), maxWait_(maxWait) {
    if (maxWait_ <= Duration{0} || maxWait_ >= heartbeatTimeout()) {
        throw std::invalid_argument("QueueThread: maxWait must be > 0 and < heartbeatTimeout");
    }
}

template <typename T>
void QueueThread<T>::step() {
    const Time now = Clock::now();
    const Time limit = now + maxWait_;
    const Time wanted = wakeAt(now);
    std::optional<T> item = queue_.popUntil(wanted < limit ? wanted : limit);

    if (!item) {
        if (queue_.closed()) {
            // An item may have arrived between the timeout and close(). Once closed, no
            // push can succeed, so an empty tryPop means the queue is really drained.
            item = queue_.tryPop();
            if (!item) {
                requestStop();
                return;
            }
        } else if (stopRequested()) {
            return;
        }
    }
    onWake(std::move(item), Clock::now());
}

}  // namespace vigil
